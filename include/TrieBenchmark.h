// TrieBenchmark.h - Do hieu nang: tim theo tien to bang Trie so voi tim tuan tu.
// Du lieu sinh ngau nhien co dinh (cung seed -> cung ket qua) de do lai duoc.
#ifndef TRIE_BENCHMARK_H
#define TRIE_BENCHMARK_H

#include <chrono>
#include <string>

#include "DynamicArray.h"
#include "Trie.h"

// Thoi gian tinh bang micro giay (us) trung binh cho 1 lan tim.
struct BenchmarkResult {
    size_t titleCount;      // so ten sach
    size_t queryCount;      // so lan tim
    double buildMs;         // thoi gian dung Trie (ms)
    double trieSuggestUs;   // autocomplete: dem so ket qua + lay 10 goi y dau, Trie
    double scanSuggestUs;   //   ... tuan tu
    double trieAllUs;       // lay HET ket qua khop, Trie
    double scanAllUs;       //   ... tuan tu
    double avgMatches;      // so ket qua khop trung binh / lan tim
    size_t nodeCount;
    size_t memoryKB;
    bool   sameResults;     // 2 cach tra ve cung so ket qua
};

const size_t BENCHMARK_SUGGESTIONS = 10;

namespace benchmark_detail {

// Bo sinh so gia ngau nhien don gian (LCG) - khong phu thuoc thu vien
struct Lcg {
    unsigned long long state;
    explicit Lcg(unsigned long long seed) : state(seed) {}
    unsigned next(unsigned bound) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<unsigned>((state >> 33) % bound);
    }
};

inline std::string randomTitle(Lcg& rng) {
    static const char* const SYLLABLES[] = {"lap", "trinh", "cau", "truc", "du", "lieu", "giai", "thuat",
                                            "mang", "may", "tinh", "kinh", "te", "van", "hoc", "khoa",
                                            "ly", "hoa", "sinh", "toan", "anh", "nhat", "han", "co",
                                            "ban", "nang", "cao", "quan", "tri", "he", "thong", "so"};
    const unsigned syllableCount = sizeof(SYLLABLES) / sizeof(SYLLABLES[0]);
    std::string title;
    unsigned words = 2 + rng.next(3);
    for (unsigned w = 0; w < words; ++w) {
        if (w) title += ' ';
        title += SYLLABLES[rng.next(syllableCount)];
    }
    title += ' ';
    title += std::to_string(rng.next(1000));   // tap 1, tap 2... de ten da dang hon
    return title;
}

inline bool startsWith(const std::string& s, const std::string& prefix) {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

template <typename Func>
double elapsedMs(Func work) {
    auto start = std::chrono::steady_clock::now();
    work();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

}  // namespace benchmark_detail

// Sinh n ten sach, tim `queries` tien to (dai 2-6 ky tu, lay tu chinh cac ten) bang 2 cach,
// trong 2 kich ban:
//   1. Autocomplete (dung nhu chuong trinh): tong so sach khop + 10 goi y dau.
//      Tuan tu phai duyet het n ten moi dem duoc tong.
//   2. Lay het moi ket qua khop.
inline BenchmarkResult runTrieBenchmark(size_t n, size_t queries) {
    using namespace benchmark_detail;
    Lcg rng(20261209ULL);

    DynamicArray<std::string> titles;   // ten da chuan hoa (chu thuong)
    titles.reserve(n);
    for (size_t i = 0; i < n; ++i) titles.pushBack(Trie::normalize(randomTitle(rng)));

    DynamicArray<std::string> prefixes;
    for (size_t q = 0; q < queries; ++q) {
        const std::string& t = titles[rng.next(static_cast<unsigned>(n))];
        prefixes.pushBack(t.substr(0, 2 + rng.next(5)));
    }

    BenchmarkResult r = BenchmarkResult();
    r.titleCount = n;
    r.queryCount = queries;

    Trie trie;
    r.buildMs = elapsedMs([&] {
        for (size_t i = 0; i < n; ++i) trie.insert(titles[i], std::to_string(i));
    });

    DynamicArray<std::string> found;
    size_t trieCount = 0, scanCount = 0;   // tong so ket qua, de kiem tra 2 cach khop nhau

    // --- Kich ban 1: autocomplete ---
    double trieSuggestMs = elapsedMs([&] {
        for (size_t q = 0; q < queries; ++q) {
            trieCount += trie.countPrefix(prefixes[q]);
            trie.collectByPrefix(prefixes[q], BENCHMARK_SUGGESTIONS, found);
        }
    });
    double scanSuggestMs = elapsedMs([&] {
        for (size_t q = 0; q < queries; ++q) {
            found.clear();
            for (size_t i = 0; i < n; ++i) {
                if (!startsWith(titles[i], prefixes[q])) continue;
                ++scanCount;
                if (found.size() < BENCHMARK_SUGGESTIONS) found.pushBack(std::to_string(i));
            }
        }
    });

    // --- Kich ban 2: lay het ket qua ---
    size_t trieAll = 0, scanAll = 0;
    double trieAllMs = elapsedMs([&] {
        for (size_t q = 0; q < queries; ++q) {
            trie.collectByPrefix(prefixes[q], 0, found);
            trieAll += found.size();
        }
    });
    double scanAllMs = elapsedMs([&] {
        for (size_t q = 0; q < queries; ++q) {
            found.clear();
            for (size_t i = 0; i < n; ++i)
                if (startsWith(titles[i], prefixes[q])) found.pushBack(std::to_string(i));
            scanAll += found.size();
        }
    });

    r.trieSuggestUs = trieSuggestMs * 1000.0 / queries;
    r.scanSuggestUs = scanSuggestMs * 1000.0 / queries;
    r.trieAllUs     = trieAllMs * 1000.0 / queries;
    r.scanAllUs     = scanAllMs * 1000.0 / queries;
    r.avgMatches    = static_cast<double>(trieCount) / queries;
    r.nodeCount     = trie.nodeCount();
    r.memoryKB      = trie.memoryBytes() / 1024;
    r.sameResults   = trieCount == scanCount && trieAll == scanAll && trieAll == trieCount;
    return r;
}

#endif
