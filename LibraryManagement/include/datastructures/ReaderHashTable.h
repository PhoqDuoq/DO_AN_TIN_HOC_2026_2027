#ifndef READERHASHTABLE_H
#define READERHASHTABLE_H

#include <cstddef>
#include <list>
#include <string>
#include <vector>
#include "Reader.h"
using namespace std;

// Hash table quan ly doc gia theo CMND, giai quyet va cham bang separate chaining.
class ReaderHashTable {
public:
    explicit ReaderHashTable(std::size_t bucketCount = 101);

    bool insert(const Reader& reader);
    const Reader* find(const std::string& cmnd) const;
    Reader* find(const std::string& cmnd);
    bool update(const Reader& reader);
    bool remove(const std::string& cmnd);
    void displayAll() const;
    vector<Reader> toVector() const;
    void clear();

    size_t size() const { return numElements; }
    size_t bucketCount() const { return table.size(); }
    size_t bucketIndex(const std::string& key) const;

private:
    vector<std::list<Reader> > table;
    size_t numElements;
};

#endif
