// A Burkhard-Keller tree: finds every stored value within a given distance of
// a query without comparing the query against everything.
//
// Based on BKTree by Stephen Holiday (2011), Apache License 2.0. See NOTICE.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "bktree/distance.hpp"

namespace bktree {

template <typename T>
struct Match {
    T value;
    int distance;
};

// Distance is a callable `int(const T&, const T&)` and must be a metric:
// zero only for equal values, symmetric, and obeying the triangle inequality.
template <typename T = std::string, typename Distance = DamerauLevenshtein>
class BKTree {
public:
    using Index = std::uint32_t;

    // Nodes live in one vector and refer to each other by index, so copying,
    // moving and destroying a tree need no custom code and never recurse.
    struct Node {
        T value;
        Index parent;         // meaningless for the root, which is node 0
        int parent_distance;  // distance to the parent's value; 0 for the root
        std::vector<std::pair<int, Index>> children;  // (distance, node)
    };

    explicit BKTree(Distance distance = {}) : distance_(std::move(distance)) {}

    // Adds a value. Returns false, changing nothing, if it is already present.
    bool insert(T value) {
        if (nodes_.empty()) {
            nodes_.push_back({std::move(value), 0, 0, {}});
            return true;
        }
        Index current = 0;
        while (true) {
            const int d = distance_(nodes_[current].value, value);
            if (d == 0) return false;
            const Index* child = child_at(nodes_[current], d);
            if (child == nullptr) {
                attach(std::move(value), current, d);
                return true;
            }
            current = *child;
        }
    }

    bool contains(const T& value) const { return !find(value, 0).empty(); }

    // Every value within `radius` of `query`, closest first. Ties keep the
    // order in which the values were inserted.
    std::vector<Match<T>> find(const T& query, int radius) const {
        std::vector<Match<T>> matches;
        if (nodes_.empty() || radius < 0) return matches;

        std::vector<std::pair<int, Index>> hits;
        std::vector<Index> pending{0};
        while (!pending.empty()) {
            const Index index = pending.back();
            pending.pop_back();
            const Node& node = nodes_[index];
            const int d = distance_(node.value, query);
            if (d <= radius) hits.emplace_back(d, index);

            // Triangle inequality: anything within `radius` of the query sits
            // under a child whose edge is between d - radius and d + radius.
            for (const auto& [edge, child] : node.children) {
                if (edge >= d - radius && edge - d <= radius) pending.push_back(child);
            }
        }

        std::sort(hits.begin(), hits.end());
        matches.reserve(hits.size());
        for (const auto& [d, index] : hits) matches.push_back({nodes_[index].value, d});
        return matches;
    }

    std::size_t size() const { return nodes_.size(); }
    bool empty() const { return nodes_.empty(); }

    // Read access for saving a tree. A parent always comes before its children.
    const std::vector<Node>& nodes() const { return nodes_; }

    // Rebuilds a saved tree one node at a time, without computing distances.
    // Throws std::invalid_argument if the link could not belong to a real tree.
    void append_node(T value, Index parent, int parent_distance) {
        if (nodes_.empty()) {
            nodes_.push_back({std::move(value), 0, 0, {}});
            return;
        }
        if (parent >= nodes_.size() || parent_distance <= 0 ||
            child_at(nodes_[parent], parent_distance) != nullptr) {
            throw std::invalid_argument("invalid BK-tree link");
        }
        attach(std::move(value), parent, parent_distance);
    }

private:
    static const Index* child_at(const Node& node, int distance) {
        for (const auto& child : node.children) {
            if (child.first == distance) return &child.second;
        }
        return nullptr;
    }

    void attach(T value, Index parent, int distance) {
        if (nodes_.size() > std::numeric_limits<Index>::max()) {
            throw std::length_error("BK-tree is full");
        }
        const auto index = static_cast<Index>(nodes_.size());
        nodes_.push_back({std::move(value), parent, distance, {}});
        nodes_[parent].children.emplace_back(distance, index);
    }

    Distance distance_;
    std::vector<Node> nodes_;
};

}  // namespace bktree
