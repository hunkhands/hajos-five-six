#pragma once

#include "small_subdivision.hpp"
#include "bounded_linkages.hpp"
#include "verify_subdivision.hpp"
#include <vector>

using Matrix = std::array<Mask, max_vertices>;

inline std::string graph6(const Matrix& adj, int n) {
    std::string record(1 + (n * (n - 1) / 2 + 5) / 6, '?');
    record[0] += n;
    for (int v = 1; v < n; ++v) {
        for (int u = 0; u < v; ++u) {
            if (!(adj[v] & bit(u))) continue;
            int index = v * (v - 1) / 2 + u;
            record[1 + index / 6] += 1 << (5 - index % 6);
        }
    }
    return record;
}

inline Matrix add_vertex(Matrix adj, int n, Mask neighbors) {
    adj[n] = neighbors;
    for (Mask m = neighbors; m; m &= m - 1) adj[first(m)] |= bit(n);
    return adj;
}

inline std::string checked_proof(const Matrix& adj, int n, int k=6, bool exhaustive=true) {
    auto record = graph6(adj, n);
    Graph graph(record);
    if (graph.neighbors != adj) throw std::runtime_error("graph6 round trip changed adjacency");
    // The certificate reader checks the paths independently of the finder.
    auto proof = Finder(graph,k).find(exhaustive && n<=16);
    if(exhaustive && n>16 && proof=="?") proof=Linkages(graph,k).solve();
    if (proof != "?") hajos_verify::verify(n, k, record, proof);
    return proof;
}

inline bool certified(const Matrix& adj, int n, int k=6) {
    return checked_proof(adj, n, k) != "?";
}

