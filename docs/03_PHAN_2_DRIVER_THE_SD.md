# Phần 2. Lắp module microSD và driver thẻ SD

## 1. Tóm tắt 30 giây

> Phần 2 giúp kit “nói chuyện” được với thẻ nhớ. Phần cứng là 6 sợi dây nối module OKY3001 vào SPI4. Phần mềm là `sd_spi.c`: đánh thức thẻ, nhận ra loại thẻ, đọc và ghi từng sector 512 byte. Cả máy tính lẫn FatFs đều phải đi qua driver này. Thiếu nó thì kit không đọc được gì.

## 2. Khi demo, phần này thấy ở đâu

| Nhìn vào | Chứng minh điều gì |
|---|---|
| LCD: `The: SDSC` | Khởi tạo xong, nhận đúng loại thẻ |
| Log: `[SD] SDSC, 1984000 sector` | Đọc được CSD, tính đúng dung lượng |
| Rút thẻ → `KHONG CO`, cắm lại → hiện lại | `SD_CheckAlive` và khởi tạo lại |
| Tốc độ `Doc`, `Ghi` | Đọc, ghi nhiều sector ở 10,5 MHz |
| Hai mã SHA-256 giống nhau | Dữ liệu ghi xuống không sai bit nào |

Luồng giải thích chính: [Luồng 2](01_LUONG_HOAT_DONG.md#luồng-2-nhận-thẻ-và-hiện-dung-lượng) và [Luồng 3](01_LUONG_HOAT_DONG.md#luồng-3-rút-thẻ-rồi-cắm-lại).

## 3. Đấu dây

![Sơ đồ mạch](hinh/so_do_mach.png)

| Module | Kit | Vai trò |
|---|---|---|
| CS | PE4 | Chọn thẻ: 0 = đang nói với thẻ |
| SCK | PE2 | Xung nhịp, kit phát |
| MOSI | PE6 | Kit gửi → thẻ |
| MISO | PE5 (kéo lên) | Thẻ gửi → kit |
| VCC | **5V** | Vào IC ổn áp AMS1117 trên module |
| GND | GND | Đất chung |

- MOSI nối MOSI, MISO nối MISO. Không nối chéo như TX/RX của UART, vì tên đã ghi rõ chiều.
- Dây càng ngắn càng tốt. Dây dài làm sườn xung méo, sai ở tốc độ cao.

## 4. SPI truyền một byte

![SPI một byte](hinh/spi_mot_byte.png)

Muốn **nhận** một byte, kit vẫn phải **gửi** một byte (thường là `0xFF`), vì chỉ kit mới phát được xung nhịp. Hàm [`Xfer`](../Core/Src/sd_spi.c#L54) làm việc này. Cấu hình là **mode 0**: SCK nghỉ ở mức 0, đọc bit ở sườn lên (slide chương 4, tr. 5).

## 5. Gửi lệnh cho thẻ

![Khung lệnh](hinh/khung_lenh_sd.png)

Code: [`SendCmd`](../Core/Src/sd_spi.c#L82), [`RecvData`](../Core/Src/sd_spi.c#L111).

**CRC giả:** ở chế độ SPI thẻ mặc định không kiểm tra CRC của lệnh. Chỉ CMD0 và CMD8 cần CRC đúng, nên code ghi sẵn `0x95` và `0x87`.

## 6. Khởi tạo thẻ

![Khởi tạo thẻ](hinh/khoi_tao_the.png)

Code: [`SD_Init`](../Core/Src/sd_spi.c#L153).

| Vì sao | Trả lời |
|---|---|
| Bắt đầu ở 328 kHz | Chuẩn SD yêu cầu lúc khởi tạo không quá 400 kHz. 84 MHz ÷ 256 = 328 kHz |
| Phát ≥ 74 xung với CS = 1 | Thẻ cần chừng đó xung để tự chuẩn bị sau khi có điện |
| CMD55 đứng trước ACMD41 | ACMD là lệnh “mở rộng”, phải báo trước bằng CMD55 |
| `s_ready = 1` đặt cuối cùng | Ngắt USB thấy cờ này mới được dùng thẻ. Bật sớm thì hai bên chen nhau |

### SDSC và SDHC khác nhau ở cách ghi địa chỉ

| | SDSC (thẻ của nhóm) | SDHC, SDXC |
|---|---|---|
| Dung lượng | Tới 2 GB | Trên 2 GB |
| Muốn đọc sector 100 | Gửi `100 × 512 = 51200` | Gửi `100` |
| Biết nhờ | CCS = 0 trong CMD58 | CCS = 1 |

Một dòng code lo việc này: `addr = (s_type == SD_HC) ? lba : lba * SECTOR;`

### Tính dung lượng từ CSD

CSD là 16 byte lý lịch của thẻ. Với SDSC, [`ReadCapacity`](../Core/Src/sd_spi.c#L134) tính:

```text
số sector = (C_SIZE + 1) × 2^(C_SIZE_MULT + 2) × 2^READ_BL_LEN ÷ 512
```

Thẻ của nhóm ra 1 984 000 = 3875 × 512. Nhân 512 byte thành 1 015 808 000 byte, khoảng 969 MB. LCD hiện 967 MB vì nó chỉ tính vùng dữ liệu: phần đầu thẻ dành cho bảng phân vùng, bảng FAT và thư mục gốc, còn khoảng 1 MB cuối thẻ nằm ngoài phân vùng.

## 7. Đọc và ghi sector

![Đọc ghi sector](hinh/doc_ghi_sector.png)

Code: [`ReadOnce`](../Core/Src/sd_spi.c#L227), [`WriteOnce`](../Core/Src/sd_spi.c#L243).

**Ghi chậm hơn đọc** vì sau mỗi khối thẻ phải ghi vào bộ nhớ flash bên trong. Trong lúc đó thẻ giữ MISO ở mức 0, [`WaitReady`](../Core/Src/sd_spi.c#L72) chờ tối đa 500 ms.

**Khi có lỗi:** [`SD_ReadBlocks`](../Core/Src/sd_spi.c#L263) và [`SD_WriteBlocks`](../Core/Src/sd_spi.c#L279) thử lại tối đa 3 lần. Vẫn lỗi thì đặt `s_ready = 0`, và `PollCard` sẽ khởi tạo lại thẻ.

## 8. Khóa bus SPI4

![Khóa bus](hinh/khoa_bus_spi.png)

Code: [`Lock`](../Core/Src/sd_spi.c#L35), [`Unlock`](../Core/Src/sd_spi.c#L42).

`Lock` nhớ lại ngắt USB **đang bật hay tắt**, `Unlock` chỉ bật lại nếu trước đó nó đang bật. Nhờ vậy khóa vẫn đúng khi hàm được gọi từ những chỗ khác nhau.

## 9. Phát hiện rút thẻ

[`SD_CheckAlive`](../Core/Src/sd_spi.c#L210) gửi CMD13 (hỏi trạng thái). Có thẻ thì trả lời `0x00 0x00`. Không có thẻ thì MISO được kéo lên, chỉ đọc được `0xFF`.

## 10. Tự thử trên kit

| # | Làm gì | Đoán trước rồi xem |
|---|---|---|
| 1 | Đổi `SD_SPEED_RUN` sang `SPI_BAUDRATEPRESCALER_32` (2,6 MHz), nạp lại, chép file 5 MB | `Ghi` trên LCD giảm bao nhiêu? |
| 2 | Thêm `printf` in `ocr[0]` sau CMD58 | Bit 6 (CCS) bằng 0 với thẻ SDSC |
| 3 | Mượn một thẻ SDHC, cắm vào | LCD hiện `SDHC`, `FAT32` |
| 4 | Rút thẻ khi kit đang chạy một mình | Bao lâu thì hiện `KHONG CO`? |

Bài 3 nhóm **chưa thử**, nên làm trước khi bảo vệ.

## 11. Câu thầy hay hỏi

<details><summary><b>1. Vì sao dùng chế độ SPI, không dùng chế độ SD 4 bit?</b></summary>

Module chỉ đưa ra chân SPI. SPI đơn giản, ít dây, có trong bài học. Đổi lại chậm hơn vì mỗi xung chỉ truyền 1 bit.
</details>
<details><summary><b>2. Làm sao thẻ biết phải vào chế độ SPI?</b></summary>

Khi nhận CMD0 mà CS đang ở mức 0 thì thẻ chuyển sang chế độ SPI, tới khi mất điện.
</details>
<details><summary><b>3. 10,5 MHz thì tối đa được bao nhiêu? Sao chỉ đo được khoảng 280 KB/s?</b></summary>

10,5 triệu bit ÷ 8 ≈ 1,3 MB/s là mức lý thuyết. Thực tế mất thêm thời gian gửi lệnh, chờ thẻ, và mỗi khối phải đi qua USB xong mới tới SPI. CPU cũng tự gửi từng byte, không dùng DMA.
</details>
<details><summary><b>4. Vì sao đọc nhiều sector bằng một lệnh nhanh hơn?</b></summary>

Mỗi lệnh có phần mào đầu: 6 byte lệnh, chờ R1, chờ dữ liệu. CMD18 chỉ tốn một lần mào đầu cho 16 sector.
</details>
<details><summary><b>5. Lock tắt ngắt USB thì PC có mất dữ liệu không?</b></summary>

Không. Phần cứng USB tự trả lời NAK và PC gửi lại. Khi Unlock, ngắt đang chờ sẽ được xử lý.
</details>
<details><summary><b>6. Vì sao không tắt hết ngắt?</b></summary>

SysTick phải tiếp tục chạy, nếu không `HAL_GetTick()` đứng yên và các vòng chờ không bao giờ hết giờ.
</details>
<details><summary><b>7. Vì sao lúc SD_Init không cần Lock?</b></summary>

Trong lúc đó `s_ready = 0`. Ngắt USB thấy vậy thì trả lời “chưa có đĩa” và không đụng tới SPI4.
</details>
<details><summary><b>8. Dữ liệu có thể sai trên dây không, kiểm tra thế nào?</b></summary>

Có thể. Khi ghi, thẻ trả lời `0x05` nếu nhận khối thành công, sau đó code hỏi CMD13. Khi đọc, code bỏ qua CRC nên không tự phát hiện sai bit, đây là điểm có thể cải tiến. Nhóm kiểm tra bằng cách so SHA-256 file 50 MB: giống hệt.
</details>

## 12. Lời nói mẫu khi demo

> “Khi cắm thẻ, em chạy SPI4 chậm ở 328 kHz để hỏi thẻ là loại gì. Thẻ này là SDSC, có 1 984 000 sector, như thầy thấy trên log. Nhận xong em tăng lên 10,5 MHz. Giờ em rút thẻ: trong vòng nửa giây kit gửi CMD13 không thấy trả lời nên báo KHONG CO. Cắm lại thì kit tự khởi tạo, không cần reset.”

## 13. Slide nên đọc

| Slide | Trang | Nội dung |
|---|---|---|
| Chương 2 | 40 | SPI, vai trò master và slave |
| Chương 4 | 3–8 | SPI: 4 dây, 4 mode, giao dịch |
| Chương 4 | 9–13 | Bài RC522, cũng dùng SPI trên kit này |
| Chương 6 | 17, 31 | Miền găng, mutex: so với cách khóa bằng tắt ngắt |

Bộ lệnh của thẻ SD không có trong slide, học ở mục 5–7 của file này.
