#include "word_counter.h"
#include <sha256.h>
#include <cstdio>
#include <iostream>
#include <string>

#define EXPECT(cond) do { \
    if (!(cond)) { \
        std::cerr << "FAIL: " #cond " @ " << __FILE__ << ":" << __LINE__ << "\n"; \
        return 1; \
    } \
} while(0)

#define EXPECT_EQ(a, b) do { \
    auto _va = (a); auto _vb = (b); \
    if (!(_va == _vb)) { \
        std::cerr << "FAIL: " #a " == " #b " (" << _va << " vs " << _vb \
                  << ") @ " << __FILE__ << ":" << __LINE__ << "\n"; \
        return 1; \
    } \
} while(0)

static std::string sha256_hex(const std::string& s) {
    unsigned char digest[SHA256::DIGEST_SIZE];
    SHA256 ctx;
    ctx.init();
    ctx.update(reinterpret_cast<const unsigned char*>(s.data()),
               static_cast<unsigned int>(s.size()));
    ctx.final(digest);
    char buf[2 * SHA256::DIGEST_SIZE + 1];
    buf[2 * SHA256::DIGEST_SIZE] = '\0';
    for (unsigned i = 0; i < SHA256::DIGEST_SIZE; ++i)
        std::snprintf(buf + i * 2, 3, "%02x", digest[i]);
    return std::string(buf);
}

static int test_sha256_known_vectors() {
    // Sanity-check реализации SHA-256 на стандартных тестовых векторах NIST:
    // если хеш считается неправильно, всё условие фильтра становится
    // бессмысленным.
    EXPECT_EQ(sha256_hex(""),
        std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));

    EXPECT_EQ(sha256_hex("abc"),
        std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));

    EXPECT_EQ(sha256_hex(
        "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"),
        std::string("248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));

    std::cout << "[ok] sha256 known vectors\n";
    return 0;
}


static int test_basic_skip_first() {
    // Первое слово всегда пропускается, второе может быть учтено или нет в зависимости от хеша.
    auto m = wf::count_words("alpha beta");
    EXPECT(m.count("alpha") == 0); // первое слово не должно быть в результатах
    EXPECT(m.size() <= 1); // максимум второе слово
    std::cout << "[ok] basic skip first\n";
    return 0;
}

static int test_empty_and_whitespace() {
    EXPECT(wf::count_words("").empty());
    EXPECT(wf::count_words("   \t\n  ").empty());
    EXPECT(wf::count_words("only_one_word").empty()); // первое слово пропускается
    std::cout << "[ok] empty/whitespace\n";
    return 0;
}

static int test_sort_order() {
    wf::WordFreq m;
    m["a"] = 1; m["b"] = 3; m["c"] = 2; m["d"] = 3;
    auto v = wf::sort_by_freq_desc(m);
    EXPECT_EQ(v[0].first, std::string("b")); // 3, "b" < "d"
    EXPECT_EQ(v[1].first, std::string("d"));
    EXPECT_EQ(v[2].first, std::string("c"));
    EXPECT_EQ(v[3].first, std::string("a"));
    std::cout << "[ok] sort order\n";
    return 0;
}

int main() {
    int rc = 0;
    rc |= test_sha256_known_vectors();
    rc |= test_basic_skip_first();
    rc |= test_empty_and_whitespace();
    rc |= test_sort_order();
    if (rc == 0) std::cout << "ALL TESTS PASSED\n";
    return rc;
}
