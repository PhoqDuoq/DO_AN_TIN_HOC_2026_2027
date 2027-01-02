# Huong dan du lieu muon tra sach

Bo du lieu gom 11 sach va 11 doc gia (10 doc gia gia lap). Cac phieu mau da luu trong `borrows.dat`:

- **9001 - Da tra tre:** SACH-001 / DG-001, han 2026-12-07, tra 2026-12-10; tien phat 3.000 VND.
- **9002 - Dang qua han:** SACH-002 / DG-002, han 2026-12-08. Chon menu 13, nhap ma 9002 va ngay tra `2026-12-10` de minh hoa phat 2.000 VND.
- **9003 - Dang muon, con han:** SACH-003 / DG-003, han 2026-12-16.

## Tao them phieu khi trinh bay

1. Chon **12 - Lap phieu muon**.
2. Dung ISBN con sach `SACH-004` va CMND `DG-004`.
3. Nhap ma phieu moi (vi du `9010`), ngay muon va han tra theo `YYYY-MM-DD`.
4. Chon **11 - Xem danh sach phieu muon**; phieu duoc luu trong `borrows.dat`.
5. Chon **13 - Tra sach** de ghi nhan tra va xem tien phat. Muc phat la 1.000 VND/ngay qua han.

`book_data.txt` va `author_data.txt` la du lieu mau dang van ban; chuong trinh su dung cac ban nhi phan `books.dat` va `readers.dat`.

## Goi y sach va thong ke

- Chon **14** de goi y toi da 10 sach cung the loai bang BFS; nhap ISBN sach goc.
- Chon **15** de duyet va goi y bang DFS.
- Chon **16** de xem top 10 sach va doc gia theo so phieu muon da ghi nhan.
- Cac giao dich muon/tra va lich su nam trong `borrows.dat` va `transactions.dat`.

## Lich su giao dich

Chon menu **10 - Xem lich su giao dich**. Cac giao dich mau duoc luu trong `transactions.dat` va se duoc nap lai khi khoi dong chuong trinh. Giao dich phat sinh khi them/sua/xoa sach, doc gia, lap phieu hoac tra sach cung duoc luu vao file nay.
