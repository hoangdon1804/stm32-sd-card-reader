# Phần 4. Màn hình LCD, giao diện, LED và nút bấm

## 1. Tóm tắt 30 giây

> Phần 4 là mọi thứ người dùng nhìn và chạm vào. `lcd.c` điều khiển màn hình ILI9341 qua SPI5: tô màu, viết chữ. `app.c` lấy số liệu của các phần khác rồi vẽ lên, bật LED theo việc đọc ghi, và xử lý nút xanh. Giao diện chỉ vẽ lại dòng nào thay đổi nên không nhấp nháy.

## 2. Khi demo, phần này thấy ở đâu

![Sáu màn hình](hinh/cac_man_hinh.png)

| Nhìn vào | Chứng minh điều gì |
|---|---|
| Màn hình có chữ, đúng màu | Driver ILI9341 |
| Số thay đổi mà không nháy | Chỉ vẽ dòng thay đổi |
| LED xanh khi PC đọc, đỏ khi PC ghi | `Refresh` |
| Một lần bấm ghi đúng một dòng log | Chống dội phím |

Phần 4 xuất hiện ở bước cuối của gần như mọi [luồng](01_LUONG_HOAT_DONG.md).

## 3. Màn hình lấy số liệu từ đâu

![Chú thích màn hình](hinh/man_hinh_chu_thich.png)

