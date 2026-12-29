# Báo Cáo Bài Tập Lớn Hệ Thống Nhúng: Đầu Đọc Thẻ Nhớ SD (USB Mass Storage & LCD) trên STM32F429I-DISC1

## 1. Thành viên

| STT | Họ và tên | MSSV | Phần phụ trách chính |
| :---: | :--- | :---: | :--- |
| 1 | **Nguyễn Bá Nhật Hoàng** | `20230030` | Kiến trúc hệ thống, Cấu hình CubeMX/Clock, Nguồn & Tích hợp |
| 2 | **Nguyễn Hà Anh Tuấn** | `20230076` | Lắp mạch module microSD (`OKY3001`) & Driver thẻ SD (`SPI4`) |
| 3 | **Trần Tuấn Hoàng** | `20230032` | USB Mass Storage (`USB_OTG_HS`), Hệ tệp `FatFs` & Đồng bộ dữ liệu |
| 4 | **Trần Huy Dương** | `20230025` | Driver LCD `ILI9341` (`SPI5`), Giao diện hiển thị & LED/Nút nhấn |

---

## 2. Chi tiết phân công

### 2.1. Kiến trúc hệ thống, Cấu hình CubeMX/Clock, Nguồn & Tích hợp — *Nguyễn Bá Nhật Hoàng (`20230030`)*
- Quy hoạch sơ đồ chân phần cứng trên kit **STM32F429I-DISC1** nhằm tránh xung đột giữa các ngoại vi (`SPI4`, `SPI5`, `USB_OTG_HS`, `USART1`, các chân điều khiển LCD và cảm biến Gyro); kiểm tra cấp nguồn qua 2 cổng `CN1` (ST-LINK) và `CN6` (USB OTG), lắp ráp tổng thể hệ thống.
- Thiết kế và cấu hình dự án trên **STM32CubeMX / STM32CubeIDE** (`sd_.ioc`):
  - Xung nhịp hệ thống **168 MHz** (HSE 8 MHz, `PLLM = 4`, `PLLN = 168`, `PLLP = 2`, `PLLQ = 7` sinh đúng **48 MHz** cho `USB_OTG_HS`; Flash 5 Wait States; `AHB = 168 MHz`, `APB1 = 42 MHz`, `APB2 = 84 MHz`).
  - Cấu hình `USART1` (`PA9`/`PA10`, `115200 8N1`) và chuyển hướng `printf` qua `__io_putchar()` trong `Core/Src/main.c` để xuất log debug ra cổng COM ảo của ST-LINK.
  - Cấu hình GPIO, MSP và trình phục vụ ngắt (`OTG_HS_IRQHandler`, `SysTick_Handler`) trong `Core/Inc/main.h`, `Core/Src/main.c`, `Core/Src/stm32f4xx_hal_msp.c`, `Core/Src/stm32f4xx_it.c`.
- Tích hợp toàn bộ các tầng driver/middleware vào vòng lặp chính (`App_Init`, `App_Loop`), quản lý build/nạp trên STM32CubeIDE và kiểm thử tổng thể trên mạch thật.

### 2.2. Lắp mạch module microSD (`OKY3001`) & Driver thẻ SD qua `SPI4` — *Nguyễn Hà Anh Tuấn (`20230076`)*
- Thiết kế đấu nối phần cứng module microSD **OKY3001** với kit `STM32F429I-DISC1` trên bus `SPI4` (`PE2` = SCK, `PE5` = MISO bật Pull-up nội, `PE6` = MOSI, `PE4` = `SD_CS`, `GND` và nguồn **5V** do module tích hợp sẵn IC ổn áp 3.3V); kiểm tra chất lượng đường truyền SPI và độ ổn định khi rút/cắm thẻ nóng.
- Xây dựng driver thẻ nhớ SD thuần SPI trong `Core/Inc/sd_spi.h`, `Core/Src/sd_spi.c`:
  - Khởi tạo thẻ ở tốc độ thấp **328 kHz** (`APB2 / 256`, phát ≥ 74 xung clock với `CS = 1`), sau khi nhận thẻ thành công nâng tốc độ lên **10.5 MHz** (`APB2 / 8`).
  - Tự động nhận diện chuẩn thẻ **SDSC (v1/v2), SDHC, SDXC** qua chuỗi lệnh `CMD0`, `CMD8`, `CMD55 + ACMD41`, `CMD58`, `CMD16`; đọc và giải mã thanh ghi **CSD** (`CMD9`, cả bản v1 và v2) để tính tổng số sector (512 byte/sector).
  - Hiện thực đọc/ghi đơn khối và đa khối (`CMD17`/`CMD18`/`CMD12`, `CMD24`/`CMD25`) kèm cơ chế tự thử lại tối đa 3 lần và tự đánh dấu mất thẻ khi lỗi; kiểm tra thẻ còn cắm định kỳ bằng `CMD13` (`SD_CheckAlive`).
  - Thiết kế cơ chế khóa truy cập độc quyền bus `SPI4` (`Lock()` / `Unlock()` tạm tắt và bật lại `OTG_HS_IRQn`) ngăn xung đột giữa vòng lặp chính (FatFs) và ngắt USB.

