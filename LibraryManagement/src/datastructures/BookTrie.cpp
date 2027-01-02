#include "BookTrie.h"

using namespace std;

BookTrie::Node::Node() : passCount(0) {
    for (int i = 0; i < ALPHABET; ++i) children[i] = nullptr;
}

BookTrie::BookTrie() : root(new Node()), wordCount(0), nodes(1) {}

BookTrie::~BookTrie() {
    destroy(root);
}

void BookTrie::destroy(Node* node) {
    if (!node) return;
    for (int i = 0; i < ALPHABET; ++i) destroy(node->children[i]);
    delete node;
}

void BookTrie::clear() {
    destroy(root);
    root = new Node();
    wordCount = 0;
    nodes = 1;
}

// ---------------- Bang ky tu ----------------

int BookTrie::indexOf(char c) {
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

char BookTrie::charOf(int index) {
    static const char TABLE[] = "abcdefghijklmnopqrstuvwxyz0123456789 -+.";
    return TABLE[index];
}

string BookTrie::normalize(const string& text) {
    string result;
    result.reserve(text.size());
    for (char c : text) {
        int i = indexOf(c);
        if (i >= 0) result += charOf(i);
    }
    return result;
}

// ---------------- Them / xoa ----------------

void BookTrie::insert(const string& title, const string& isbn) {
    Node* node = root;
    node->passCount++;
    for (char c : title) {
        int i = indexOf(c);
        if (i < 0) continue;
        if (!node->children[i]) {
            node->children[i] = new Node();
            ++nodes;
        }
        node = node->children[i];
        node->passCount++;
    }
    node->isbns.push_back(isbn);
    ++wordCount;
}

bool BookTrie::remove(const string& title, const string& isbn) {
    // Ghi lai duong di de giam passCount va cat nut tu duoi len
    vector<Node*> path;
    vector<int> branch;
    Node* node = root;
    path.push_back(node);
    for (char c : title) {
        int i = indexOf(c);
        if (i < 0) continue;
        node = node->children[i];
        if (!node) return false;
        path.push_back(node);
        branch.push_back(i);
    }

    // Xoa ISBN khoi nut ket thuc (dung ten nhung sai ISBN -> khong xoa gi)
    bool found = false;
    for (size_t k = 0; k < node->isbns.size(); ++k) {
        if (node->isbns[k] == isbn) {
            node->isbns.erase(node->isbns.begin() + k);
            found = true;
            break;
        }
    }
    if (!found) return false;

    for (size_t d = 0; d < path.size(); ++d) path[d]->passCount--;
    for (size_t d = path.size() - 1; d > 0; --d) {     // khong bao gio xoa goc
        if (path[d]->passCount > 0) break;             // con ten khac di qua nut nay
        path[d - 1]->children[branch[d - 1]] = nullptr;
        delete path[d];
        --nodes;
    }
    --wordCount;
    return true;
}

// ---------------- Tim kiem ----------------

const BookTrie::Node* BookTrie::walk(const string& key) const {
    const Node* node = root;
    for (char c : key) {
        int i = indexOf(c);
        if (i < 0) continue;
        node = node->children[i];
        if (!node) return nullptr;
    }
    return node;
}

bool BookTrie::contains(const string& title) const {
    const Node* node = walk(title);
    return node && !node->isbns.empty();
}

vector<string> BookTrie::findExact(const string& title) const {
    const Node* node = walk(title);
    return node ? node->isbns : vector<string>();
}

size_t BookTrie::countPrefix(const string& prefix) const {
    const Node* node = walk(prefix);
    return node ? static_cast<size_t>(node->passCount) : 0;
}

// Duyet tien thu tu: nut hien tai truoc, roi cac con theo bang chu cai
void BookTrie::collect(const Node* node, size_t limit, vector<string>& out) {
    for (size_t k = 0; k < node->isbns.size(); ++k) {
        if (limit && out.size() >= limit) return;
        out.push_back(node->isbns[k]);
    }
    for (int i = 0; i < ALPHABET; ++i) {
        if (limit && out.size() >= limit) return;
        if (node->children[i]) collect(node->children[i], limit, out);
    }
}

vector<string> BookTrie::searchPrefix(const string& prefix, size_t limit) const {
    vector<string> result;
    const Node* node = walk(prefix);
    if (node) collect(node, limit, result);
    return result;
}

// ---------------- Minh hoa / thong ke ----------------

void BookTrie::printFrom(ostream& out, const Node* node, int depth, size_t maxNodes, size_t& printed) {
    for (int i = 0; i < ALPHABET; ++i) {
        const Node* child = node->children[i];
        if (!child) continue;
        if (printed >= maxNodes) return;
        ++printed;
        char c = charOf(i);
        out << string(2 * depth, ' ') << "+-" << (c == ' ' ? '_' : c) << " (" << child->passCount << ")"
            << (child->isbns.empty() ? "" : "  * het ten sach") << "\n";
        printFrom(out, child, depth + 1, maxNodes, printed);
    }
}

void BookTrie::printTree(ostream& out, const string& prefix, size_t maxNodes) const {
    const Node* node = walk(prefix);
    out << "(goc" << (prefix.empty() ? "" : ": \"" + prefix + "\"") << ")\n";
    if (!node) {
        out << "  (khong co ten sach nao bat dau bang tien to nay)\n";
        return;
    }
    size_t printed = 0;
    printFrom(out, node, 0, maxNodes, printed);
    if (printed >= maxNodes) out << "... (chi in " << maxNodes << " nut dau)\n";
    out << "Ghi chu: (n) = so ten sach di qua nut, '_' = dau cach\n";
}

size_t BookTrie::memoryBytes() const {
    return nodes * sizeof(Node);
}
