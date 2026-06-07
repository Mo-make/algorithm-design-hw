#include "knapsack_bb.h"

#include <algorithm>
#include <queue>
#include <utility>

namespace knapsack {

namespace {

// Item with precomputed density and original index
struct Item {
    int weight;
    int value;
    int original_index;
    double density;  // value / weight
};

// Node in the branch-and-bound search tree
struct Node {
    int level;               // index of the last decided item (-1 for root)
    long long profit;        // accumulated value so far
    long long weight;        // accumulated weight so far
    double bound;            // optimistic upper bound
    std::vector<int> selected; // selection decisions made so far
};

// Compute the optimistic upper bound: current profit + fractional knapsack
// greedy fill on remaining items (sorted by density descending).
double compute_bound(int level, long long profit, long long weight,
                     const std::vector<Item>& items, int capacity) {
    if (weight > capacity) {
        return 0.0;
    }

    double bound = static_cast<double>(profit);
    long long remaining_capacity = capacity - weight;
    const int n = static_cast<int>(items.size());

    for (int i = level + 1; i < n && remaining_capacity > 0; ++i) {
        const auto& it = items[i];
        if (it.weight <= remaining_capacity) {
            bound += it.value;
            remaining_capacity -= it.weight;
        } else {
            // Take fractional part
            bound += it.density * remaining_capacity;
            remaining_capacity = 0;
        }
    }
    return bound;
}

}  // anonymous namespace

BbResult solve_bb(const std::vector<int>& weights,
                  const std::vector<int>& values,
                  int capacity) {
    BbResult result;

    const int n = static_cast<int>(weights.size());
    if (n != static_cast<int>(values.size())) {
        result.message = "weights and values size mismatch";
        return result;
    }
    if (capacity < 0) {
        result.message = "negative capacity";
        return result;
    }
    if (n == 0) {
        result.max_profit = 0;
        result.selected.clear();
        result.time_ms = 0.0;
        result.success = true;
        result.message = "ok";
        result.nodes_explored = 0;
        return result;
    }

    // Build items with original index mapping
    std::vector<Item> items(n);
    for (int i = 0; i < n; ++i) {
        items[i].weight        = weights[i];
        items[i].value         = values[i];
        items[i].original_index = i;
        items[i].density       = static_cast<double>(values[i]) / weights[i];
    }

    // Sort by value density descending
    std::sort(items.begin(), items.end(),
              [](const Item& a, const Item& b) {
                  return a.density > b.density;
              });

    auto start = std::chrono::steady_clock::now();

    long long best_value = 0;
    std::vector<int> best_selection(n, 0);
    long long nodes_explored = 0;

    // Max-heap: nodes with higher bound come first
    auto cmp = [](const Node& a, const Node& b) {
        return a.bound < b.bound;  // smaller bound = lower priority
    };
    std::priority_queue<Node, std::vector<Node>, decltype(cmp)> pq(cmp);

    // Root node
    Node root;
    root.level = -1;
    root.profit = 0;
    root.weight = 0;
    root.selected.assign(n, 0);
    root.bound = compute_bound(-1, 0, 0, items, capacity);
    pq.push(root);
    ++nodes_explored;

    while (!pq.empty()) {
        Node node = pq.top();
        pq.pop();

        // Prune: bound not better than current best
        if (node.bound <= best_value) {
            continue;
        }

        const int next_level = node.level + 1;
        if (next_level >= n) {
            // Leaf node: update best
            if (node.profit > best_value) {
                best_value = node.profit;
                best_selection = node.selected;
            }
            continue;
        }

        const auto& item = items[next_level];

        // --- Left child: include the item ---
        if (node.weight + item.weight <= capacity) {
            Node left;
            left.level   = next_level;
            left.weight  = node.weight + item.weight;
            left.profit  = node.profit + item.value;
            left.selected = node.selected;
            left.selected[next_level] = 1;
            left.bound   = compute_bound(next_level, left.profit, left.weight,
                                          items, capacity);
            ++nodes_explored;

            if (left.bound > best_value) {
                pq.push(left);
            }
        }

        // --- Right child: exclude the item ---
        Node right;
        right.level   = next_level;
        right.weight  = node.weight;
        right.profit  = node.profit;
        right.selected = node.selected;
        right.selected[next_level] = 0;
        right.bound   = compute_bound(next_level, right.profit, right.weight,
                                       items, capacity);
        ++nodes_explored;

        if (right.bound > best_value) {
            pq.push(right);
        }
    }

    // Map selection back to original item order
    result.selected.assign(n, 0);
    for (int i = 0; i < n; ++i) {
        if (best_selection[i] == 1) {
            result.selected[items[i].original_index] = 1;
        }
    }

    result.max_profit     = best_value;
    result.nodes_explored = nodes_explored;

    auto end = std::chrono::steady_clock::now();
    result.time_ms =
        std::chrono::duration<double, std::milli>(end - start).count();
    result.success = true;
    result.message = "ok";
    return result;
}

}  // namespace knapsack