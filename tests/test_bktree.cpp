// Self-contained tests: exits non-zero if any check fails.
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "bktree/bk_tree.hpp"
#include "bktree/distance.hpp"
#include "bktree/serialization.hpp"

namespace {

int failures = 0;

#define CHECK(condition)                                                          \
    do {                                                                          \
        if (!(condition)) {                                                       \
            std::cerr << __FILE__ << ':' << __LINE__ << ": " << #condition << '\n'; \
            ++failures;                                                           \
        }                                                                         \
    } while (false)

using bktree::BKTree;
using bktree::DamerauLevenshtein;
using bktree::Levenshtein;

std::string random_word(std::mt19937& random, int max_length) {
    std::string word(std::uniform_int_distribution<int>(0, max_length)(random), ' ');
    for (char& c : word) c = static_cast<char>('a' + random() % 3);
    return word;
}

void test_distances() {
    const Levenshtein lev;
    CHECK(lev("", "") == 0);
    CHECK(lev("", "abc") == 3);
    CHECK(lev("kitten", "sitting") == 3);
    CHECK(lev("ab", "ba") == 2);

    const DamerauLevenshtein dam;
    CHECK(dam("", "") == 0);
    CHECK(dam("abc", "") == 3);
    CHECK(dam("kitten", "sitting") == 3);
    CHECK(dam("ab", "ba") == 1);      // a swap in the first two letters
    CHECK(dam("teh", "the") == 1);
    CHECK(dam("ca", "abc") == 2);     // the optimal-string-alignment shortcut gives 3
}

// A BK-tree is only correct if its distance is a metric.
template <typename Distance>
void test_is_metric() {
    std::mt19937 random(1);
    const Distance distance;
    for (int i = 0; i < 20000; ++i) {
        const auto a = random_word(random, 6);
        const auto b = random_word(random, 6);
        const auto c = random_word(random, 6);
        CHECK((distance(a, b) == 0) == (a == b));
        CHECK(distance(a, b) == distance(b, a));
        CHECK(distance(a, c) <= distance(a, b) + distance(b, c));
    }
}

void test_basics() {
    BKTree<> tree;
    CHECK(tree.empty());
    CHECK(tree.find("word", 3).empty());
    CHECK(!tree.contains("word"));

    CHECK(tree.insert("book"));
    CHECK(tree.insert("books"));
    CHECK(tree.insert("cake"));
    CHECK(!tree.insert("book"));
    CHECK(tree.size() == 3);
    CHECK(tree.contains("cake"));
    CHECK(!tree.contains("cakes"));
    CHECK(tree.find("book", -1).empty());

    const auto matches = tree.find("book", 1);
    CHECK(matches.size() == 2);
    CHECK(matches[0].value == "book" && matches[0].distance == 0);
    CHECK(matches[1].value == "books" && matches[1].distance == 1);

    // Copies are independent.
    BKTree<> copy = tree;
    copy.insert("boo");
    CHECK(copy.size() == 4 && tree.size() == 3);
}

// The tree must return exactly what checking every word returns.
template <typename Distance>
void test_matches_brute_force() {
    std::mt19937 random(2);
    const Distance distance;
    BKTree<std::string, Distance> tree;
    std::set<std::string> words;
    for (int i = 0; i < 1500; ++i) {
        const auto word = random_word(random, 9);
        CHECK(tree.insert(word) == words.insert(word).second);
    }
    CHECK(tree.size() == words.size());

    for (int i = 0; i < 300; ++i) {
        const auto query = random_word(random, 9);
        const int radius = i % 5;
        std::set<std::string> expected, actual;
        for (const auto& word : words) {
            if (distance(word, query) <= radius) expected.insert(word);
        }
        int previous = 0;
        for (const auto& match : tree.find(query, radius)) {
            CHECK(match.distance == distance(match.value, query));
            CHECK(match.distance >= previous);
            previous = match.distance;
            CHECK(actual.insert(match.value).second);
        }
        CHECK(actual == expected);
    }
}

// Any metric works, and a chain-shaped tree must not overflow the stack.
void test_custom_type_and_deep_tree() {
    struct Discrete {
        int operator()(int a, int b) const { return a == b ? 0 : 1; }
    };
    BKTree<int, Discrete> tree;
    constexpr int count = 3000;
    for (int i = 0; i < count; ++i) tree.insert(i);
    CHECK(tree.find(5, 0).size() == 1);
    CHECK(tree.find(5, 1).size() == count);
}

bool load_fails(const std::string& text) {
    std::istringstream in(text);
    try {
        bktree::load(in);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

void test_serialization() {
    BKTree<> tree;
    for (const char* word : {"book", "books", "two words", "line\nbreak", "", "cake"}) {
        tree.insert(word);
    }
    std::stringstream file;
    bktree::save(file, tree);
    const std::string text = file.str();

    auto loaded = bktree::load(file);
    CHECK(loaded.size() == tree.size());
    for (const auto& node : tree.nodes()) CHECK(loaded.contains(node.value));
    CHECK(loaded.insert("boo"));  // still usable after loading
    std::stringstream again;
    bktree::save(again, tree);
    CHECK(again.str() == text);

    std::stringstream empty;
    bktree::save(empty, BKTree<>{});
    CHECK(bktree::load(empty).empty());

    CHECK(load_fails(""));
    CHECK(load_fails("hello"));
    CHECK(load_fails("BKTREE 2 damerau-levenshtein 0\n"));
    CHECK(load_fails("BKTREE 1 levenshtein 0\n"));
    CHECK(load_fails(text.substr(0, text.size() - 3)));
    CHECK(load_fails("BKTREE 1 damerau-levenshtein 2\n0 0 1 a\n7 1 1 b\n"));
    CHECK(load_fails("BKTREE 1 damerau-levenshtein 2\n0 0 1 a\n0 0 1 b\n"));
    CHECK(load_fails("BKTREE 1 damerau-levenshtein 1\n0 0 99999999999 a\n"));
}

}  // namespace

int main() {
    test_distances();
    test_is_metric<Levenshtein>();
    test_is_metric<DamerauLevenshtein>();
    test_basics();
    test_matches_brute_force<Levenshtein>();
    test_matches_brute_force<DamerauLevenshtein>();
    test_custom_type_and_deep_tree();
    test_serialization();

    if (failures > 0) {
        std::cerr << failures << " checks failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All tests passed\n";
}