### 2.3. Giao tiếp USB Mass Storage (`USB_OTG_HS`), Hệ tệp `FatFs` & Đồng bộ dữ liệu — *Trần Tuấn Hoàng (`20230032`)*
- Kết nối và kiểm thử phần cứng cổng **CN6 (micro-USB OTG HS hoạt động ở chế độ Full-Speed)** với máy tính (`PB14` = `DM`, `PB15` = `DP`, chân phát hiện cắm cáp `PB13` = `USB_VBUS`); kiểm tra nhận diện ổ đĩa rời không cần cài driver và thao tác đọc/ghi/xóa tệp thực tế trên PC.
- Hiện thực tầng giao tiếp **USB Mass Storage Class (MSC)** trong `USB_DEVICE/App/usbd_storage_if.c` và `USB_DEVICE/App/usb_device.c`:
  - Khai báo chuỗi Standard Inquiry (`BTL-HN SD Card Reader 1.00`), cung cấp dung lượng (`STORAGE_GetCapacity_HS`), kiểm tra trạng thái sẵn sàng (`STORAGE_IsReady_HS`), đọc/ghi block 512 byte (`STORAGE_Read_HS`, `STORAGE_Write_HS`).
  - Cập nhật bộ đếm lưu lượng đọc/ghi (`App_UsbRead`, `App_UsbWrite`) và số thứ tự ghi (`v_wrSeq`) phục vụ đo tốc độ và đồng bộ dung lượng.
- Hiện thực tầng **FatFs Disk I/O** trong `FATFS/Target/user_diskio.c` (`USER_initialize`, `USER_status`, `USER_read`, `USER_write`, `USER_ioctl`) nối thư viện FatFs với driver `sd_spi`.
- Xây dựng logic quản lý hệ tệp và đồng bộ an toàn trong `Core/Src/app.c`:
  - Tự phát hiện rút/cắm thẻ định kỳ mỗi 500 ms (`PollCard`).
  - Quét hệ tệp **FAT12 / FAT16 / FAT32** (`ScanVolume()`), ép đếm lại cluster trống (`USERFatFS.free_clst = 0xFFFFFFFF`), tự hủy quét giữa chừng qua `App_DuringScan()` nếu PC đang ghi để tránh đọc sai số liệu, và tự quét lại sau khi PC dừng ghi > 1.5 s hoặc sau khi rút cáp USB.
  - Chức năng ghi nối nhật ký vào `LOG.TXT` (`WriteLog()`) kèm cờ `v_fwWriting` bảo vệ không cho PC và MCU ghi đồng thời lên thẻ.

### 2.4. Driver màn hình LCD `ILI9341` (`SPI5`), Giao diện hiển thị & LED/Nút nhấn — *Trần Huy Dương (`20230025`)*
- Khảo sát và kiểm thử cụm ngoại vi tích hợp trên board **STM32F429I-DISC1**: màn hình TFT **ILI9341 (240×320)** giao tiếp qua `SPI5` (`PF7` = SCK, `PF9` = MOSI, `PC2` = `LCD_CS`, `PD13` = `LCD_DC`, `PD12` = `LCD_RD`), cấu hình kéo chân `PC1` (`GYRO_CS = 1`) để tránh xung đột bus `SPI5` với cảm biến con quay hồi chuyển trên board; kiểm thử nút `USER` (`PA0`) và 2 LED báo trạng thái (`PG13`, `PG14`).
- Xây dựng driver màn hình `ILI9341` gọn nhẹ chạy trực tiếp qua `SPI5` (không phụ thuộc LTDC/SDRAM) trong `Core/Inc/lcd.h`, `Core/Src/lcd.c` và `Core/Inc/font5x7.h`:
  - Khởi tạo thanh ghi màn hình chế độ màu **16-bit RGB565** (`0x01`, `0x3A`, `0x36`, `0x11`, `0x29`), thiết lập cửa sổ ghi pixel (`Window`), tô khối theo buffer 480 byte (`LCD_Fill`).
  - Tích hợp bảng ký tự `5×7` (ASCII `32..126`), phóng to 2× thành ô `12×16 px` (`LCD_Text`, tối đa 20 ký tự/dòng).
