# Tám luồng hoạt động của thiết bị

Mỗi luồng bắt đầu bằng **một thao tác khi demo**. Hình cho thấy thao tác đó lần lượt đi qua phần của ai. Đứng trước kit, vừa làm vừa chỉ vào hình.

| Luồng | Thao tác | Người giải thích chính |
|---|---|---|
| [1](#luồng-1-bật-nguồn) | Bật nguồn | Phần 1 |
| [2](#luồng-2-nhận-thẻ-và-hiện-dung-lượng) | Nhận thẻ, hiện dung lượng | Phần 2 |
| [3](#luồng-3-rút-thẻ-rồi-cắm-lại) | Rút thẻ, cắm lại | Phần 2 |
| [4](#luồng-4-bấm-nút-xanh) | Bấm nút xanh | Phần 4, rồi phần 3 |
| [5](#luồng-5-cắm-micro-usb) | Cắm micro-USB | Phần 3 |
| [6](#luồng-6-máy-tính-chép-file) | Máy tính chép file | Phần 3 |
| [7](#luồng-7-máy-tính-xóa-file) | Máy tính xóa file | Phần 3 |
| [8](#luồng-8-eject-và-rút-cáp) | Eject, rút cáp | Phần 3 |

---

## Luồng 1. Bật nguồn

![Luồng 1](hinh/luong_1_bat_nguon.png)

**Code:** [`main`](../Core/Src/main.c#L78) → [`SystemClock_Config`](../Core/Src/main.c#L128) → các hàm `MX_…_Init` → [`App_Init`](../Core/Src/app.c#L220) → [`App_Loop`](../Core/Src/app.c#L259).

**Hay bị hỏi:** USB được bật trước khi thẻ sẵn sàng thì sao? Máy tính hỏi, kit trả lời “chưa có đĩa” cho tới khi thẻ khởi tạo xong ([`App_MediaAvailable`](../Core/Src/app.c#L27) trả về 0).

---

## Luồng 2. Nhận thẻ và hiện dung lượng

![Luồng 2](hinh/luong_2_nhan_the.png)

**Code:** [`PollCard`](../Core/Src/app.c#L227) → [`SD_Init`](../Core/Src/sd_spi.c#L153) → [`ScanVolume`](../Core/Src/app.c#L150) → [`DrawUI`](../Core/Src/app.c#L98).

**Log thấy được:**

```text
[SD] SDSC, 1984000 sector
[FS] fr=0, FAT16, tong 967 MB, trong 962 MB
```

---

## Luồng 3. Rút thẻ rồi cắm lại

![Luồng 3](hinh/luong_3_rut_cam_the.png)

**Code:** [`SD_CheckAlive`](../Core/Src/sd_spi.c#L210) gửi CMD13. Không trả lời thì `s_ready = 0`.

**Điều đáng nói:** module không có chân báo “có thẻ”, nên kit phải tự hỏi thẻ mỗi 0,5 giây. Khi vừa cắm lại, log có thể hiện một dòng `LOI DOC` rồi mới tới `fr=0`. Nhóm đã gặp đúng như vậy: lần đầu đọc lỗi, khoảng 1 giây sau kit tự khởi tạo lại và đọc được.

---

## Luồng 4. Bấm nút xanh

![Luồng 4](hinh/luong_4_ghi_log.png)

**Code:** [`PollButton`](../Core/Src/app.c#L243) → [`WriteLog`](../Core/Src/app.c#L193).

**Nếu cáp micro-USB đang cắm:** dừng ở bước 4, màn hình hiện `RUT CAP USB TRUOC`, không ghi gì. Lý do nằm ở [phần 3](04_PHAN_3_USB_FATFS.md#đồng-bộ-1-không-để-hai-bên-cùng-ghi).

---

## Luồng 5. Cắm micro-USB

![Luồng 5](hinh/luong_5_cam_usb.png)

**Code:** thư viện USB của ST xử lý bước 4, 5. Nhóm viết [`STORAGE_GetCapacity_HS`](../USB_DEVICE/App/usbd_storage_if.c#L194) và [`STORAGE_Read_HS`](../USB_DEVICE/App/usbd_storage_if.c#L239).

**Vì sao vừa cắm mà `Doc` đã nhảy số?** Máy tính phải đọc bảng phân vùng, bảng FAT và thư mục để biết trên thẻ có gì.

---

## Luồng 6. Máy tính chép file

![Luồng 6](hinh/luong_6_pc_chep_file.png)

**Code:** [`STORAGE_Write_HS`](../USB_DEVICE/App/usbd_storage_if.c#L257) → [`SD_WriteBlocks`](../Core/Src/sd_spi.c#L279) → [`App_UsbWrite`](../Core/Src/app.c#L35).

![Kit nhận 8 KB rồi ghi xuống thẻ](hinh/ghi_tung_khoi.png)

---

## Luồng 7. Máy tính xóa file

![Luồng 7](hinh/luong_7_pc_xoa_file.png)

**Vì sao xóa mà vẫn ghi?** Thẻ không biết “xóa” là gì. Máy tính phải ghi lại sector thư mục và sector FAT để đánh dấu file đã xóa. Nội dung cũ vẫn nằm đó tới khi bị ghi đè.

**Bấm phím Delete mà dung lượng không tăng?** Trên Linux, file chỉ chuyển vào thùng rác nằm ngay trên thẻ. Khi demo hãy dùng lệnh `rm`, hoặc Shift+Delete.

---

## Luồng 8. Eject và rút cáp

![Luồng 8](hinh/luong_8_eject_rut_cap.png)

**Vì sao phải Eject?** Máy tính sửa trong RAM của nó trước, ghi xuống thẻ sau. Rút cáp hoặc bấm RESET khi chưa Eject thì phần chưa ghi bị mất. Nhóm đã gặp: xóa file xong, mất kết nối khi chưa Eject, cắm lại thì file vẫn còn.

---

Tiếp theo: mở file của phần mình trong [mục lục](README.md#phần-của-ai).
