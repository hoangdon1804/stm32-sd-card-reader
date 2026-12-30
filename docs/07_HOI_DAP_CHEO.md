# Hỏi đáp chéo

Thầy có thể chỉ một người và hỏi về phần của người khác. Mỗi người nên trả lời được **tất cả** câu ở đây bằng một hai câu. Bấm vào câu hỏi để xem câu trả lời.

## Cách luyện

Một người mở file này và hỏi ngẫu nhiên. Người trả lời không nhìn màn hình, nói trong 20 giây, sau đó **chỉ vào kit hoặc vào code** để chứng minh.

## Về toàn hệ thống

<details><summary><b>1. Chép một file từ máy tính vào thẻ thì dữ liệu đi qua những đâu?</b></summary>

Máy tính → cáp CN6 → khối USB của chip → thư viện USB → `STORAGE_Write_HS` → `SD_WriteBlocks` → SPI4 → thẻ. Không đi qua FatFs. Hình: [luồng 6](hinh/luong_6_pc_chep_file.png).
</details>
<details><summary><b>2. Bỏ FatFs đi thì còn dùng làm ổ USB được không?</b></summary>

Được. Mất hai thứ: dung lượng trên LCD và chức năng ghi LOG.TXT.
</details>
<details><summary><b>3. Bỏ cáp CN6 đi thì kit còn làm được gì?</b></summary>

Vẫn đọc dung lượng, hiện LCD, ghi LOG.TXT. Chỉ mất chức năng ổ USB.
</details>
<details><summary><b>4. Phần nào do CubeMX sinh, phần nào nhóm viết?</b></summary>

CubeMX sinh cấu hình ngoại vi, thư viện HAL, USB, FatFs và khung hàm. Nhóm có `app.c`, `sd_spi.c`, `lcd.c` và phần thân trong vùng USER CODE của `usbd_storage_if.c`, `user_diskio.c`, `fatfs.c`, `main.c`. Nếu thầy hỏi có dùng công cụ AI không, hãy nói thật, rồi chứng minh mình hiểu bằng cách giải thích hoặc sửa code tại chỗ.
</details>
<details><summary><b>5. Điểm yếu của hệ thống là gì, cải tiến thế nào?</b></summary>

Tốc độ chỉ khoảng 250–280 KB/s vì CPU tự truyền từng byte và USB, SPI làm lần lượt. Có thể dùng DMA với hai bộ đệm. Chưa kiểm tra CRC khi đọc thẻ. Không có đồng hồ thật nên LOG.TXT không có ngày giờ.
</details>

## Hỏi phần 1 (phần cứng, clock)

<details><summary><b>6. Sao CPU chạy 168 mà không phải 180 MHz?</b></summary>

Để tách ra được đúng 48 MHz cho USB: 336 ÷ 7 = 48. Với 180 MHz thì không chia ra được. Hình: [cây clock](hinh/cay_clock.png).
</details>
<details><summary><b>7. CN1 và CN6 khác nhau thế nào?</b></summary>

CN1 cấp nguồn, nạp code, xem log. CN6 là cổng dữ liệu USB và không cấp điện cho kit. Hình: [đường nguồn](hinh/nguon_dien.png).
</details>
<details><summary><b>8. Vì sao thẻ dùng SPI4 mà LCD dùng SPI5?</b></summary>

LCD đã được hàn vào SPI5. SPI4 có bộ chân trống trên kit. Tách riêng thì hai bên không phải chờ nhau. Hình: [sơ đồ chân](hinh/so_do_chan.png).
</details>
<details><summary><b>9. Số ưu tiên ngắt nhỏ nghĩa là gì?</b></summary>

Càng nhỏ càng được ưu tiên. SysTick 0 chen được vào ngắt USB 5, nhờ đó đồng hồ vẫn chạy khi đang đọc thẻ trong ngắt.
</details>

## Hỏi phần 2 (driver thẻ)

<details><summary><b>10. Sector là gì?</b></summary>