- Xây dựng giao diện giám sát thời gian thực trong `Core/Src/app.c` (`DrawFrame`, `DrawBar`, `DrawUI`, `Line`, `Refresh`):
  - Áp dụng kỹ thuật **dirty-checking theo từng dòng** (chỉ vẽ lại khi chuỗi ký tự hoặc màu sắc thay đổi) giúp hiển thị mượt, loại bỏ hoàn toàn hiện tượng nhấp nháy.
  - Hiển thị đầy đủ: loại thẻ (`SDSC`/`SDHC`/`SDXC`), hệ tệp (`FAT12`/`FAT16`/`FAT32`), dung lượng Tổng / Đã dùng / Còn lại (tự đổi `MB`/`GB`), thanh tiến trình dung lượng (tự đổi đỏ khi ≥ 90%), trạng thái kết nối USB, trạng thái hoạt động và tốc độ Đọc/Ghi (`KB/s`) cập nhật mỗi 1 giây.
- Xử lý tương tác người dùng: thuật toán chống dội nút nhấn `USER` 50 ms (`PollButton`) kèm cảnh báo `"RUT CAP USB TRUOC"` nếu đang cắm cáp USB; điều khiển LED xanh (đọc) và LED đỏ (ghi) theo cửa sổ hoạt động 300 ms.

---

## 3. Giới thiệu đề tài & Yêu cầu hệ thống

Đề tài xây dựng thiết bị **Đầu đọc thẻ nhớ SD** hoạt động trên kit **STM32F429I-DISC1**, vừa cho phép máy tính truy cập thẻ như một ổ đĩa USB tiêu chuẩn, vừa hiển thị trực tiếp thông số dung lượng và tốc độ truyền tải lên màn hình LCD:

| Hạng mục | Giải pháp triển khai |
| :--- | :--- |
| Giao tiếp thẻ nhớ microSD | Module `OKY3001` kết nối qua `SPI4` (khởi tạo `328 kHz`, chạy `10.5 MHz`), hỗ trợ **SDSC / SDHC / SDXC** và rút/cắm thẻ nóng |
| Kết nối máy tính | **USB Mass Storage Class (MSC)** qua cổng `CN6` (`USB_OTG_HS` chế độ FS), đọc/ghi/xóa file trực tiếp không cần cài driver |
| Đọc dung lượng & Hệ tệp | Thư viện **FatFs** đọc định dạng **FAT12 / FAT16 / FAT32**, tính chính xác dung lượng tổng, đã dùng và còn lại |
| Hiển thị trực quan | Màn hình TFT `ILI9341` (240×320, RGB565) trên board điều khiển qua `SPI5`, chống nhấp nháy theo từng dòng |
| Ghi log cục bộ & Cảnh báo | Nút xanh `USER` (`PA0`) ghi thêm dòng mới vào `LOG.TXT` (chỉ cho phép khi đã rút cáp USB để tránh hỏng hệ tệp) |
| Báo hiệu hoạt động & Debug | LED xanh (`PG13`) báo đọc, LED đỏ (`PG14`) báo ghi; log chi tiết qua `USART1` (`115200 8N1`) trên cổng ST-LINK `CN1` |

---

## 4. Thiết kế phần cứng & Sơ đồ kết nối

- **Kit phát triển**: `STM32F429I-DISC1`, vi điều khiển `STM32F429ZIT6` (ARM Cortex-M4F, 2 MB Flash, 192 KB SRAM + 64 KB CCMRAM, chạy tại **168 MHz**).
- **Module mở rộng**: Module đọc thẻ microSD **OKY3001** (tích hợp IC ổn áp 3.3V và mạch chuyển mức logic).
- **Cổng kết nối USB**:
  - **CN1 (mini-USB ST-LINK)**: cấp nguồn cho kit, nạp firmware và xem log debug qua cổng COM ảo (`USART1`).
  - **CN6 (micro-USB OTG HS)**: nối với máy tính để sử dụng thẻ nhớ như một ổ USB Mass Storage.

