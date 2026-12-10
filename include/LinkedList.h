// LinkedList.h - Danh sach lien ket don (tu cai dat, khong dung std::list)
// Dung cho: danh sach phieu muon.
#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include <cstddef>

template <typename T>
class LinkedList {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };
    Node* head;
    Node* tail;      // giu tail de pushBack O(1)
    size_t count;

public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}
    ~LinkedList() { clear(); }

    // Khong cho copy de tranh 2 list cung tro 1 vung nho
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    size_t size() const { return count; }
    bool empty() const { return count == 0; }

    // Them vao dau: O(1)
    void pushFront(const T& value) {
        Node* n = new Node(value);
        n->next = head;
        head = n;
        if (!tail) tail = n;
        ++count;
    }

    // Them vao cuoi: O(1) nho con tro tail
    void pushBack(const T& value) {
        Node* n = new Node(value);
        if (!head) head = tail = n;
        else { tail->next = n; tail = n; }
        ++count;
    }

    // Tim phan tu dau tien thoa dieu kien: O(n)
    template <typename Pred>
    T* findIf(Pred pred) {
        for (Node* p = head; p; p = p->next)
            if (pred(p->data)) return &p->data;
        return nullptr;
    }

    // Xoa phan tu dau tien thoa dieu kien: O(n)
    template <typename Pred>
    bool removeIf(Pred pred) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur) {
            if (pred(cur->data)) {
                if (prev) prev->next = cur->next;
                else head = cur->next;
                if (cur == tail) tail = prev;
                delete cur;
                --count;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    // Duyet toan bo: O(n)
    template <typename Func>
    void forEach(Func f) {
        for (Node* p = head; p; p = p->next) f(p->data);
    }
    template <typename Func>
    void forEach(Func f) const {
        for (Node* p = head; p; p = p->next) f(p->data);
    }

    // Dem so phan tu thoa dieu kien: O(n)
    template <typename Pred>
    size_t countIf(Pred pred) const {
        size_t c = 0;
        for (Node* p = head; p; p = p->next) if (pred(p->data)) ++c;
        return c;
    }

    void clear() {
        while (head) {
            Node* t = head;
            head = head->next;
            delete t;
        }
        tail = nullptr;
        count = 0;
    }
};

#endif
