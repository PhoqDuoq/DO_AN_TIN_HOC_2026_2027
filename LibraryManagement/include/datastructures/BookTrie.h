#ifndef BOOKTRIE_H
#define BOOKTRIE_H

#include <cstddef>
#include <ostream>
#include <string>
#include <vector>
using namespace std;

/**
 * @brief Cay Trie (cay tien to) chi muc TEN SACH -> ISBN (Tuan 8 - CTDL tu tim hieu).
 * Cai dat tu dau, khong dung thu vien co san cho cau truc cay.
 *
 * - Moi nut ung voi 1 ky tu; duong di tu goc xuong 1 nut = 1 tien to.
 * - Nut ket thuc mot ten sach giu danh sach ISBN co ten do (nhieu sach co the trung ten).
 * - passCount = so ten sach di qua nut -> dem so ket qua cua 1 tien to trong O(m).
 * - Bang ky tu 40 ky tu: a-z, 0-9, ' ', '-', '+', '.'; chu hoa duoc doi thanh chu thuong,
 *   ky tu khac bi bo qua (ca khi them lan khi tim) nen ket qua van nhat quan.
 *
 * Do phuc tap (m = do dai chuoi, k = so ket qua can lay):
 *   insert / remove / contains / countPrefix : O(m)
 *   searchPrefix                              : O(m + so nut duyet), dung som khi du k ket qua
 */
class BookTrie {
public:
    static const int ALPHABET = 40;

    BookTrie();
    ~BookTrie();

    BookTrie(const BookTrie&) = delete;
    BookTrie& operator=(const BookTrie&) = delete;

    // Them 1 sach (ten, ISBN). Cung ten co the them nhieu ISBN khac nhau.
    void insert(const string& title, const string& isbn);

    // Xoa dung cap (ten, ISBN); cat cac nut khong con ten nao di qua. false neu khong co.
    bool remove(const string& title, const string& isbn);

    // Co sach nao ten dung bang `title` khong (khong phan biet hoa thuong)
    bool contains(const string& title) const;

    // Cac ISBN co ten dung bang `title`
    vector<string> findExact(const string& title) const;

    // So sach co ten bat dau bang `prefix`
    size_t countPrefix(const string& prefix) const;

    // Toi da `limit` ISBN co ten bat dau bang `prefix`, theo thu tu bang chu cai cua ten.
    // limit = 0 -> lay het.
    vector<string> searchPrefix(const string& prefix, size_t limit = 0) const;

    // In cay con cua `prefix` (toi da maxNodes nut) de minh hoa cau truc
    void printTree(ostream& out, const string& prefix, size_t maxNodes) const;

    void clear();

    size_t size() const { return wordCount; }        // so ten sach (tinh ca ten trung)
    size_t nodeCount() const { return nodes; }        // so nut, ke ca goc
    size_t memoryBytes() const;                       // uoc luong bo nho cac nut

    // Doi chuoi ve dang Trie dung de so sanh: chu thuong, bo ky tu khong ho tro
    static string normalize(const string& text);
    static int indexOf(char c);                       // ky tu -> chi so con, -1 neu bo qua
    static char charOf(int index);

private:
    struct Node {
        Node* children[ALPHABET];
        int passCount;
        vector<string> isbns;
        Node();
    };

    Node* root;
    size_t wordCount;
    size_t nodes;

    const Node* walk(const string& key) const;
    static void collect(const Node* node, size_t limit, vector<string>& out);
    static void printFrom(ostream& out, const Node* node, int depth, size_t maxNodes, size_t& printed);
    static void destroy(Node* node);
};

#endif
