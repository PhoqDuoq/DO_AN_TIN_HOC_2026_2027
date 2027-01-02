# Hướng dẫn sử dụng chương trình Quản lý thư viện

01/01/2027 · Trương Phúc Lộc

## 1. Giới thiệu

Chương trình quản lý sách, độc giả và phiếu mượn của một thư viện qua menu dòng lệnh. Mọi thay đổi được lưu ngay vào file nhị phân và đọc lại ở lần chạy sau.

Mỗi chức năng dùng một cấu trúc dữ liệu riêng:

| Dữ liệu | Cấu trúc dữ liệu | Dùng cho |
| --- | --- | --- |
| Sách theo ISBN | Cây AVL | Thêm, sửa, xóa, tìm theo ISBN trong O(log n) |
| Sách theo tên | Cây BST | Hiển thị sách theo thứ tự tên |
| Tên sách | Cây Trie | Gợi ý sách khi gõ vài chữ đầu của tên |
| Độc giả theo CMND | Bảng băm (nối chuỗi) | Thêm, tìm, xóa độc giả trung bình O(1) |
| Phiếu mượn | Danh sách liên kết đơn | Lập phiếu, trả sách, xem phiếu |
| Lịch sử giao dịch | Mảng động | Ghi lại mọi thao tác theo thời gian |
| Sách cùng thể loại | Đồ thị (BFS, DFS) | Gợi ý sách liên quan |

## 2. Cài đặt, biên dịch và chạy

Cần trình biên dịch g++ hỗ trợ C++11. Nhóm dùng MSYS2 UCRT64 trên Windows, g++ nằm ở `C:\msys64\ucrt64\bin` (thư mục này phải có trong PATH).

**Bước 1.** Tải mã nguồn: `git clone https://github.com/PhoqDuoq/DO_AN_TIN_HOC_2026_2027.git`, rồi mở thư mục đó trong Git Bash hoặc terminal của VS Code.

**Bước 2.** Biên dịch, đứng ở thư mục gốc repo (máy có `make` thì chạy `make` trong thư mục `LibraryManagement` cũng được):

```bash
cd LibraryManagement
g++ -std=c++11 -Iinclude -Iinclude/models -Iinclude/datastructures -Iinclude/managers -Iinclude/ui src/main.cpp src/models/*.cpp src/datastructures/*.cpp src/managers/*.cpp -o library_management
cd ..
```

**Bước 3.** Chạy **từ thư mục gốc repo**: `./LibraryManagement/library_management`. Chương trình đọc dữ liệu ở `LibraryManagement/data/`; chạy ở thư mục khác sẽ thấy thư viện rỗng.

> ⚠️ Tên sách, tác giả, họ tên nhập **không dấu** (ví dụ `Lap trinh C++`). Terminal Windows có thể hiển thị sai chữ có dấu.

## 3. Menu chính

Gõ số của chức năng rồi nhấn Enter. Sau mỗi chức năng, chương trình quay lại menu này.

| Số | Chức năng | Nhóm |
| --- | --- | --- |
| 1 | Thêm sách | Sách |
| 2 | Cập nhật thông tin sách | Sách |
| 3 | Xóa sách theo ISBN | Sách |
| 4 | Tìm sách theo ISBN | Sách |
| 5 | Hiển thị sách theo ISBN (cây AVL) | Sách |
| 6 | Hiển thị sách theo tên (cây BST) | Sách |
| 7 | Kiểm tra cây AVL có cân bằng | Sách |
| 8 | Khôi phục dữ liệu từ bản sao .bak | Dữ liệu |
| 9 | Quản lý độc giả (menu con) | Độc giả |
| 10 | Xem lịch sử giao dịch | Dữ liệu |
| 11 | Xem danh sách phiếu mượn | Mượn/trả |
| 12 | Lập phiếu mượn | Mượn/trả |
| 13 | Trả sách | Mượn/trả |
| 14 | Gợi ý sách cùng thể loại (BFS) | Gợi ý |
| 15 | Gợi ý sách cùng thể loại (DFS) | Gợi ý |
| 16 | Thống kê top 10 sách và độc giả mượn nhiều | Thống kê |
| 17 | Tìm sách theo tiền tố tên (Trie) | Tìm kiếm |
| 18 | So sánh Trie với tìm tuần tự | Hiệu năng |
| 19 | Bảng so sánh hiệu năng AVL/BST, bảng băm, Trie | Hiệu năng |
| 0 | Thoát chương trình |  |

## 4. Quản lý sách (chức năng 1–7)