Ô 512 byte, đơn vị nhỏ nhất thẻ cho đọc và ghi. Muốn sửa 1 byte cũng phải ghi lại cả sector.
</details>
<details><summary><b>11. Vì sao khởi tạo thẻ phải chạy chậm?</b></summary>

Chuẩn SD yêu cầu không quá 400 kHz lúc khởi tạo. Nhóm dùng 328 kHz, xong mới lên 10,5 MHz.
</details>
<details><summary><b>12. Kit biết đã rút thẻ bằng cách nào?</b></summary>

Mỗi 0,5 giây gửi CMD13. MISO được kéo lên nên không có thẻ thì đọc ra 0xFF.
</details>
<details><summary><b>13. Đang đọc thẻ mà PC gửi lệnh tới thì sao?</b></summary>

`Lock()` đang tắt ngắt USB nên lệnh phải đợi. PC nhận NAK rồi hỏi lại. Hình: [khóa bus](hinh/khoa_bus_spi.png).
</details>

## Hỏi phần 3 (USB, FatFs)

<details><summary><b>14. Vì sao không cần cài driver trên máy tính?</b></summary>

Kit khai báo class 0x08 (Mass Storage), hệ điều hành đã có sẵn driver cho lớp này.
</details>
<details><summary><b>15. Bảng FAT là gì?</b></summary>

Mỗi cluster có một ô. Ô bằng 0 là trống, ô khác cho biết cluster kế tiếp của file hoặc dấu hết file. Hình: [bản đồ thẻ](hinh/ban_do_the.png).
</details>
<details><summary><b>16. Xóa file mà không đụng tới nội dung, sao dung lượng trống vẫn tăng?</b></summary>

Dung lượng trống được đếm từ bảng FAT. Xóa file làm các ô của nó về 0, nên đếm ra nhiều hơn.
</details>
<details><summary><b>17. Vì sao kit không được ghi khi cắm USB?</b></summary>

PC giữ bản sao bảng FAT trong RAM và không biết kit vừa sửa. Hai bên có thể cấp cùng một cluster cho hai file.
</details>
<details><summary><b>18. Vì sao phải Eject?</b></summary>

PC ghi vào RAM trước, xuống thẻ sau. Eject buộc nó ghi hết. Rút ngang thì phần chưa ghi bị mất.
</details>

## Hỏi phần 4 (giao diện)

<details><summary><b>19. Vì sao màn hình không nhấp nháy?</b></summary>

Code nhớ nội dung cũ của từng dòng, chỉ vẽ lại dòng thay đổi. Hình: [vẽ lại dòng](hinh/chi_ve_dong_thay_doi.png).
</details>
<details><summary><b>20. Dội phím là gì, xử lý ra sao?</b></summary>

Tiếp điểm rung vài lần khi bấm. Sau mỗi lần đổi trạng thái, code bỏ qua thay đổi trong 50 ms. Hình: [chống dội](hinh/chong_doi_phim.png).
</details>
<details><summary><b>21. Tốc độ KB/s tính thế nào?</b></summary>

Ngắt USB cộng dồn số byte. Mỗi giây vòng lặp chính lấy hiệu so với giây trước rồi chia cho thời gian.
</details>
<details><summary><b>22. LCD biết đâu là lệnh, đâu là dữ liệu?</b></summary>

Nhờ chân DC (PD13): mức 0 là lệnh, mức 1 là dữ liệu.
</details>

## Bốn câu dễ nói sai

| Dễ nói sai | Nói đúng |
|---|---|
| “CN6 cấp nguồn cho kit” | CN6 chỉ truyền dữ liệu, nguồn lấy từ CN1 |
| “PC chép file qua FatFs” | PC tự quản lý FAT, FatFs chỉ phục vụ kit |
| “Cờ `v_fwWriting` ngăn hai bên cùng ghi” | Lớp chính là kiểm tra cáp ở PB13, cờ chỉ là lớp phụ |
| “USB High Speed 480 Mbit/s” | Dùng khối OTG_HS nhưng chạy Full Speed 12 Mbit/s |
