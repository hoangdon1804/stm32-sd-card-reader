# Tổng quan dự án

## Dự án làm gì, nói trong 30 giây

> Thiết bị là một **đầu đọc thẻ nhớ**. Cắm thẻ vào, màn hình hiện loại thẻ và dung lượng. Cắm cáp vào máy tính, thẻ hiện ra như một chiếc USB để chép, xóa file. Khi không nối máy tính, bấm nút xanh thì kit tự ghi một dòng vào file `LOG.TXT` trên thẻ.

![Toàn bộ dự án trong một hình](hinh/tong_quan.png)

## Yêu cầu của đề và chỗ thấy được trên kit

| Yêu cầu | Nhìn thấy ở đâu | Phần |
|---|---|---|
| Giao tiếp thẻ nhớ qua SPI, dùng FatFs | LCD hiện `He tep: FAT16`, có dung lượng; file `LOG.TXT` | 2, 3 |
| USB Mass Storage với máy tính | Máy tính hiện ổ `MEMORY CARD` | 3 |
| Hiện dung lượng, trạng thái lên LCD | Màn hình kit | 4 |
| Chạy ổn định trên mạch | Rút cắm thẻ, rút cắm cáp vẫn chạy tiếp | 1 và cả nhóm |

## Hai điều quan trọng nhất

### 1. Có hai bên cùng dùng một thẻ

![Hai đường xuống cùng một thẻ](hinh/hai_duong_xuong_the.png)

**Máy tính** đi đường bên trái. **Kit** đi đường bên phải. Hai đường không đi qua nhau, chỉ gặp nhau ở driver thẻ. Vì vậy khi máy tính chép file, thư viện FatFs trên kit không tham gia.

### 2. Kit chỉ biết sector, không biết file

Thẻ nhớ là một dãy ô 512 byte đánh số từ 0, gọi là **sector**. Khi bạn chép `ANH.JPG`, máy tính tự tính ra cần ghi những sector nào rồi bảo kit “ghi sector này, sector kia”. Kit làm theo mà không biết đó là ảnh.

## Chương trình chạy như thế nào

Không có hệ điều hành. Chỉ có hai thứ chạy:

| | Vòng lặp chính | Ngắt USB |
|---|---|---|
| Chạy khi nào | Liên tục, mãi mãi | Khi máy tính gửi gì đó |
| Làm gì | Hỏi thẻ còn không, xem nút, tính dung lượng, vẽ màn hình | Đọc, ghi sector cho máy tính |
| Code | [`App_Loop`](../Core/Src/app.c#L259) | [`OTG_HS_IRQHandler`](../Core/Src/stm32f4xx_it.c#L204) → `STORAGE_Read_HS`… |

![Ai được chen ngang ai](hinh/uu_tien_ngat.png)

Mỗi vòng, [`App_Loop`](../Core/Src/app.c#L259) làm đúng thứ tự: hỏi thẻ (`PollCard`) → xem có vừa rút cáp không → xem nút (`PollButton`) → tính dung lượng nếu cần (`ScanVolume`) → cập nhật LED và màn hình (`Refresh`).

## Số liệu cần thuộc

| Số | Là gì |
|---|---|
| 168 MHz / 48 MHz | Tốc độ CPU / xung nhịp cho USB |
| 328 kHz → 10,5 MHz | SPI4 lúc khởi tạo thẻ → lúc chạy |
| 5,25 MHz | SPI5 của màn hình |
| 512 byte | Một sector |
| 8 KB (16 sector) | Mỗi lần kit nhận từ máy tính rồi ghi xuống thẻ |
| 16 KB (32 sector) | Một cluster trên thẻ của nhóm |
| 0,5 giây | Chu kỳ hỏi thẻ còn cắm không |
| 1,5 giây | Chờ máy tính ngừng ghi rồi mới tính lại dung lượng |
| 50 ms | Thời gian lọc dội phím |
| 1 984 000 sector, 967 MB, FAT16 | Thẻ của nhóm |
| ≈ 250 KB/s, ≈ 283 KB/s | Tốc độ ghi, đọc đo được với file 50 MB |

## Từ điển ngắn

| Từ | Nghĩa dễ hiểu |
|---|---|
| **SPI** | Cách nối chip với linh kiện bằng 4 dây: xung nhịp, gửi, nhận, chọn |
| **CS** | Dây “chọn”. Kéo xuống 0 nghĩa là “tôi đang nói với bạn” |
| **Sector** | Ô 512 byte, đơn vị nhỏ nhất thẻ cho đọc, ghi |
| **Cluster** | Nhóm nhiều sector, đơn vị nhỏ nhất cấp cho một file |
| **Bảng FAT** | Bảng ghi cluster nào trống, file nằm nối tiếp ở những cluster nào |
| **FatFs** | Thư viện giúp kit hiểu file và bảng FAT |
| **Driver** | Đoạn code biết cách điều khiển một linh kiện |
| **Ngắt** | Tín hiệu bắt CPU dừng việc đang làm để xử lý việc gấp |
| **Descriptor** | Bảng lý lịch kit gửi cho máy tính lúc mới cắm |
| **Endpoint** | Hộp thư riêng để gửi, nhận dữ liệu trên USB |
| **NAK** | Câu trả lời “đang bận, hỏi lại sau” của USB |
| **Mount** | Đọc phần đầu của thẻ để biết hệ tệp trước khi dùng |
| **Polling** | Lặp lại việc hỏi “có gì mới không?” |

Tiếp theo: [Tám luồng hoạt động](01_LUONG_HOAT_DONG.md)