ISBN là mã định danh duy nhất của sách: không thêm được hai sách cùng ISBN và không đổi được ISBN sau khi thêm.

**Thêm sách (1).** Nhập lần lượt ISBN, tên sách, tác giả, thể loại, năm xuất bản (1000–2027) và số lượng (từ 0). ISBN, tên và tác giả không được để trống. Sách được thêm cùng lúc vào cây AVL, cây BST và cây Trie.

Ví dụ một lần thêm sách:

```text
Nhap ISBN: 978-604-1
Nhap ten sach: Lap trinh C++
Nhap tac gia: Nguyen Van A
Nhap the loai: IT
Nhap nam xuat ban (1000 - 2027): 2024
Nhap so luong (>= 0): 5
```

**Cập nhật (2).** Nhập ISBN cần sửa, rồi nhập giá trị mới cho từng trường. Nhấn Enter để giữ nguyên trường đó. Đổi tên sách thì cả cây BST và cây Trie tự cập nhật theo.

**Xóa (3).** Nhập ISBN rồi gõ `y` để xác nhận. Không xóa được sách đang có phiếu mượn chưa trả.

**Tìm và hiển thị (4–7).** Chức năng 4 tìm đúng một sách theo ISBN. Chức năng 5 liệt kê sách theo ISBN tăng dần, chức năng 6 theo tên A–Z. Chức năng 7 in chiều cao cây AVL và cho biết cây có cân bằng hay không (mọi nút có |hệ số cân bằng| ≤ 1).

## 5. Quản lý độc giả (chức năng 9)

Chọn 9 để vào menu con quản lý độc giả; chọn 0 để quay lại menu chính. Mỗi độc giả được nhận diện bằng CMND, không trùng nhau.

| Số | Chức năng | Cần nhập |
| --- | --- | --- |
| 1 | Thêm độc giả | CMND, họ tên (bắt buộc); email, điện thoại, loại thẻ (có thể để trống) |
| 2 | Tìm độc giả theo CMND | CMND |
| 3 | Hiển thị danh sách độc giả | — |
| 4 | Cập nhật độc giả | CMND, rồi giá trị mới (Enter để giữ nguyên) |
| 5 | Xóa độc giả | CMND; không xóa được nếu độc giả đang mượn sách |
| 6 | Tìm kiếm và so sánh | CMND; in thời gian tìm bằng bảng băm và tìm tuần tự, số bucket và số bước |

## 6. Mượn, trả sách và tiền phạt (chức năng 11–13)

Trả trễ bị phạt **1.000 VND cho mỗi ngày** quá hạn; trả đúng hoặc trước hạn không bị phạt. Ngày luôn nhập theo dạng `YYYY-MM-DD`, ví dụ `2027-01-15`.

**Lập phiếu mượn (12).** Nhập mã phiếu (số dương, chưa dùng), ISBN sách, CMND độc giả, ngày mượn và hạn trả. Mượn thành công thì số lượng sách giảm 1. Phiếu bị từ chối khi:

- sách đã hết (số lượng bằng 0), hoặc không có ISBN hay CMND đó;
- độc giả đang mượn chính cuốn sách này mà chưa trả;
- ngày sai dạng, ngày không có thật (ví dụ `2027-02-30`), hoặc hạn trả trước ngày mượn.

**Trả sách (13).** Chương trình in các phiếu chưa trả. Nhập mã phiếu (0 để hủy) và ngày trả; nhấn Enter để lấy ngày hôm nay. Số lượng sách tăng lại 1 và tiền phạt (nếu có) được in ra. Ví dụ: hạn trả `2027-01-30`, trả ngày `2027-02-02` thì trễ 3 ngày, phạt 3.000 VND.

**Xem phiếu (11).** Liệt kê mọi phiếu mượn kèm trạng thái đã trả hay chưa, ngày trả và tiền phạt.

## 7. Gợi ý, tìm theo tiền tố, thống kê và hiệu năng (chức năng 14–19)

**Gợi ý sách (14, 15).** Nhập ISBN một cuốn bạn quan tâm; chương trình gợi ý tối đa 10 cuốn khác cùng thể loại. Sách được nối với nhau thành đồ thị theo thể loại; 14 duyệt theo chiều rộng (BFS), 15 theo chiều sâu (DFS), nên thứ tự gợi ý có thể khác nhau.

**Thống kê (16).** In 10 cuốn sách được mượn nhiều nhất và 10 độc giả mượn nhiều nhất, tính từ các phiếu mượn.

