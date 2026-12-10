// Trie.h - CTDL TU TIM HIEU: Cay Trie (cay tien to), cai dat tu dau.
// Dung cho: tim sach theo tien to ten (autocomplete).
//
// Moi nut ung voi 1 ky tu; duong di tu goc xuong 1 nut = 1 tien to.
// Nut ket thuc mot ten sach giu danh sach ISBN co ten do (nhieu sach co the trung ten).
//
// Bang ky tu (ALPHABET = 40): a-z, 0-9, ' ', '-', '+', '.'.
// Chu hoa doi thanh chu thuong; ky tu khac bi bo qua (ca khi them lan khi tim) nen van nhat quan.
//
// Do phuc tap (m = do dai chuoi, k = so ket qua can lay):
//   insert / remove / findExact / countPrefix : O(m)
//   collectByPrefix                            : O(m + so nut duyet), dung som khi du k ket qua
#ifndef TRIE_H
#define TRIE_H

#include <cstddef>
#include <string>

#include "DynamicArray.h"

class Trie {
public:
    static const int ALPHABET = 40;

    Trie() : root_(new Node()), wordCount_(0), nodeCount_(1) {}
    ~Trie() { destroy(root_); }

    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    // Doi 1 ky tu sang chi so con (0..39), -1 neu ky tu khong ho tro.
    static int indexOf(char c) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        if (c >= 'a' && c <= 'z') return c - 'a';          // 0..25
        if (c >= '0' && c <= '9') return 26 + (c - '0');   // 26..35
        switch (c) {
            case ' ': return 36;
            case '-': return 37;
            case '+': return 38;
            case '.': return 39;
            default:  return -1;
        }
    }

    // Chuoi chi gom ky tu Trie ho tro, da doi chu thuong (dung de so sanh cong bang).
    static std::string normalize(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (char c : s) {
            int i = indexOf(c);
            if (i >= 0) out += charOf(i);
        }
        return out;
    }

    static char charOf(int index) {
        static const char TABLE[] = "abcdefghijklmnopqrstuvwxyz0123456789 -+.";
        return TABLE[index];
    }

    // Them (key, value). Cung key co the them nhieu value khac nhau.  O(m)
    void insert(const std::string& key, const std::string& value) {
        Node* node = root_;
        node->passCount++;
        for (char c : key) {
            int i = indexOf(c);
            if (i < 0) continue;
            if (!node->child[i]) {
                node->child[i] = new Node();
                ++nodeCount_;
            }
            node = node->child[i];
            node->passCount++;
        }
        node->values.pushBack(value);
        ++wordCount_;
    }

    // Xoa dung cap (key, value); cat bo cac nut khong con tu nao di qua.  O(m)
    bool remove(const std::string& key, const std::string& value) {
        // Ghi lai duong di de giam passCount va cat nut tu duoi len
        DynamicArray<Node*> path;
        DynamicArray<int> branch;
        Node* node = root_;
        path.pushBack(node);
        for (char c : key) {
            int i = indexOf(c);
            if (i < 0) continue;
            node = node->child[i];
            if (!node) return false;
            path.pushBack(node);
            branch.pushBack(i);
        }
        if (!eraseValue(node->values, value)) return false;

        for (size_t d = 0; d < path.size(); ++d) path[d]->passCount--;
        // Cat cac nut rong, tu duoi len (khong bao gio xoa goc)
        for (size_t d = path.size() - 1; d > 0; --d) {
            if (path[d]->passCount > 0) break;
            path[d - 1]->child[branch[d - 1]] = nullptr;
            delete path[d];
            --nodeCount_;
        }
        --wordCount_;
        return true;
    }

    // Cac value cua dung key (nullptr neu khong co).  O(m)
    const DynamicArray<std::string>* findExact(const std::string& key) const {
        const Node* node = walk(key);
        return (node && !node->values.empty()) ? &node->values : nullptr;
    }

    // So tu bat dau bang prefix.  O(m) nho passCount, khong can duyet cay con
    size_t countPrefix(const std::string& prefix) const {
        const Node* node = walk(prefix);
        return node ? static_cast<size_t>(node->passCount) : 0;
    }

    // Lay toi da `limit` value co key bat dau bang prefix, theo thu tu bang chu cai.
    // limit = 0 -> lay het.
    void collectByPrefix(const std::string& prefix, size_t limit, DynamicArray<std::string>& out) const {
        out.clear();
        const Node* node = walk(prefix);
        if (node) collect(node, limit, out);
    }

    // Duyet cay con cua prefix theo chieu sau, goi visit(depth, kyTu, soTu, laCuoiTu).
    // Dung de in cau truc cay trong demo. maxNodes gioi han so nut in ra.
    template <typename Visit>
    void traverse(const std::string& prefix, size_t maxNodes, Visit visit) const {
        const Node* node = walk(prefix);
        size_t visited = 0;
        if (node) traverseFrom(node, 0, maxNodes, visited, visit);
    }

    void clear() {
        destroy(root_);
        root_ = new Node();
        wordCount_ = 0;
        nodeCount_ = 1;
    }

    size_t wordCount() const { return wordCount_; }
    size_t nodeCount() const { return nodeCount_; }
    // Uoc luong bo nho cac nut (chua tinh chuoi ISBN)
    size_t memoryBytes() const { return nodeCount_ * sizeof(Node); }

private:
    struct Node {
        Node* child[ALPHABET];
        int passCount;                       // so tu di qua nut nay (ke ca tu ket thuc tai day)
        DynamicArray<std::string> values;    // ISBN cua cac sach ket thuc tai nut nay

        Node() : passCount(0) {
            for (int i = 0; i < ALPHABET; ++i) child[i] = nullptr;
        }
    };

    Node*  root_;
    size_t wordCount_;
    size_t nodeCount_;

    const Node* walk(const std::string& key) const {
        const Node* node = root_;
        for (char c : key) {
            int i = indexOf(c);
            if (i < 0) continue;
            node = node->child[i];
            if (!node) return nullptr;
        }
        return node;
    }

    // Duyet tien thu tu: nut hien tai truoc, roi cac con theo bang chu cai
    static void collect(const Node* node, size_t limit, DynamicArray<std::string>& out) {
        for (size_t v = 0; v < node->values.size(); ++v) {
            if (limit && out.size() >= limit) return;
            out.pushBack(node->values[v]);
        }
        for (int i = 0; i < ALPHABET; ++i) {
            if (limit && out.size() >= limit) return;
            if (node->child[i]) collect(node->child[i], limit, out);
        }
    }

    template <typename Visit>
    static void traverseFrom(const Node* node, int depth, size_t maxNodes, size_t& visited, Visit& visit) {
        for (int i = 0; i < ALPHABET; ++i) {
            const Node* c = node->child[i];
            if (!c) continue;
            if (visited >= maxNodes) return;
            ++visited;
            visit(depth, charOf(i), c->passCount, !c->values.empty());
            traverseFrom(c, depth + 1, maxNodes, visited, visit);
        }
    }

    static bool eraseValue(DynamicArray<std::string>& values, const std::string& value) {
        for (size_t i = 0; i < values.size(); ++i) {
            if (values[i] == value) {
                values.removeAt(i);
                return true;
            }
        }
        return false;
    }

    static void destroy(Node* node) {
        if (!node) return;
        for (int i = 0; i < ALPHABET; ++i) destroy(node->child[i]);
        delete node;
    }
};

#endif
