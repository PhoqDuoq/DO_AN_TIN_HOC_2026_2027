# Quan ly thu vien - Demo tuan 5

Noi dung tuan 5 (moc kiem tra #2):
- Danh sach lien ket don (`include/LinkedList.h`) - luu phieu muon
- Mang dong (`include/DynamicArray.h`) - luu lich su giao dich
- Doc/ghi file nhi phan (`include/FileIO.h`) - luu sach, doc gia, phieu muon, lich su

## Chay
- VS Code: Ctrl+Shift+P > Run Task > "Chay demo tuan 5" (hoac "Chay test tuan 5")
- Terminal: `make` roi `./library`; `make test` de chay kiem thu

## Cau truc
```
include/  Config.h        hang so cau hinh (thu muc data, so ngay muon...)
          Models.h        struct Book, Reader, LoanSlip, Transaction
          LinkedList.h    DSLK don (tu cai dat)
          DynamicArray.h  mang dong (tu cai dat)
          FileIO.h        doc/ghi file nhi phan, log, sao luu
          Date.h          xu ly ngay thang
          StringUtils.h   ham chuoi nho dung chung
          InputUtils.h    nhap lieu co kiem tra
          Library.h       tang du lieu (khong in ra man hinh)
          SampleData.h    du lieu mau
          Menu.h          tang giao dien
src/      cac file .cpp tuong ung + main.cpp
tests/    test_week5.cpp  kiem thu tu dong
data/     books.dat readers.dat loans.dat history.dat log.txt backup/
```

## Ghi chu
Sach va doc gia tam luu bang mang dong de demo chay doc lap.
Khi ghep voi tuan 3-4, thay bang cay AVL (sach) va bang bam (doc gia) trong `Library.cpp`;
`Menu.cpp` khong can sua vi chi goi qua cac ham cua `Library`.
