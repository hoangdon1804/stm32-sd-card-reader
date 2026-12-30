# Phần 1. Phần cứng, CubeMX, clock, nguồn và tích hợp

## 1. Tóm tắt 30 giây

> Phần 1 là nền móng: chọn chân cho từng linh kiện để không đụng nhau, tạo xung nhịp đúng cho CPU và USB, cấp nguồn, cho phép ngắt với đúng thứ tự ưu tiên, và ghép code của ba phần kia vào một chương trình. Sai clock thì máy tính không nhận USB. Sai ưu tiên ngắt thì kit có thể treo.

## 2. Khi demo, phần này thấy ở đâu

| Nhìn vào | Chứng minh điều gì |
|---|---|
| Kit sáng đèn, màn hình chạy | Nguồn và clock đúng |
| Log trên cổng COM: `[APP] SD card reader khoi dong` | USART1 và `printf` đúng |
| Máy tính nhận ổ đĩa | USB có đúng 48 MHz |
| LCD và thẻ chạy cùng lúc, không nhiễu nhau | Chia chân đúng |
| Rút cáp CN6, kit vẫn chạy | Nguồn lấy từ CN1 |

Luồng giải thích chính: [Luồng 1. Bật nguồn](01_LUONG_HOAT_DONG.md#luồng-1-bật-nguồn).

## 3. Sơ đồ chân và cách tránh xung đột

![Sơ đồ chân](hinh/so_do_chan.png)

Ba quy tắc khi chọn chân:

1. **Chân có sẵn trên kit thì phải theo mạch.** LCD, USB, nút, LED đã hàn cố định.
2. **Thẻ nhớ dùng bộ chân còn trống.** PE2, PE4, PE5, PE6 không nối với SDRAM, LCD hay cảm biến nào, và có sẵn chức năng SPI4.
3. **Chỗ buộc phải dùng chung thì tách bằng chân chọn.** LCD và gyro cùng nằm trên SPI5. Giữ `GYRO_CS` (PC1) = 1 để gyro im lặng.

**Vì sao không dùng SDIO cho nhanh hơn?** Module của nhóm chỉ đưa ra giao tiếp SPI. Ngoài ra SDIO 4 bit cần PC8–PC12 và PD2, mà PC9 đã nối với cảm ứng, PC10 đã nối với LCD.

Các chân được đặt trong [`MX_GPIO_Init`](../Core/Src/main.c#L283) và [`stm32f4xx_hal_msp.c`](../Core/Src/stm32f4xx_hal_msp.c). Chân CS được đặt mức 1 **trước** khi chuyển thành output, để không linh kiện nào bị chọn nhầm lúc khởi động.

## 4. Nguồn: hai cổng USB, hai việc khác nhau

![Đường nguồn](hinh/nguon_dien.png)

| Cổng | Cấp điện cho kit? | Việc của nó |
|---|---|---|
| **CN1** (mini-USB) | **Có** | Cấp nguồn, nạp code, xem log |
| **CN6** (micro-USB) | **Không** | Truyền dữ liệu USB. VBUS chỉ báo cho PB13 biết đã cắm cáp |

> **Nói cho đúng.** README viết “kiểm tra cấp nguồn qua 2 cổng CN1 và CN6”. Theo schematic trang 5, VBUS của CN6 không nối vào đường 5V của kit. Khi trình bày, nên nói: “kit lấy nguồn từ CN1; CN6 là cổng dữ liệu, kit đọc VBUS của nó ở chân PB13 để biết cáp đã cắm”.

**Module OKY3001 dùng 5V.** Module có IC ổn áp AMS1117 hạ xuống 3,3V cho thẻ. Nối vào chân 3V thì sau ổn áp không còn đủ áp cho thẻ.

## 5. Clock: vì sao 168 MHz

![Cây clock](hinh/cay_clock.png)

Tính tay được thì không sợ bị hỏi:

```text
8 MHz ÷ 4 (M) = 2 MHz
2 MHz × 168 (N) = 336 MHz
336 ÷ 2 (P) = 168 MHz   → CPU
336 ÷ 7 (Q) = 48 MHz    → USB
```

| Tham số | Giá trị | Vì sao |
|---|---|---|
| Nguồn | HSE, thạch anh 8 MHz | USB cần xung nhịp rất chính xác, bộ dao động nội HSI không đủ |
| PLLQ | 7 | Để ra đúng 48 MHz |
| APB1 | 168 ÷ 4 = 42 MHz | Tối đa cho phép 45 MHz |
| APB2 | 168 ÷ 2 = 84 MHz | Tối đa 90 MHz. SPI4, SPI5, USART1 nằm ở đây |
| Flash | 5 wait state | Flash chậm hơn CPU, CPU phải chờ thêm 5 nhịp khi đọc |

Code: [`SystemClock_Config`](../Core/Src/main.c#L128). Slide chương 3, tr. 69–71 đặt 180 MHz. Bài USB HID ở slide chương 4, tr. 70 đặt 168 MHz, cùng lý do với dự án này.

## 6. Ngắt và thứ tự ưu tiên

![Ưu tiên ngắt](hinh/uu_tien_ngat.png)

| Ngắt | Ưu tiên | Hàm |
|---|---|---|
| SysTick, mỗi 1 ms | **0** (cao nhất) | [`SysTick_Handler`](../Core/Src/stm32f4xx_it.c#L183) |
| USB OTG_HS | **5** | [`OTG_HS_IRQHandler`](../Core/Src/stm32f4xx_it.c#L204) |

CubeMX mặc định cho SysTick mức thấp nhất, nhóm phải tự đổi thành 0. Slide chương 3, tr. 79 nhắc đúng vấn đề này với `HAL_Delay`.

## 7. UART và `printf`

```c
int __io_putchar(int ch)                       // main.c, dòng 67
{
  HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 10);
  return ch;
}
```

`printf` tạo ra từng ký tự và đưa cho `__io_putchar`. Hàm này gửi ký tự ra PA9, qua ST-LINK tới máy tính. Một ký tự ở 115200 baud mất khoảng 87 µs (10 bit), nên **không gọi `printf` trong ngắt USB**.

Đọc log trên Linux:

```bash
stty -F /dev/ttyACM0 115200 raw -echo && cat /dev/ttyACM0
```

Trên Windows dùng PuTTY hoặc Tera Term: chọn cổng COM của ST-LINK, 115200, 8N1.

## 8. Tích hợp: bốn phần gặp nhau ở đâu

| Chỗ gặp | Giữa phần nào | Hàm |
|---|---|---|
| Đọc, ghi sector | 2 ↔ 3 | `SD_ReadBlocks`, `SD_WriteBlocks` |
| Số byte PC đã đọc, ghi | 3 → 4 | `App_UsbRead`, `App_UsbWrite` |
| Vẽ màn hình trong lúc quét thẻ | 3 ↔ 4 | `App_DuringScan` → `Refresh` |
| Nút bấm gọi ghi file | 4 → 3 | `PollButton` → `WriteLog` |
| Tất cả chạy theo vòng | 1 | `App_Init`, `App_Loop` |

CubeMX sinh lại code sẽ xóa mọi thứ nằm ngoài vùng `USER CODE BEGIN … END`. Vì vậy phần lớn code của nhóm nằm trong file riêng (`app.c`, `sd_spi.c`, `lcd.c`).

## 9. Tự thử trên kit

| # | Làm gì | Đoán trước rồi xem |
|---|---|---|
| 1 | Chỉ cắm CN6, rút CN1 | Kit có sáng không? Vì sao? |
| 2 | Mở log, bấm RESET | Thấy đủ ba dòng `[APP]`, `[SD]`, `[FS]` |
| 3 | Đổi chuỗi trong `App_Init`, nạp lại | Log đổi theo |
| 4 | Mở `sd_.ioc` bằng CubeMX, tab Clock, đổi N thành 180 | Ô 48 MHz báo gì? (Xem xong đóng lại, **không lưu**) |

Trước bài 1, bấm Eject ổ đĩa trên máy tính.

## 10. Câu thầy hay hỏi

<details><summary><b>1. Vì sao không chạy tối đa 180 MHz?</b></summary>

180 MHz cần VCO 360 MHz. 360 chia số nguyên nào cũng không ra 48 MHz mà USB bắt buộc phải có.
</details>
<details><summary><b>2. USB cần 48 MHz để làm gì?</b></summary>

USB Full Speed chạy 12 Mbit/s và không có dây xung nhịp. Khối USB lấy mẫu mỗi bit 4 lần để tìm ranh giới bit: 12 × 4 = 48.
</details>
<details><summary><b>3. Làm sao biết các chân không xung đột?</b></summary>

Đối chiếu schematic của kit và tab Pinout của CubeMX. Mỗi chân chỉ gán một việc. Riêng SPI5 dùng chung cho LCD và gyro thì khóa gyro bằng PC1 = 1.
</details>
<details><summary><b>4. Chỉ cắm CN6 thì kit có chạy không?</b></summary>

Không. VBUS của CN6 không nối vào đường 5V của kit.
</details>
<details><summary><b>5. Tại sao ưu tiên SysTick phải cao hơn USB?</b></summary>

Driver thẻ chạy trong ngắt USB và dùng `HAL_GetTick()` để biết khi nào hết giờ chờ. SysTick không chen vào được thì đồng hồ đứng yên, rút thẻ đúng lúc đó là treo.
</details>
<details><summary><b>6. MSP là gì?</b></summary>

Là chỗ HAL để riêng việc bật clock và gán chức năng chân cho từng ngoại vi. `HAL_SPI_Init` tự gọi `HAL_SPI_MspInit` trong `stm32f4xx_hal_msp.c`.
</details>
<details><summary><b>7. Vì sao không dùng FreeRTOS?</b></summary>

Chỉ có hai luồng việc: USB trong ngắt và phần còn lại trong vòng lặp. Vòng lặp chính đủ dùng, thêm RTOS sẽ phải thêm cơ chế khóa phức tạp hơn.
</details>
<details><summary><b>8. PE5 kéo lên để làm gì?</b></summary>

Khi không có thẻ, dây MISO không ai điều khiển. Kéo lên thì đọc được 0xFF ổn định, driver hiểu là không có thẻ.
</details>

## 11. Lời nói mẫu khi demo

> “Em cắm cáp CN1. Điện 5V qua ổn áp thành 3V nuôi chip. Chương trình lấy thạch anh 8 MHz, nhân lên 168 MHz cho CPU và tách ra đúng 48 MHz cho USB. Trên cổng COM thầy thấy dòng khởi động. Thẻ nhớ dùng SPI4, màn hình dùng SPI5, tách riêng nên hai bên không phải chờ nhau.”

## 12. Slide nên đọc

| Slide | Trang | Nội dung |
|---|---|---|
| Chương 3 | 23–29 | GPIO, các chế độ chân |
| Chương 3 | 57–63 | Ngắt |
| Chương 3 | 69–71 | Cấu hình clock |
| Chương 3 | 79 | Vì sao tránh `HAL_Delay` trong ngắt |
| Chương 4 | 35–43 | UART |
| Chương 4 | 69–72 | Cấu hình USB trên đúng kit này |
