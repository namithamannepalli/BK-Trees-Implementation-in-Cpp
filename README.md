# BK-Trees-Implementation-in-Cpp

A BK-tree (Burkhard-Keller tree) in modern C++. It finds every stored word within a given number of typos of a query, without comparing the query against the whole list. The usual use is a spell checker or fuzzy search.

It is a header-only C++17 library with two command-line tools and no dependencies.

## Workflow

| Step | Where | What happens |
| --- | --- | --- |
| 1. Data | `data/sample_words.txt` | A text file with one entry per line. |
| 2. Build the tree | `tools/bk_load.cpp` → `bkLoad` | Reads the text file and saves a tree. |
| 3. Search | `tools/bk_search.cpp` → `bkSearch` | Loads a saved tree and prints the matches, closest first. |
| 4. Test | `tests/test_bktree.cpp` | Checks the results against a brute-force search. |

The library itself is in `include/bktree/`:

- `bk_tree.hpp`: the tree.
- `distance.hpp`: the edit distances.
- `serialization.hpp`: saving and loading.

## Build and test

You need CMake 3.14 or newer and a C++17 compiler.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Use the tools

```sh
./build/bkLoad data/sample_words.txt words.dat
./build/bkSearch words.dat speling 2
```

The second command prints `spelling`. The last argument is the largest distance to accept.

## Use the library

```cpp
#include <iostream>
#include "bktree/bk_tree.hpp"

int main() {
    bktree::BKTree<> tree;
    tree.insert("book");
    tree.insert("books");
    tree.insert("cake");

    for (const auto& match : tree.find("boko", 2)) {
        std::cout << match.value << ' ' << match.distance << '\n';
    }
}
```

This prints `book 1` and `books 2`.

`BKTree<T, Distance>` works with any type, as long as the distance is a true metric: zero only for equal values, the same in both directions, and obeying the triangle inequality. Two string distances are included:

- `DamerauLevenshtein` (default): inserting, deleting, replacing a letter, or swapping two neighbours costs 1.
- `Levenshtein`: the same without swaps.

Text is compared byte by byte, so an accented or non-Latin letter counts as more than one edit.

## What changed from the original

This is a rewrite of the Boost-based code in [BK-Trees-Implementation-in-C-](https://github.com/namithamannepalli/BK-Trees-Implementation-in-C-).

- No Boost, and CMake instead of a makefile with fixed library paths.
- Swapped letters are always found. The original missed a swap in the first two letters, so `ba` did not find `ab` at distance 1.
- `size()` no longer counts duplicates.
- Matches come back closest first, with their distances.
- The tools report missing files, damaged files and wrong arguments.
- The saved file format is new. Rebuild old `.dat` files with `bkLoad`.

## Credits and license

Based on BKTree by Stephen Holiday (2011), with a string distance by Anders Sewerin Johansen. Licensed under the Apache License 2.0; see `LICENSE` and `NOTICE`.
