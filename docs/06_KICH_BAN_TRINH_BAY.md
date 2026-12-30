# Kịch bản trình bày kèm demo

Mỗi bước có một người **làm**, một người **nói**. Người nói chỉ tay vào đúng chỗ ghi ở cột “Chỉ vào”.

![Các màn hình sẽ gặp](hinh/cac_man_hinh.png)

## Chuẩn bị trước khi thầy đến

- [ ] Thẻ trong module, 6 dây ấn chặt, cáp **CN1** đã cắm, cáp **CN6 chưa cắm**.
- [ ] Mở sẵn cửa sổ log. Linux: `stty -F /dev/ttyACM0 115200 raw -echo && cat /dev/ttyACM0`. Windows: PuTTY, cổng COM của ST-LINK, 115200.
- [ ] Có sẵn file thử **5 MB**. Linux: `head -c 5M /dev/urandom > ~/test_usb.bin`. Windows: chọn một file bất kỳ khoảng 5 MB (PDF, ảnh) rồi đổi tên thành `test_usb.bin`.
- [ ] Trên thẻ không còn file thử của lần trước.
- [ ] Mở sẵn hình [tổng quan](hinh/tong_quan.png) và [tám luồng](01_LUONG_HOAT_DONG.md) để chỉ khi cần.
- [ ] Quay video dự phòng một lần chạy trọn vẹn.

## Trình tự

### Bước 1. Bật nguồn · Phần 1 nói

| Làm | Chỉ vào | Đúng khi |
|---|---|---|
| Bấm nút đen RESET | Cửa sổ log, màn hình | Có `[APP]`, `[SD]`, `[FS]`; LCD hiện `SAN SANG` |

> “Kit lấy nguồn từ CN1. Chip chạy 168 MHz, riêng USB được 48 MHz. Dòng log này đi qua USART1 và ST-LINK.”

Hình: [luồng 1](hinh/luong_1_bat_nguon.png), [cây clock](hinh/cay_clock.png)

### Bước 2. Nhận thẻ · Phần 2 nói

| Làm | Chỉ vào | Đúng khi |
|---|---|---|
| Không làm gì, chỉ vào màn hình | `The: SDSC`, dòng log `[SD]` | 1984000 sector |

> “Kit hỏi thẻ ở tốc độ chậm 328 kHz, nhận ra thẻ SDSC, tính được số sector rồi tăng lên 10,5 MHz.”

Hình: [khởi tạo thẻ](hinh/khoi_tao_the.png)

### Bước 3. Rút thẻ, cắm lại · Phần 2 làm và nói

| Làm | Chỉ vào | Đúng khi |
|---|---|---|
| Rút thẻ, đợi 3 giây, cắm lại | `KHONG CO` rồi dung lượng hiện lại | Không cần RESET |

> “Cứ nửa giây kit gửi CMD13 hỏi thẻ. Không ai trả lời thì báo mất thẻ.”

### Bước 4. Kit tự ghi file · Phần 4 làm, phần 4 và phần 3 nói

| Làm | Chỉ vào | Đúng khi |
|---|---|---|
| Bấm nút xanh 1 lần | Màn hình, log | `DA GHI LOG.TXT`, `[LOG] fr=0` |

> Phần 4: “Nút được lọc rung 50 mili giây nên một lần bấm chỉ tính một lần.”
>
> Phần 3: “Kit dùng FatFs mở file, tới cuối, ghi thêm một dòng rồi đóng.”

### Bước 5. Cắm vào máy tính · Phần 3 nói

| Làm | Chỉ vào | Đúng khi |
|---|---|---|
| Cắm cáp vào CN6, đợi khoảng 10 giây | `Da ket noi PC`, ổ `MEMORY CARD` | Mở được ổ, `LOG.TXT` có dòng mới |

> “Kit khai báo là thiết bị Mass Storage nên máy tính nhận ngay. Đây là dòng log kit vừa tự ghi lúc nãy.”

Hình: [enumeration](hinh/usb_lam_quen.png)

### Bước 6. Bấm nút khi còn cắm cáp · Phần 3 nói

| Làm | Chỉ vào | Đúng khi |
|---|---|---|
| Bấm nút xanh | `RUT CAP USB TRUOC` | Log **không** có thêm `[LOG]` |