### 4.1. Đấu nối module microSD `OKY3001`

| Chân module `OKY3001` | Chân kit `STM32F429I-DISC1` | Cấu hình phần mềm | Ghi chú |
| :---: | :---: | :--- | :--- |
| `CS` | `PE4` | `SD_CS` — GPIO Output Push-Pull (mặc định `HIGH`) | Chọn chip thẻ SD |
| `SCK` | `PE2` | `SPI4_SCK` (AF5, Medium Speed) | Xung nhịp SPI4 |
| `MOSI` | `PE6` | `SPI4_MOSI` (AF5, Medium Speed) | Dữ liệu MCU → Thẻ |
| `MISO` | `PE5` | `SPI4_MISO` (AF5, **Pull-up nội**) | Dữ liệu Thẻ → MCU |
| `VCC` | `5V` | Nguồn 5V từ kit | **Lưu ý**: Module có ổn áp 3.3V, **không nối vào chân 3V** |
| `GND` | `GND` | Mass chung | — |

### 4.2. Các ngoại vi tích hợp trên board được sử dụng

| Ngoại vi | Chân MCU | Cấu hình phần mềm | Chức năng |
| :--- | :---: | :--- | :--- |
| LCD `ILI9341` (`SPI5`) | `PF7`, `PF9`, `PC2`, `PD13`, `PD12` | `SPI5_SCK`, `SPI5_MOSI` (`5.25 MHz`), `LCD_CS`, `LCD_DC`, `LCD_RD` | Hiển thị giao diện giám sát 240×320 RGB565 |
| Cảm biến Gyro (tránh xung đột) | `PC1` | `GYRO_CS` — GPIO Output, kéo mức **`1`** | Ngắt chọn Gyro vì dùng chung bus `SPI5` với LCD |
| USB OTG HS (cổng `CN6`) | `PB14`, `PB15`, `PB13` | `USB_OTG_HS_DM`, `USB_OTG_HS_DP`, `USB_VBUS` (GPIO Input) | USB Mass Storage + phát hiện trạng thái cắm cáp |
| Nút nhấn `USER` | `PA0` | `BTN` — GPIO Input (chống dội 50 ms) | Ghi thêm 1 dòng vào tệp `LOG.TXT` |
| LED báo trạng thái | `PG13` / `PG14` | `LED_GREEN` / `LED_RED` — GPIO Output | Xanh sáng = PC đang đọc; Đỏ sáng = PC đang ghi |
| Debug UART (ST-LINK `CN1`) | `PA9`, `PA10` | `USART1_TX`, `USART1_RX` (`115200 8N1`) | Xuất log chẩn đoán qua `printf` |

---

## 5. Kiến trúc phần mềm & Thiết kế chi tiết

### 5.1. Cấu trúc thư mục mã nguồn

```text
stm32-sd-card-reader/
├── sd_.ioc                                    # Cấu hình STM32CubeMX (Clock 168 MHz, SPI4/5, USB, FatFs, USART1)
├── STM32F429ZITX_FLASH.ld                     # Linker script Flash (STM32F429ZIT6)
├── Core/
│   ├── Inc/
│   │   ├── main.h                             # Định nghĩa chân phần cứng & khai báo hàm chính
│   │   ├── stm32f4xx_hal_conf.h               # Cấu hình các module HAL sử dụng
│   │   ├── stm32f4xx_it.h                     # Khai báo các trình phục vụ ngắt
│   │   ├── sd_spi.h                           # Giao diện driver thẻ SD chế độ SPI
│   │   ├── lcd.h                              # Giao diện driver LCD ILI9341 & bảng màu RGB565
│   │   ├── font5x7.h                          # Bảng font ASCII 5×7 (ký tự 32..126)
│   │   └── app.h                              # Giao diện ứng dụng & callback chia sẻ với USB/FatFs
│   └── Src/
│       ├── main.c                             # Clock 168 MHz, khởi tạo ngoại vi, redirect printf, vòng lặp chính
│       ├── stm32f4xx_hal_msp.c                # Cấu hình MSP cho SPI4, SPI5, USART1
│       ├── stm32f4xx_it.c                     # SysTick_Handler, OTG_HS_IRQHandler, Fault handlers
│       ├── sd_spi.c                           # Driver thẻ SD qua SPI4 (Init, CSD, Read/Write, CMD13, Lock)
│       ├── lcd.c                              # Driver ILI9341 qua SPI5 (Window, Fill, Text 12×16)
│       └── app.c                              # Quản lý UI chống nháy, nút bấm, LED, quét FatFs & ghi LOG.TXT
├── FATFS/
│   ├── App/fatfs.c                            # Khởi tạo đối tượng USERFatFS
│   └── Target/
│       ├── ffconf.h                           # Cấu hình FatFs (sector 512 B, FAT12/16/32, _FS_LOCK = 2)
│       └── user_diskio.c                      # Cầu nối tầng Disk I/O giữa FatFs và sd_spi
├── USB_DEVICE/
│   ├── App/
│   │   ├── usb_device.c                       # Khởi tạo USB Device HS + đăng ký lớp MSC
│   │   ├── usbd_desc.c                        # Bộ mô tả thiết bị USB (Descriptors)
│   │   └── usbd_storage_if.c                  # Giao tiếp USB MSC ↔ sd_spi + thống kê đọc/ghi
│   └── Target/usbd_conf.c                     # Cấu hình tầng thấp HAL PCD cho USB_OTG_HS
├── Drivers/                                   # CMSIS & STM32F4xx HAL Driver (STM32CubeMX sinh ra)
└── Middlewares/                               # ST USB Device Library (MSC) & FatFs R0.12c
```

