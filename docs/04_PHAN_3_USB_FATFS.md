# Phần 3. USB Mass Storage, FatFs và đồng bộ

## 1. Tóm tắt 30 giây

> Thẻ nhớ có hai bên cùng dùng: máy tính qua cáp USB, và chính kit. Phần 3 làm hai đường đi đó và đặt luật để hai bên không phá dữ liệu của nhau. Nhờ USB Mass Storage, máy tính thấy kit như một chiếc USB. Nhờ FatFs, kit tự biết dung lượng còn trống và tự ghi được file.

## 2. Khi demo, phần này thấy ở đâu

| Nhìn vào | Chứng minh điều gì |
|---|---|
| Máy tính hiện ổ `MEMORY CARD` | USB Mass Storage chạy, không cần cài driver |
| Chép, xóa file được | `STORAGE_Read_HS`, `STORAGE_Write_HS` |
| `Con lai` tự giảm, tự tăng | `ScanVolume` tính lại sau khi PC ghi |
| File `LOG.TXT` có dòng mới | FatFs và `WriteLog` |
| `RUT CAP USB TRUOC` | Luật chống ghi cùng lúc |

Luồng giải thích chính: [Luồng 4](01_LUONG_HOAT_DONG.md#luồng-4-bấm-nút-xanh) đến [Luồng 8](01_LUONG_HOAT_DONG.md#luồng-8-eject-và-rút-cáp).

## 3. Hai đường xuống một thẻ

![Hai đường](hinh/hai_duong_xuong_the.png)

| | Đường 1: máy tính | Đường 2: kit |
|---|---|---|
| Ai hiểu file và bảng FAT? | Máy tính | Thư viện FatFs |
| File của phần 3 | [`usbd_storage_if.c`](../USB_DEVICE/App/usbd_storage_if.c) | [`user_diskio.c`](../FATFS/Target/user_diskio.c), [`app.c`](../Core/Src/app.c) |
| Chạy ở đâu | Trong ngắt USB | Trong vòng lặp chính |
| Dùng khi | Chép, xóa, mở file trên PC | Tính dung lượng, ghi `LOG.TXT` |

## 4. USB: cắm cáp xong thì sao

![Enumeration](hinh/usb_lam_quen.png)

- **USB bus** là đường dây chung, máy tính làm chủ. Kit chỉ trả lời khi được hỏi.
- **Địa chỉ** do máy tính cấp. Lúc mới cắm, thiết bị nào cũng tạm dùng địa chỉ 0. Máy tính làm quen **từng thiết bị một** nên không trùng.
- **Endpoint** là hộp thư. Kit có `0x01` (nhận từ PC) và `0x81` (gửi tới PC), mỗi gói tối đa 64 byte, cộng với endpoint 0 dùng để làm quen.
- **Không cần cài driver** vì kit khai báo class `0x08`, loại thiết bị mà hệ điều hành đã có sẵn driver.
- **Tên HS nhưng tốc độ FS.** Kit dùng khối `OTG_HS`, nhưng chỉ có bộ thu phát Full Speed bên trong chip, nên chạy 12 Mbit/s.

## 5. Máy tính ra lệnh gì

Sau khi làm quen, máy tính gửi lệnh **SCSI**, bộ lệnh dùng cho ổ đĩa. Mỗi lệnh gồm: lệnh (CBW, 31 byte) → dữ liệu → kết quả (CSW, 13 byte).

| Máy tính hỏi | Lệnh | Hàm của phần 3 |
|---|---|---|
| Ổ này tên gì? | INQUIRY | Bảng `STORAGE_Inquirydata_HS`: `BTL-HN SD Card Reader` |
| Sẵn sàng chưa? | TEST UNIT READY | [`STORAGE_IsReady_HS`](../USB_DEVICE/App/usbd_storage_if.c#L210) |
| Bao nhiêu sector? | READ CAPACITY | [`STORAGE_GetCapacity_HS`](../USB_DEVICE/App/usbd_storage_if.c#L194) |
| Đọc sector | READ(10) | [`STORAGE_Read_HS`](../USB_DEVICE/App/usbd_storage_if.c#L239) |
| Ghi sector | WRITE(10) | [`STORAGE_Write_HS`](../USB_DEVICE/App/usbd_storage_if.c#L257) |

**Không có lệnh nào nói về file.** Kit chỉ thấy “ghi 16 sector, bắt đầu từ sector 11139”.

![Ghi từng khối 8 KB](hinh/ghi_tung_khoi.png)

```c
int8_t STORAGE_Write_HS(uint8_t lun, uint8_t *buf, uint32_t blk_addr, uint16_t blk_len)
{
  if (!App_MediaAvailable() || !SD_WriteBlocks(buf, blk_addr, blk_len)) { return -1; }
  App_UsbWrite((uint32_t)blk_len * 512U);   // đếm byte cho LCD, tăng v_wrSeq
  return 0;
}
```

**Vì sao trả về −1?** Thư viện kiểm tra `< 0`. Hằng `USBD_FAIL` có giá trị 3, trả về nó thì thư viện tưởng ghi thành công và PC báo chép xong trong khi dữ liệu đã mất.

## 6. FAT: thẻ được sắp xếp thế nào

![Bản đồ thẻ](hinh/ban_do_the.png)

Tính lại số trên LCD bằng tay:

```text
Tổng   = 61910 cluster × 32 sector ÷ 2048 = 967 MB       (1 MB = 2048 sector)
Trống  = số ô bằng 0 trong bảng FAT × 32 ÷ 2048
Bảng FAT dài 61912 ô × 2 byte ÷ 512 ≈ 242 sector
```

| Thao tác | Bảng FAT | Thư mục | Vùng dữ liệu |
|---|---|---|---|
| Chép 5 MB vào | Nối 320 ô thành chuỗi | Thêm một mục | Ghi 5 MB |
| Xóa 5 MB | 320 ô về 0 | Đánh dấu đã xóa | **Không đụng tới** |
| Đổi tên | Không đổi | Sửa tên | Không đụng tới |

Vì vậy xóa rất nhanh, và dung lượng trống vẫn tính đúng dù nội dung cũ còn nằm trên thẻ.

## 7. FatFs: nối thư viện với thẻ

FatFs hiểu file nhưng không biết phần cứng. Nó cần 5 hàm trong [`user_diskio.c`](../FATFS/Target/user_diskio.c):

| FatFs hỏi | Hàm | Trả lời bằng |
|---|---|---|
| Ổ sẵn sàng chưa? | `USER_initialize`, `USER_status` | `SD_IsReady()` |
| Đọc sector | [`USER_read`](../FATFS/Target/user_diskio.c#L105) | `SD_ReadBlocks()` |
| Ghi sector | [`USER_write`](../FATFS/Target/user_diskio.c#L128) | `SD_WriteBlocks()` |
| Việc khác | [`USER_ioctl`](../FATFS/Target/user_diskio.c#L150) | Số sector, cỡ sector |

[`WriteLog`](../Core/Src/app.c#L193) dùng FatFs: `f_open` → `f_lseek` tới cuối → `f_write` → `f_close`. Mỗi lần bấm nút ghi đúng một dòng, ví dụ `Lan 1, t = 55248 ms`: lần thứ mấy kể từ lúc bật kit, và số mili giây kit đã chạy.

## Đồng bộ 1: không để hai bên cùng ghi

Máy tính giữ một **bản sao bảng FAT trong RAM** của nó. Nếu kit tự ghi file và lấy cluster 100, máy tính không biết, vẫn tưởng 100 trống rồi ghi file khác vào. Hai file đè nhau, hệ tệp hỏng.

| Lớp bảo vệ | Code | Có tác dụng khi |
|---|---|---|
| **Chính** | [`PollButton`](../Core/Src/app.c#L243) hỏi [`CablePlugged`](../Core/Src/app.c#L43) (PB13). Có cáp thì không ghi | Suốt thời gian cắm cáp |
| Phụ | `v_fwWriting = 1` làm [`App_MediaAvailable`](../Core/Src/app.c#L27) trả về 0 | Cáp được cắm đúng lúc kit đang ghi dở |

> Bảng phân công chỉ nhắc cờ `v_fwWriting`. Khi thầy hỏi, hãy nói **lớp chính là kiểm tra cáp**, cờ chỉ che một khoảng rất ngắn.

## Đồng bộ 2: mỗi lúc chỉ một bên dùng dây SPI

`Lock()` và `Unlock()` trong driver tạm tắt ngắt USB. Hình và giải thích ở [phần 2, mục 8](03_PHAN_2_DRIVER_THE_SD.md#8-khóa-bus-spi4).

## Đồng bộ 3: tính lại dung lượng đúng lúc

![Đồng bộ dung lượng](hinh/dong_bo_dung_luong.png)

Code: [`ScanVolume`](../Core/Src/app.c#L150), [`App_DuringScan`](../Core/Src/app.c#L185), [`App_Loop`](../Core/Src/app.c#L259).

| Khi nào quét lại | Khi nào không |
|---|---|
| Vừa nhận thẻ | PC chỉ đọc |
| PC ngừng ghi 1,5 giây | Không ai làm gì |
| Vừa rút cáp | |
| Vừa ghi `LOG.TXT` | |

- `f_mount` lại từ đầu, vì PC có thể đã đổi mọi thứ.
- `free_clst = 0xFFFFFFFF` nghĩa là “không biết”, buộc `f_getfree` đếm lại từng ô.
- `v_wrSeq` tăng mỗi lần PC ghi. Số thay đổi giữa chừng thì bỏ kết quả.

**`volatile`:** các biến `v_…` được ngắt ghi và vòng lặp đọc. `volatile` bắt chương trình đọc lại từ RAM mỗi lần, không dùng bản sao cũ trong thanh ghi.

## 8. Tự thử trên kit

| # | Làm gì | Đoán trước rồi xem |
|---|---|---|
| 1 | Bấm nút xanh khi đang cắm CN6 | LCD báo gì? Log có dòng `[LOG]` không? |
| 2 | Chép 5 MB rồi nhìn `Con lai` | Bao lâu sau khi LED đỏ tắt thì số đổi? |
| 3 | Đổi `BTL-HN  ` trong `STORAGE_Inquirydata_HS` (giữ đủ 8 ký tự), nạp lại | `lsblk -o NAME,VENDOR,MODEL` hiện tên mới |
| 4 | Đổi nội dung `snprintf` trong `WriteLog` để ghi thêm dung lượng trống | Mở `LOG.TXT` xem |

**Đừng thử** bỏ kiểm tra `CablePlugged()` rồi ghi khi đang cắm cáp: hệ tệp trên thẻ có thể hỏng.

## 9. Câu thầy hay hỏi

<details><summary><b>1. PC chép file thì kit có dùng FatFs không?</b></summary>

Không. PC tự quản lý bảng FAT và chỉ gửi lệnh ghi sector. FatFs chỉ dùng khi kit tự tính dung lượng và ghi LOG.TXT.
</details>
<details><summary><b>2. Kit nhận hết file rồi mới ghi, hay vừa nhận vừa ghi?</b></summary>

Từng khối 8 KB: nhận xong một khối vào RAM, ghi xuống thẻ, rồi mới nhận khối sau. Chip không đủ RAM để chứa cả file. Muốn làm song song thì cần hai bộ đệm và DMA.
</details>
<details><summary><b>3. Xóa file sao vẫn thấy ghi?</b></summary>

Thẻ không tự xóa. PC phải ghi lại sector thư mục và sector FAT. Chỉ vài KB nên `Ghi` nhảy nhẹ hoặc vẫn hiện 0.
</details>
<details><summary><b>4. Tính dung lượng trống bằng cách nào?</b></summary>

Đếm số ô bằng 0 trong bảng FAT, nhân với cỡ cluster 16 KB.
</details>
<details><summary><b>5. Kit có đọc thẻ liên tục không?</b></summary>

Không. Cứ 0,5 giây kit chỉ hỏi “còn đó không” bằng CMD13. Quét bảng FAT chỉ làm khi nội dung thẻ có thể đã đổi.
</details>
<details><summary><b>6. Vì sao reset kit xong Doc lại nhảy số?</b></summary>

Reset làm USB ngắt rồi nối lại. PC coi như thiết bị mới cắm nên đọc lại bảng phân vùng, FAT và thư mục.
</details>
<details><summary><b>7. Vì sao xóa rồi mà cắm lại file vẫn còn?</b></summary>

PC giữ thay đổi trong RAM, ghi xuống sau. Ngắt kết nối khi chưa Eject thì phần đó mất. Phải Eject hoặc chạy `sync`.
</details>
<details><summary><b>8. Chép từ thẻ ra mà Doc không đổi?</b></summary>

PC vừa đọc file đó nên lấy luôn từ bộ nhớ đệm, không đọc thẻ nữa. Eject, cắm lại rồi chép thì `Doc` sẽ chạy.
</details>
<details><summary><b>9. CablePlugged có phân biệt được máy tính và cục sạc không?</b></summary>

Không, nó chỉ thấy có 5V. Cắm cục sạc thì kit cũng từ chối ghi. Nhóm chấp nhận vì từ chối nhầm vẫn an toàn.
</details>
<details><summary><b>10. Vì sao tốc độ chỉ khoảng 250–280 KB/s?</b></summary>

SPI 1 bit ở 10,5 MHz, CPU tự gửi từng byte, và USB với SPI làm lần lượt chứ không song song. Cải tiến: DMA với hai bộ đệm.
</details>

## 10. Lời nói mẫu khi demo

> “Em cắm cáp vào CN6. Máy tính hỏi kit là ai, kit trả lời là thiết bị Mass Storage nên hiện ra ổ đĩa ngay, không cần driver. Em chép một file 5 MB: LED đỏ sáng, máy tính gửi từng khối 8 KB và kit ghi xuống thẻ. Xong 1,5 giây, kit tự đếm lại bảng FAT và dung lượng trống giảm đúng 5 MB. Bây giờ em bấm nút xanh khi còn cắm cáp: kit từ chối, vì nếu cả hai cùng ghi thì bảng FAT sẽ hỏng.”

## 11. Slide nên đọc

| Slide | Trang | Nội dung |
|---|---|---|
| Chương 4 | 50–56 | Tín hiệu USB, host và device |
| Chương 4 | 57–65 | Enumeration, descriptor, class |
| Chương 4 | 69–77 | Bài USB HID trên kit này, chỉ khác class |
| Chương 3 | 57–63, 79 | Ngắt |
| Chương 5 | 21–26 | So sánh polling, ngắt, DMA |
| Chương 7 | 29, 40, 42 | `volatile` |

Mass Storage, FAT và FatFs không có trong slide. Hình NRZI ở chương 4, tr. 52 vẽ kiểu đảo mức khi gặp bit 1; USB thì ngược lại, đảo mức khi gặp bit 0.
