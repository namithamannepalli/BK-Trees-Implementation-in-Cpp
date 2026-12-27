// bkLoad: builds a BK-tree from a text file with one entry per line.
//
//     bkLoad <words.txt> <tree.dat>
//
// Based on BKTree by Stephen Holiday (2011), Apache License 2.0. See NOTICE.
#include <cstddef>
#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

#include "bktree/bk_tree.hpp"
#include "bktree/serialization.hpp"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: bkLoad <words.txt> <tree.dat>\n";
        return 2;
    }

    std::ifstream words(argv[1]);
    if (!words) {
        std::cerr << "bkLoad: cannot open " << argv[1] << '\n';
        return 1;
    }

    bktree::BKTree<> tree;
    std::size_t duplicates = 0;
    std::string line;
    while (std::getline(words, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (!tree.insert(std::move(line))) ++duplicates;
    }
    if (words.bad()) {
        std::cerr << "bkLoad: error while reading " << argv[1] << '\n';
        return 1;
    }

    try {
        std::ofstream out(argv[2], std::ios::binary);
        if (!out) {
            std::cerr << "bkLoad: cannot write " << argv[2] << '\n';
            return 1;
        }
        bktree::save(out, tree);
        out.close();
        if (!out) throw std::runtime_error("could not write the tree");
    } catch (const std::exception& error) {
        std::cerr << "bkLoad: " << error.what() << '\n';
        return 1;
    }

    std::cout << "Loaded " << tree.size() << " entries";
    if (duplicates > 0) std::cout << " (" << duplicates << " duplicates skipped)";
    std::cout << '\n';
}