### 5.2. Kiến trúc phân lớp & Luồng dữ liệu

```mermaid
flowchart TD
    PC["Máy tính (PC - Cổng CN6)"] <-->|"USB Mass Storage (OTG_HS_IRQ)"| MSC["USB MSC Layer (usbd_storage_if.c)"]
    APP["Ứng dụng chính (app.c): UI, Nút USER, LED, Quét dung lượng"] -->|"Đọc/Ghi tệp FAT"| FATFS["FatFs + Disk I/O (user_diskio.c)"]
    APP -->|"Vẽ giao diện chống nháy"| LCD["Driver LCD ILI9341 (lcd.c / SPI5)"]
    APP -->|"Log debug 115200 8N1"| UART["USART1 (ST-LINK CN1)"]

    MSC -->|"Khóa ngắt OTG_HS_IRQn"| SD["Driver Thẻ SD (sd_spi.c / SPI4)"]
    FATFS -->|"Khóa ngắt OTG_HS_IRQn"| SD
    SD <-->|"SPI 328 kHz -> 10.5 MHz"| CARD["Module microSD OKY3001"]
    LCD -->|"SPI5 5.25 MHz (GYRO_CS = 1)"| TFT["Màn hình TFT 240x320"]
```

### 5.3. Cơ chế đồng bộ & Thông số kỹ thuật chính
- **Đồng bộ truy cập bus `SPI4`**: Cả vòng lặp chính (`FatFs`) và ngắt USB (`OTG_HS_IRQHandler`) đều truy cập chung `SPI4`. Mọi thao tác đọc/ghi block và kiểm tra thẻ sống trong `sd_spi.c` đều được bảo vệ bằng cặp hàm `Lock()` / `Unlock()` (tạm tắt `OTG_HS_IRQn` trong lúc truyền SPI) để tránh chồng khung lệnh.
- **Đồng bộ hệ tệp giữa PC và MCU**:
  - Khi máy tính ghi dữ liệu qua USB, `App_UsbWrite()` tăng bộ đếm `v_wrSeq`. Nếu `ScanVolume()` đang chạy dở, hàm `App_DuringScan()` (được gọi trong mỗi lần `USER_read()`) sẽ lập tức hủy lượt quét để tránh tính sai dung lượng, sau đó đợi PC dừng ghi quá `1.5 s` (hoặc đợi rút cáp USB) rồi tự động mount và đếm lại cluster trống (`free_clst = 0xFFFFFFFF`).
  - Khi người dùng bấm nút `USER` để ghi `LOG.TXT`, firmware chỉ cho phép thực hiện khi đã rút cáp USB và bật cờ `v_fwWriting = 1` để đảm bảo tính toàn vẹn dữ liệu FAT.