**Tìm theo tiền tố tên (17).** Gõ vài chữ đầu của tên sách, không phân biệt hoa thường (ví dụ `lap`). Chương trình cho biết có bao nhiêu sách khớp, in 10 gợi ý đầu theo thứ tự A–Z và thời gian tìm (µs). Gõ `y` nếu muốn in cấu trúc cây Trie của tiền tố đó.

**So sánh hiệu năng (18, 19).** Chức năng 18 đo Trie so với tìm tuần tự trên dữ liệu thật và trên 1.000 – 100.000 tên sách tự sinh. Chức năng 19 in bảng so sánh ba cặp: AVL với BST, bảng băm với tìm tuần tự, Trie với tìm tuần tự, chạy khoảng 10 giây. Cả hai chỉ dùng dữ liệu tự sinh trong bộ nhớ, không đổi dữ liệu thư viện. Kết quả đo và giải thích nằm trong tài liệu [Bảng so sánh hiệu năng các CTDL – Tuần 9](https://claude.ai/artifact/KK1SNkJx29JbQ57qV9MFRU).

## 8. Dữ liệu, sao lưu và kiểm thử

Dữ liệu nằm trong `LibraryManagement/data/`, được ghi lại sau mỗi thao tác thêm, sửa, xóa, mượn, trả:

| File | Nội dung |
| --- | --- |
| `books.dat` | Danh sách sách |
| `readers.dat` | Danh sách độc giả |
| `borrows.dat` | Phiếu mượn |
| `transactions.dat` | Lịch sử giao dịch |
| `*.dat.bak` | Bản sao của lần ghi trước |

Trước khi ghi, chương trình chép file cũ thành `.bak`. Chức năng 8 đưa sách và độc giả về bản trước đó, hữu ích khi lỡ sửa hoặc xóa nhầm. Chỉ lùi được một lần ghi.

**Chạy kiểm thử.** Bộ kiểm thử tuần 9 gồm 31 ca (bảng băm, danh sách liên kết, mảng, đồ thị và 10 ca tích hợp mượn – trả – lưu file). Nó chạy trong thư mục tạm `test_sandbox` nên không động vào dữ liệu thật:

```bash
cd LibraryManagement
g++ -std=c++11 -Iinclude -Iinclude/models -Iinclude/datastructures -Iinclude/managers -Iinclude/ui tests/test_tuan9.cpp src/models/*.cpp src/datastructures/*.cpp src/managers/FileManager.cpp src/managers/LibraryManager.cpp -o test_tuan9
./test_tuan9
```

Các bộ khác trong `tests/`: `test_avl` (cây AVL), `test_bst` (cây BST), `test_all` (18 ca bắt buộc) và `test_trie` (18 ca cây Trie). Biên dịch giống lệnh trên, thay tên file test. Hai bộ `test_all` và `test_trie` có thể ghi vào `data/`; chạy xong thì gõ `git restore LibraryManagement/data` để lấy lại dữ liệu gốc.

## 9. Lỗi thường gặp và cách xử lý

| Lỗi / hiện tượng | Nguyên nhân | Cách xử lý |
| --- | --- | --- |
| `g++: command not found` | Thư mục của g++ chưa có trong PATH | Thêm `C:\msys64\ucrt64\bin` vào PATH, mở lại terminal |
| `make: command not found` | Máy chưa cài make | Dùng lệnh g++ ở mục 2, hoặc cài bằng `pacman -S --needed make` trong MSYS2 |
| Gõ `.\library_management` trong Git Bash báo lỗi | Git Bash dùng dấu `/` | Gõ `./LibraryManagement/library_management` |
| Mở chương trình thấy thư viện rỗng | Chạy sai thư mục nên không thấy `LibraryManagement/data/` | `cd` về thư mục gốc repo rồi chạy lại |
| `Ngay phai dung dinh dang YYYY-MM-DD` | Nhập ngày sai dạng hoặc ngày không có thật | Nhập đủ 4-2-2 chữ số, ví dụ `2027-01-05` |
| `Sach da het trong kho` | Số lượng sách bằng 0 | Chờ độc giả khác trả, hoặc tăng số lượng bằng chức năng 2 |
| Không xóa được sách hoặc độc giả | Còn phiếu mượn chưa trả | Trả sách (chức năng 13) trước rồi xóa |
| Lỡ sửa / xóa nhầm | — | Chức năng 8 khôi phục bản trước, hoặc `git restore LibraryManagement/data` |
| Chữ có dấu hiển thị lỗi | Terminal Windows không dùng UTF-8 | Nhập không dấu |
