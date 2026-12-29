# SD Card Reader trên STM32F429I-DISC1

Bài tập lớn môn Hệ nhúng. Kit đọc thẻ microSD qua SPI, hiện dung lượng và trạng thái lên LCD, đồng thời cho máy tính dùng thẻ như một ổ USB.

## Chức năng

- Nhận thẻ SDSC/SDHC/SDXC, tự nhận lại khi rút ra cắm vào.
- Đọc hệ tệp FAT12/16/32 bằng FatFs, hiện dung lượng tổng, đã dùng và còn lại.
- USB Mass Storage: máy tính đọc, ghi, xóa file trên thẻ mà không cần cài driver.
- Nút xanh (USER) ghi thêm một dòng vào `LOG.TXT`. Chỉ dùng khi không cắm cáp USB, để kit và máy tính không cùng ghi lên thẻ.
- LED xanh sáng khi máy tính đọc, LED đỏ sáng khi máy tính ghi.

## Phần cứng

Kit STM32F429I-DISC1 và module microSD OKY3001.

| Module | Chân kit | Chức năng |
|---|---|---|
| CS | PE4 | GPIO output |
| SCK | PE2 | SPI4_SCK |
| MOSI | PE6 | SPI4_MOSI |
| MISO | PE5 | SPI4_MISO |
| VCC | 5V | Module có ổn áp 3.3V, không nối VCC vào chân 3V |
| GND | GND | |

- **CN1** (mini-USB): cấp nguồn, nạp code, xem log.
- **CN6** (micro-USB): nối máy tính để dùng như ổ USB.

## Build và nạp

1. Mở STM32CubeIDE 2.3.0, chọn *File → Import → Existing Projects into Workspace*, trỏ tới thư mục này.
2. Build bằng *Project → Build Project*.
3. Cắm cáp vào CN1 rồi bấm *Run*.
4. Xem log ở cổng COM của ST-LINK, 115200 8N1.

Thẻ phải được định dạng FAT; exFAT và NTFS không đọc được dung lượng.

## Cấu trúc mã nguồn

| File | Nội dung |
|---|---|
| `sd_.ioc` | Cấu hình STM32CubeMX (clock, chân, SPI, USB, FatFs) |
| `Core/Src/sd_spi.c` | Driver thẻ SD ở chế độ SPI |
| `Core/Src/lcd.c` | Driver LCD ILI9341 và vẽ chữ |
| `Core/Src/app.c` | Chương trình chính: giao diện, nút bấm, tính dung lượng |
| `FATFS/Target/user_diskio.c` | Nối FatFs với driver thẻ |
| `USB_DEVICE/App/usbd_storage_if.c` | Nối USB Mass Storage với driver thẻ |

`Drivers/` và `Middlewares/` là thư viện của ST và FatFs, do STM32CubeMX sinh ra.