- **Thông số hiển thị & cập nhật**:
  - Màn hình dọc `240 × 320 px`, ký tự `12 × 16 px` (20 ký tự/dòng), làm mới giao diện mỗi `200 ms` (chỉ vẽ lại các dòng thay đổi).
  - Tốc độ đọc/ghi (`KB/s`) tính trung bình mỗi `1000 ms`; LED xanh/đỏ giữ trạng thái sáng trong cửa sổ `300 ms` sau mỗi lần PC đọc/ghi.
  - Tự động kiểm tra rút/cắm thẻ định kỳ mỗi `500 ms` (`PollCard`).

---

## 6. Hướng dẫn biên dịch (Build), Nạp firmware & Kiểm thử

### 6.1. Công cụ yêu cầu
- **STM32CubeIDE** (khuyến nghị phiên bản `2.3.0` trở lên).
- Phần mềm đọc cổng Serial (PuTTY, Tera Term, minicom, hoặc Serial Monitor tích hợp sẵn) để xem log debug.
- Thẻ nhớ microSD định dạng **FAT12 / FAT16 / FAT32** *(lưu ý: `exFAT` và `NTFS` không được FatFs đọc dung lượng, dù máy tính vẫn truy cập bình thường qua USB Mass Storage)*.

### 6.2. Các bước biên dịch và nạp firmware
1. Mở **STM32CubeIDE**, chọn *File → Import → Existing Projects into Workspace*, trỏ tới thư mục `stm32-sd-card-reader`.
2. Biên dịch dự án bằng *Project → Build Project*.
3. Cắm cáp mini-USB vào cổng **CN1 (ST-LINK)** trên kit STM32F429I-DISC1 rồi nhấn **Run** (hoặc **Debug**) để nạp firmware.
4. (Tùy chọn) Mở cổng COM ảo của ST-LINK ở cấu hình **`115200 8N1`** để theo dõi log khởi động `[APP]`, nhận thẻ `[SD]`, quét dung lượng `[FS]` và ghi log `[LOG]`.

### 6.3. Quy trình kiểm thử nhanh trên mạch thật
1. **Kiểm tra nhận thẻ & LCD**: Cấp nguồn qua `CN1`, cắm thẻ microSD FAT32 vào module `OKY3001` → LCD hiển thị loại thẻ (`SDHC`/`SDXC`/`SDSC`), hệ tệp (`FAT32`), dung lượng Tổng / Đã dùng / Còn lại, thanh tiến trình và trạng thái `TT: SAN SANG`.
2. **Kiểm tra rút/cắm thẻ nóng**: Rút thẻ khỏi module → LCD chuyển sang `KHONG CO` / `TT: CHO CAM THE`; cắm lại thẻ → kit tự khởi tạo lại và quét dung lượng.
3. **Kiểm tra USB Mass Storage**: Cắm thêm cáp micro-USB vào cổng **CN6** nối với máy tính → LCD hiện `USB: Da ket noi PC`, máy tính tự nhận ổ đĩa `SD Card Reader`; copy/xóa thử file → LED xanh sáng khi đọc, LED đỏ sáng khi ghi, tốc độ Đọc/Ghi hiển thị theo `KB/s` và dung lượng tự cập nhật sau khi PC ghi xong.
4. **Kiểm tra ghi `LOG.TXT` bằng nút `USER`**:
   - Khi đang cắm cáp `CN6`, bấm nút `USER` → LCD hiện cảnh báo `RUT CAP USB TRUOC`.
   - Rút cáp `CN6`, bấm nút `USER` → LCD báo `DA GHI LOG.TXT`; cắm lại `CN6` và mở tệp `LOG.TXT` trên PC để kiểm tra dòng ghi mới (`Lan <n>, t = <tick> ms`).

### 6.4. Xử lý sự cố nhanh khi lắp mạch
- **Không nhận thẻ / lỗi đọc khi chạy tốc độ cao**: Kiểm tra nguồn module `OKY3001` phải nối **5V** (không nối 3V); nếu dây nối dài gây nhiễu, giảm tốc độ chạy trong `Core/Src/sd_spi.c` bằng cách đổi `SD_SPEED_RUN` từ `SPI_BAUDRATEPRESCALER_8` (`10.5 MHz`) xuống `_16` (`5.25 MHz`) hoặc `_32` (`2.625 MHz`).
- **Màn hình LCD bị ngược chiều**: Đổi tham số lệnh `0x36` (MADCTL) trong hàm `LCD_Init()` tại `Core/Src/lcd.c` từ `0x48` sang `0x88`.
- **LCD báo `KHONG PHAI FAT` / `CAN FORMAT FAT`**: Format lại thẻ nhớ sang **FAT32** trên máy tính.
