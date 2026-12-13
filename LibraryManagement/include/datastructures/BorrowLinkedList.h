#ifndef BORROWLINKEDLIST_H
#define BORROWLINKEDLIST_H

#include <string>
#include <cstddef>
#include <vector>

class BorrowRecord;

class BorrowLinkedList {
public:
    BorrowLinkedList();
    ~BorrowLinkedList();

    // Takes ownership of record; remove() and clear() release it.
    void pushBack(BorrowRecord* record);
    void remove(int borrowId);
    BorrowRecord* find(int borrowId) const;
    std::vector<BorrowRecord> toVector() const;
    std::size_t size() const;
    bool isEmpty() const;
    void clear();

private:
    struct Node {
        BorrowRecord* data;
        Node* next;
    };

    Node* head;
    Node* tail;
};

#endif
