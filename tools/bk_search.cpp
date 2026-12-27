// bkSearch: finds entries of a saved BK-tree that are close to a word.
//
//     bkSearch <tree.dat> <word> <max distance>
//
// Prints one match per line, closest first.
//
// Based on BKTree by Stephen Holiday (2011), Apache License 2.0. See NOTICE.
#include <charconv>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>

#include "bktree/bk_tree.hpp"
#include "bktree/serialization.hpp"

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: bkSearch <tree.dat> <word> <max distance>\n";
        return 2;
    }

    const std::string_view text = argv[3];
    int radius = 0;
    const auto [end, error_code] = std::from_chars(text.data(), text.data() + text.size(), radius);
    if (error_code != std::errc{} || end != text.data() + text.size() || radius < 0) {
        std::cerr << "bkSearch: the max distance must be a whole number, 0 or more\n";
        return 2;
    }

    std::ifstream in(argv[1], std::ios::binary);
    if (!in) {
        std::cerr << "bkSearch: cannot open " << argv[1] << '\n';
        return 1;
    }

    try {
        const auto tree = bktree::load(in);
        for (const auto& match : tree.find(argv[2], radius)) std::cout << match.value << '\n';
    } catch (const std::exception& error) {
        std::cerr << "bkSearch: " << error.what() << '\n';
        return 1;
    }
}
