#pragma once

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace hajos_verify {

inline void require(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

inline bool adjacent(const std::string &graph, int a, int b) {
    if (a == b) return false;
    if (a > b) std::swap(a, b);
    int index = b * (b - 1) / 2 + a;
    return ((graph.at(1 + index / 6) - '?') >> (5 - index % 6)) & 1;
}

inline void verify(int n, int k, const std::string &graph, const std::string &proof) {
    require(graph.size() == 1u + (n * (n-1)/2 + 5)/6 && graph[0] - '?' == n,
            "wrong graph order or graph6 length");
    for (char ch : graph) require(ch >= '?' && ch <= '~', "invalid graph6 character");
    require(proof.size() >= static_cast<unsigned>(k), "missing subdivision");
    std::vector<int> branches;
    uint64_t used = 0;
    for (int i = 0; i < k; ++i) {
        int v = proof[i] - 'A';
        require(v >= 0 && v < n && (i == 0 || v > branches.back()), "bad branch vertices");
        used |= uint64_t(1) << v;
        branches.push_back(v);
    }
    unsigned pos = k;
    for (int i = 0; i < k; ++i) {
        for (int j = i + 1; j < k; ++j) {
            int last = branches[i], end = branches[j];
            if (adjacent(graph, last, end)) continue;
            while (pos < proof.size() && proof[pos] != '.') {
                int v = proof[pos++] - 'A';
                require(v >= 0 && v < n && !(used & (uint64_t(1) << v)), "reused or invalid path vertex");
                require(adjacent(graph, last, v), "missing path edge");
                used |= uint64_t(1) << v;
                last = v;
            }
            require(pos < proof.size() && proof[pos++] == '.' && adjacent(graph, last, end),
                    "incomplete path");
        }
    }
    require(pos == proof.size(), "unused witness data");
}

}  // namespace hajos_verify