Code: [`DrawUI`](../Core/Src/app.c#L98).

Dòng `TT:` chỉ hiện **một** trạng thái, xét theo thứ tự ưu tiên này, gặp cái đầu tiên đúng thì dừng:

| Thứ tự | Điều kiện | Hiện |
|---|---|---|
| 1 | Có thông báo trong 2 giây qua | `DA GHI LOG.TXT`, `RUT CAP USB TRUOC`… |
| 2 | Không có thẻ | `CHO CAM THE` |
| 3 | PC ghi trong 300 ms qua | `DANG GHI` |
| 4 | PC đọc trong 300 ms qua | `DANG DOC` |
| 5 | Đang quét dung lượng | `DANG TINH...` |
| 6 | Thẻ không phải FAT | `CAN FORMAT FAT` |
| 7 | Còn lại | `SAN SANG` |

## 4. Nói chuyện với ILI9341

| Chân | Việc |
|---|---|
| PF7, PF9 | SCK, MOSI của SPI5 (5,25 MHz) |
| PC2 | CS, chọn LCD |
| PD13 | **DC**: 0 là lệnh, 1 là dữ liệu |
| PD12 | RD, giữ mức 1 vì không đọc ngược |
| PC1 | CS của gyro, giữ mức 1 để gyro không xen vào |

![Gói lệnh LCD](hinh/goi_lenh_lcd.png)

Code: [`Cmd`](../Core/Src/lcd.c#L9), [`Data`](../Core/Src/lcd.c#L17), [`Window`](../Core/Src/lcd.c#L27).

**Khởi động màn hình** ([`LCD_Init`](../Core/Src/lcd.c#L37)):

| Lệnh | Việc |
|---|---|
| `0x01`, chờ 120 ms | Reset bằng phần mềm |
| `0x3A`, `0x55` | Chọn 16 bit mỗi điểm ảnh (RGB565) |
| `0x36`, `0x48` | Chiều màn hình |
| `0x11`, chờ 120 ms | Thoát chế độ ngủ |
| Tô đen | Xóa hình rác còn trong bộ nhớ LCD |
| `0x29` | Bật hiển thị |

> Slide chương 4, tr. 20 ghi PD12 là chân RST của LCD. Theo schematic Rev E-01 của kit, PD12 là **RD**, còn RESET của LCD nối với NRST. Vì vậy code giữ PD12 = 1 và reset bằng lệnh `0x01`.

## 5. Vẽ một chữ

![Vẽ một ký tự](hinh/ve_mot_ky_tu.png)

Code: [`PutChar`](../Core/Src/lcd.c#L69), [`LCD_Text`](../Core/Src/lcd.c#L87), bảng font [`font5x7.h`](../Core/Inc/font5x7.h).

Mỗi ký tự rộng 12 điểm, màn hình rộng 240 điểm, nên một dòng có đúng **20 ký tự**.

## 6. Chống nhấp nháy

![Chỉ vẽ dòng thay đổi](hinh/chi_ve_dong_thay_doi.png)

Code: [`Line`](../Core/Src/app.c#L55). Ba mẹo:

1. So chữ và màu mới với bản cũ. Giống thì không gửi gì.
2. Thêm dấu cách cho đủ 20 ký tự (`%-20.20s`), nên chữ mới tự xóa phần dư của chữ cũ.
3. Vẽ cả nền lẫn chữ trong một lần, không xóa đen trước.

Màn hình được xem lại mỗi 200 ms, thanh phần trăm cũng chỉ vẽ khi giá trị đổi.

## 7. LED và tốc độ

Code: [`Refresh`](../Core/Src/app.c#L131).

```text
Ngắt USB:        v_wrBytes += số byte;  v_wrTick = bây giờ       (chỉ ghi lại, rất nhanh)
Vòng lặp chính:  bây giờ − v_wrTick < 300 ms  →  LED đỏ sáng
                 mỗi 1 giây: (byte mới − byte cũ) ÷ thời gian  →  KB/s
```

Ngắt chỉ ghi lại số liệu, việc bật LED và vẽ để vòng lặp chính làm. Vẽ LCD trong ngắt sẽ làm USB chậm đi.

`Doc` và `Ghi` chỉ đếm dữ liệu của **máy tính**. Khi kit tự quét thẻ hoặc ghi `LOG.TXT`, hai dòng này không đổi.

## 8. Nút bấm

![Chống dội phím](hinh/chong_doi_phim.png)

Code: [`PollButton`](../Core/Src/app.c#L243). Sau mỗi lần PA0 đổi trạng thái, code bỏ qua mọi thay đổi trong 50 ms.

| Tình huống khi bấm | LCD hiện |
|---|---|
| Đang cắm micro-USB | `RUT CAP USB TRUOC` |
| Không có thẻ, hoặc thẻ không phải FAT | `CHUA CO THE FAT` |
| Đang chờ quét lại thẻ | `DANG BAN, THU LAI` |
| Bình thường | `DA GHI LOG.TXT` |
| Ghi bị lỗi | `LOI GHI LOG.TXT` |

Nút nối PA0 với nguồn, bình thường điện trở 220 kΩ trên kit kéo xuống 0. Vì vậy **bấm là mức 1**. Kit cũng có sẵn một tụ 100 nF giúp giảm rung, phần mềm lọc thêm cho chắc.

## 9. Tự thử trên kit

| # | Làm gì | Đoán trước rồi xem |
|---|---|---|
| 1 | Đổi `C_BLUE` trong `lcd.h` | Thanh tiêu đề đổi màu |
| 2 | Đổi `50U` trong `PollButton` thành `0U` | Bấm 10 lần, log có đúng 10 dòng không? |
| 3 | Bỏ dòng `if (strcmp…) { return; }` trong `Line` | Màn hình có nháy không? Vì sao? |
| 4 | Đổi `0x48` thành `0x88` trong `LCD_Init` | Hình xoay thế nào? |
| 5 | Đổi ngưỡng `90U` trong `DrawBar` thành `0U` | Thanh phần trăm chuyển đỏ |

Mỗi bài thử xong thì trả code về như cũ.

## 10. Câu thầy hay hỏi

<details><summary><b>1. Vì sao không dùng TouchGFX hay LTDC?</b></summary>

Giao diện chỉ có chữ và một thanh phần trăm. ILI9341 có sẵn bộ nhớ hình nên không cần SDRAM và framebuffer. Cách SPI nhẹ và giống bài ILI9341 đã học.
</details>
<details><summary><b>2. RGB565 là gì?</b></summary>

Mỗi điểm ảnh 16 bit: 5 bit đỏ, 6 bit xanh lá, 5 bit xanh dương. Xanh lá thêm 1 bit vì mắt người nhạy với màu này nhất.
</details>
<details><summary><b>3. Vẽ cả màn hình mất bao lâu?</b></summary>

153 600 byte ở 5,25 MHz mất ít nhất 0,23 giây. Vẽ lại toàn bộ mỗi lần sẽ thấy nháy.
</details>
<details><summary><b>4. Vì sao đọc nút bằng polling, không dùng ngắt?</b></summary>

Bấm nút diễn ra trong phần mười giây, vòng lặp chạy nhanh hơn nhiều nên không bỏ sót trong điều kiện thường. Ghi file cũng không nên làm trong ngắt. Hạn chế: bấm rất nhanh đúng lúc kit đang quét thẻ thì có thể bị lỡ.
</details>
<details><summary><b>5. Vì sao LED sáng 300 ms sau lần đọc ghi cuối?</b></summary>

Một lần ghi chỉ kéo dài vài chục ms, LED tắt ngay thì mắt khó thấy. Giữ 300 ms để thấy rõ và không nhấp nháy khi chép liên tục.
</details>
<details><summary><b>6. LCD và thẻ cùng dùng SPI, có tranh nhau không?</b></summary>

Không. LCD dùng SPI5, thẻ dùng SPI4, hai bộ dây riêng.
</details>
<details><summary><b>7. PC đang chép file thì màn hình có bị đứng không?</b></summary>

Vòng lặp chính bị ngắt USB chen vào nên vẽ chậm hơn, nhưng giữa các khối 8 KB nó vẫn chạy tiếp. Khi quét thẻ, `App_DuringScan` gọi `Refresh` sau mỗi sector để màn hình không đứng.
</details>
<details><summary><b>8. Vì sao chữ không có dấu?</b></summary>

Bảng font chỉ có ký tự ASCII từ 32 tới 126, không có chữ tiếng Việt có dấu.
</details>

## 11. Lời nói mẫu khi demo

> “Màn hình hiện loại thẻ, hệ tệp và dung lượng. Mỗi dòng chỉ được vẽ lại khi nội dung thay đổi nên không nhấp nháy. Khi máy tính ghi, LED đỏ sáng và tốc độ cập nhật mỗi giây. Em bấm nút xanh một lần: phần mềm lọc rung 50 mili giây nên chỉ ghi đúng một dòng vào LOG.TXT.”

## 12. Slide nên đọc

| Slide | Trang | Nội dung |
|---|---|---|
| Chương 4 | 19–23 | Bài ILI9341 trên đúng kit này |
| Chương 4 | 3–6 | SPI |
| Chương 3 | 23–29 | GPIO |
| Chương 3 | 56 | Đọc nút PA0 bằng polling, bật LED PG13 |
| Chương 7 | 29, 40, 42 | `volatile` |
