#include "BorrowLinkedList.h"

#include "BorrowRecord.h"
#include <vector>

BorrowLinkedList::BorrowLinkedList() : head(nullptr), tail(nullptr) {}

BorrowLinkedList::~BorrowLinkedList() {
    clear();
}

void BorrowLinkedList::pushBack(BorrowRecord* record) {
    if (!record) return;

    Node* newNode = new Node{record, nullptr};
    if (!head) {
        head = tail = newNode;
        return;
    }

    tail->next = newNode;
    tail = newNode;
}

bool BorrowLinkedList::isEmpty() const {
    return head == nullptr;
}

BorrowRecord* BorrowLinkedList::find(int borrowId) const {
    Node* current = head;
    while (current) {
        if (current->data && current->data->getBorrowId() == borrowId) {
            return current->data;
        }
        current = current->next;
    }
    return nullptr;
}

std::vector<BorrowRecord> BorrowLinkedList::toVector() const {
    std::vector<BorrowRecord> result;
    for (Node* current = head; current; current = current->next)
        if (current->data) result.push_back(*current->data);
    return result;
}

std::size_t BorrowLinkedList::size() const {
    std::size_t count = 0;
    for (Node* current = head; current; current = current->next) ++count;
    return count;
}

void BorrowLinkedList::remove(int borrowId) {
    Node* current = head;
    Node* previous = nullptr;

    while (current) {
        if (current->data && current->data->getBorrowId() == borrowId) {
            if (previous) {
                previous->next = current->next;
            } else {
                head = current->next;
            }

            if (current == tail) {
                tail = previous;
            }

            delete current->data;
            delete current;
            return;
        }
        previous = current;
        current = current->next;
    }
}

void BorrowLinkedList::clear() {
    Node* current = head;
    while (current) {
        Node* next = current->next;
        delete current->data;
        delete current;
        current = next;
    }
    head = tail = nullptr;
}
