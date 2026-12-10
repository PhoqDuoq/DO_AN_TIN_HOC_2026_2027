// DynamicArray.h - Danh sach dac / mang dong (tu cai dat, khong dung std::vector)
// Dung cho: lich su giao dich.
#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <cstddef>
#include <stdexcept>

template <typename T>
class DynamicArray {
private:
    T* data;
    size_t count;
    size_t capacity;

    // Gap doi dung luong khi day -> chi phi trung binh (amortized) cua pushBack la O(1)
    void grow() {
        size_t newCap = capacity == 0 ? 8 : capacity * 2;
        T* newData = new T[newCap];
        for (size_t i = 0; i < count; ++i) newData[i] = data[i];
        delete[] data;
        data = newData;
        capacity = newCap;
    }

public:
    DynamicArray() : data(nullptr), count(0), capacity(0) {}
    ~DynamicArray() { delete[] data; }

    DynamicArray(const DynamicArray& other) : data(nullptr), count(0), capacity(0) {
        reserve(other.count);
        for (size_t i = 0; i < other.count; ++i) data[i] = other.data[i];
        count = other.count;
    }
    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            DynamicArray tmp(other);
            swap(tmp);
        }
        return *this;
    }
    void swap(DynamicArray& o) {
        T* d = data; data = o.data; o.data = d;
        size_t c = count; count = o.count; o.count = c;
        size_t k = capacity; capacity = o.capacity; o.capacity = k;
    }

    void reserve(size_t n) {
        if (n <= capacity) return;
        T* newData = new T[n];
        for (size_t i = 0; i < count; ++i) newData[i] = data[i];
        delete[] data;
        data = newData;
        capacity = n;
    }

    void pushBack(const T& value) {
        if (count == capacity) grow();
        data[count++] = value;
    }

    // Xoa phan tu tai vi tri i, doi cac phan tu sau len: O(n)
    void removeAt(size_t i) {
        if (i >= count) throw std::out_of_range("DynamicArray::removeAt");
        for (size_t j = i; j + 1 < count; ++j) data[j] = data[j + 1];
        --count;
    }

    // Truy cap ngau nhien O(1) - uu diem chinh so voi linked list
    T& operator[](size_t i) {
        if (i >= count) throw std::out_of_range("DynamicArray index");
        return data[i];
    }
    const T& operator[](size_t i) const {
        if (i >= count) throw std::out_of_range("DynamicArray index");
        return data[i];
    }

    size_t size() const { return count; }
    size_t getCapacity() const { return capacity; }
    bool empty() const { return count == 0; }
    void clear() { count = 0; }

    // Con tro toi vung nho lien tuc -> ghi file nhi phan 1 lan duy nhat
    T* raw() { return data; }
    const T* raw() const { return data; }
};

#endif
