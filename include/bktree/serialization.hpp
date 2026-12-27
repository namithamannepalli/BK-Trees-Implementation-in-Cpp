// Saving and loading a BKTree of strings. Replaces Boost.Serialization.
//
// Format: a header line "BKTREE 1 <metric> <count>", then per node
// "<parent> <distance> <length> <bytes>\n". Values are length-prefixed, so
// they may contain spaces and newlines.
#pragma once

#include <cstddef>
#include <istream>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>

#include "bktree/bk_tree.hpp"

namespace bktree {

template <typename Distance>
void save(std::ostream& out, const BKTree<std::string, Distance>& tree) {
    out << "BKTREE 1 " << Distance::name << ' ' << tree.size() << '\n';
    for (const auto& node : tree.nodes()) {
        out << node.parent << ' ' << node.parent_distance << ' ' << node.value.size() << ' ';
        out.write(node.value.data(), static_cast<std::streamsize>(node.value.size()));
        out << '\n';
    }
    if (!out) throw std::runtime_error("could not write the tree");
}

// Throws std::runtime_error if the data is damaged, is not a BK-tree, or was
// built with a different distance.
template <typename Distance = DamerauLevenshtein>
BKTree<std::string, Distance> load(std::istream& in) {
    std::string magic, metric;
    int version = 0;
    std::size_t count = 0;
    if (!(in >> magic >> version >> metric >> count) || magic != "BKTREE" || in.get() != '\n') {
        throw std::runtime_error("not a BK-tree file");
    }
    if (version != 1) throw std::runtime_error("unsupported BK-tree file version");
    if (metric != Distance::name) {
        throw std::runtime_error("the tree was built with the distance '" + metric + "'");
    }

    constexpr std::size_t max_length = std::size_t{1} << 24;
    BKTree<std::string, Distance> tree;
    for (std::size_t i = 0; i < count; ++i) {
        typename BKTree<std::string, Distance>::Index parent = 0;
        int distance = 0;
        std::size_t length = 0;
        if (!(in >> parent >> distance >> length) || in.get() != ' ' || length > max_length) {
            throw std::runtime_error("the BK-tree file is damaged");
        }
        std::string value(length, '\0');
        if (!in.read(value.data(), static_cast<std::streamsize>(length)) || in.get() != '\n') {
            throw std::runtime_error("the BK-tree file is damaged");
        }
        try {
            tree.append_node(std::move(value), parent, distance);
        } catch (const std::invalid_argument&) {
            throw std::runtime_error("the BK-tree file is damaged");
        }
    }
    return tree;
}

}  // namespace bktree