> “Máy tính giữ bản sao bảng FAT trong RAM. Kit mà ghi lúc này thì hai bên đè lên nhau, nên kit từ chối.”

### Bước 7. Chép file 5 MB · Phần 3 và phần 4 nói

| Làm | Chỉ vào | Đúng khi |
|---|---|---|
| Chép `test_usb.bin` vào ổ (Linux thêm `sync`) | LED đỏ, `DANG GHI`, `Ghi:` | Khoảng 20 giây; vài giây sau `Con lai` giảm 5 MB |

> Phần 3: “Máy tính gửi từng khối 8 KB, kit ghi xuống thẻ rồi mới nhận khối tiếp.”
>
> Phần 4: “Ngắt USB chỉ đếm byte. Vòng lặp chính mới bật LED và tính KB/s mỗi giây.”

⚠️ Không chạm vào mạch trong lúc này.

### Bước 8. Kiểm tra dữ liệu · Phần 2 nói

| Làm | Chỉ vào | Đúng khi |
|---|---|---|
| **Eject**, rút CN6, đợi 3 giây, cắm lại, so mã | LED xanh, `Doc:` | Hai mã giống nhau |

```bash
# Linux
sha256sum ~/test_usb.bin "/media/$USER/MEMORY CARD/test_usb.bin"
```

```bat
rem Windows: chạy hai lệnh rồi so (E: là ổ thẻ)
certutil -hashfile test_usb.bin SHA256
certutil -hashfile E:\test_usb.bin SHA256
```

> “Phải rút cắm lại, nếu không máy tính lấy file trong bộ nhớ đệm chứ không đọc từ thẻ.”

### Bước 9. Xóa file · Phần 3 nói

| Làm | Chỉ vào | Đúng khi |
|---|---|---|
| `rm "/media/$USER/MEMORY CARD/test_usb.bin"; sync` hoặc Shift+Delete | LED đỏ nháy, `Con lai` | Tăng lại 5 MB |

> “Máy tính chỉ sửa thư mục và bảng FAT, vài sector, nên xong gần như ngay. Kit đếm lại số ô trống trong bảng FAT.”

### Bước 10. Kết thúc · Phần 1 nói

| Làm | Chỉ vào | Đúng khi |
|---|---|---|
| **Eject**, rút CN6 | `Chua cam cap` | Kit vẫn chạy nhờ CN1 |

> “CN6 chỉ là cổng dữ liệu. Rút ra thì kit lại hoạt động độc lập.”

## Nếu có sự cố giữa chừng

| Hiện tượng | Làm gì | Nói gì |
|---|---|---|
| Chép bị đứng | Đợi khoảng 30 giây, rồi chép lại | “Kit mất liên lạc với thẻ và đang tự khởi tạo lại.” |
| Thẻ báo `KHONG CO` | Ấn lại dây và thẻ | “Dây cắm lỏng, kit hỏi lại thẻ mỗi nửa giây.” |
| PC không thấy ổ sau khi Eject | Rút cắm lại CN6 | “Sau Eject, kit vẫn báo đĩa đã được đẩy ra.” |
| `Con lai` không tăng sau khi xóa | Kiểm tra thùng rác trên thẻ | “File mới chuyển vào thùng rác, chưa xóa thật.” |

Hiện tượng chép bị đứng đã xảy ra **một lần** khi chép file 50 MB, lần chép lại thì thành công và mã SHA-256 khớp. Chưa rõ nguyên nhân. Khi demo hãy dùng file 5 MB.

**Luôn Eject trước khi rút cáp, rút thẻ hoặc bấm RESET, kể cả khi LED đỏ đã tắt.**

## Đã kiểm thử tới đâu

| Việc | Tình trạng |
|---|---|
| Nhận thẻ, tính dung lượng, ghi `LOG.TXT`, cắm lại thẻ | Đạt, xác nhận bằng log |
| Linux nhận ổ, chép và xóa file, dung lượng cập nhật | Đạt |
| So SHA-256 với file 6 MB và 50 MB | Đạt |
| `RUT CAP USB TRUOC` khi bấm nút lúc cắm cáp | Cần thử và nhìn LCD |
| Rút thẻ khi PC đang đọc | Chưa thử |
| Thẻ SDHC, FAT32 | Chưa thử với bản code này |
| Máy tính Windows | Chưa thử |
