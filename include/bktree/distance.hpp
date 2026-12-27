// Edit distances for use with bktree::BKTree.
//
// A BK-tree prunes its search with the triangle inequality, so the distance
// must be a true metric. Both functors here are. The popular "optimal string
// alignment" shortcut for transpositions is NOT, and makes a BK-tree silently
// miss results; DamerauLevenshtein below is the unrestricted version.
//
// Strings are compared byte by byte, so a non-ASCII UTF-8 character counts as
// more than one edit.
//
// Based on BKTree by Stephen Holiday (2011), Apache License 2.0. See NOTICE.
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>
#include <utility>
#include <vector>

namespace bktree {

// Insertions, deletions and substitutions, each costing 1.
struct Levenshtein {
    static constexpr std::string_view name = "levenshtein";

    int operator()(std::string_view a, std::string_view b) const {
        if (a.size() < b.size()) std::swap(a, b);
        std::vector<int> row(b.size() + 1);
        for (std::size_t j = 0; j <= b.size(); ++j) row[j] = static_cast<int>(j);

        for (std::size_t i = 1; i <= a.size(); ++i) {
            int diagonal = row[0];
            row[0] = static_cast<int>(i);
            for (std::size_t j = 1; j <= b.size(); ++j) {
                const int above = row[j];
                const int cost = a[i - 1] == b[j - 1] ? 0 : 1;
                row[j] = std::min({above + 1, row[j - 1] + 1, diagonal + cost});
                diagonal = above;
            }
        }
        return row[b.size()];
    }
};

// Levenshtein plus swapping two adjacent characters, also costing 1.
struct DamerauLevenshtein {
    static constexpr std::string_view name = "damerau-levenshtein";

    int operator()(std::string_view a, std::string_view b) const {
        const std::size_t n = a.size();
        const std::size_t m = b.size();
        const int infinity = static_cast<int>(n + m);

        // The table has one extra leading row and column holding "infinity".
        const std::size_t width = m + 2;
        std::vector<int> table((n + 2) * width);
        const auto at = [&](std::size_t i, std::size_t j) -> int& {
            return table[i * width + j];
        };
        at(0, 0) = infinity;
        for (std::size_t i = 0; i <= n; ++i) {
            at(i + 1, 0) = infinity;
            at(i + 1, 1) = static_cast<int>(i);
        }
        for (std::size_t j = 0; j <= m; ++j) {
            at(0, j + 1) = infinity;
            at(1, j + 1) = static_cast<int>(j);
        }

        // Last row in which each byte value was seen in `a`.
        std::array<std::size_t, 256> last_row{};

        for (std::size_t i = 1; i <= n; ++i) {
            std::size_t last_column = 0;  // last match of a[i-1] in `b`
            for (std::size_t j = 1; j <= m; ++j) {
                const std::size_t row = last_row[static_cast<unsigned char>(b[j - 1])];
                const std::size_t column = last_column;
                int cost = 1;
                if (a[i - 1] == b[j - 1]) {
                    cost = 0;
                    last_column = j;
                }
                const int transposed =
                    at(row, column) + static_cast<int>((i - row - 1) + 1 + (j - column - 1));
                at(i + 1, j + 1) = std::min({at(i, j) + cost,       // substitute or keep
                                             at(i + 1, j) + 1,      // insert
                                             at(i, j + 1) + 1,      // delete
                                             transposed});
            }
            last_row[static_cast<unsigned char>(a[i - 1])] = i;
        }
        return at(n + 1, m + 1);
    }
};

}  // namespace bktree
