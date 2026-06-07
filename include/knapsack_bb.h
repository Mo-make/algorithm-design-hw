#pragma once

#include <chrono>
#include <string>
#include <vector>

namespace knapsack {

struct BbResult {
    long long max_profit = 0;
    std::vector<int> selected;  // selected[i] == 1 means item i is taken
    double time_ms = 0.0;
    bool success = false;
    std::string message;
    long long nodes_explored = 0;
};

// 0/1 Knapsack solved by Branch and Bound.
// Items are sorted by value density (value/weight) descending internally;
// the returned selected vector is mapped back to the original item order.
BbResult solve_bb(const std::vector<int>& weights,
                  const std::vector<int>& values,
                  int capacity);

}  // namespace knapsack