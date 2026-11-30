// Extend every surviving 13-vertex Ramsey(4,4) core by one, two or three
// vertices. A verified TK6 or a four-vertex independent set excludes a branch.
#include "certified_graph.hpp"
#include <fstream>

struct CoreCounts {
    long long graphs = 0, certified_base = 0, extended[17]{}, witnesses[17]{}, low_degree[17]{};
};

// A candidate may grow further, so enforce the target degree only at full order.
void extend_core(const Matrix& adj, int n, int target, CoreCounts& counts) {
    const Mask all = bit(n) - 1;
    std::vector<Mask> independent_triples;
    for (int v = 0; v < n; ++v) {
        for (Mask choices = (bit(v) - 1) & ~adj[v]; choices; choices &= choices - 1) {
            int u = first(choices);
            for (Mask others = (bit(u) - 1) & ~adj[v] & ~adj[u]; others; others &= others-1)
                independent_triples.push_back(bit(v) | bit(u) | bit(first(others)));
        }
    }
    // Track sets containing a triple by upward closure, for constant-time lookup.
    std::vector<bool> bad(all + 1);
    for (Mask triple : independent_triples) bad[triple] = true;
    for (int v = 0; v < n; ++v)
        for (Mask m = 0; m <= all; ++m)
            if (m & bit(v)) bad[m] = bad[m] || bad[m ^ bit(v)];

    for (Mask neighbors = 0; neighbors <= all; ++neighbors) {
        if (bad[all ^ neighbors]) continue;
        ++counts.extended[n+1];
        auto next = add_vertex(adj, n, neighbors);
        bool can_reach_degree = true;
        for (int v = 0; v <= n; ++v)
            if (count(next[v]) + target - n - 1 < 5) can_reach_degree = false;
        if (!can_reach_degree) { ++counts.low_degree[n+1]; continue; }
        if (certified(next, n+1)) { ++counts.witnesses[n+1]; continue; }
        if (n+1 < target) extend_core(next, n+1, target, counts);
        else std::cout << graph6(next, n+1) << '\n';
    }
}

int main(int argc, char** argv) {
    if (argc != 4) throw std::runtime_error("supply target order, graph6 data and matching certificates");
    const int target = std::stoi(argv[1]);
    if (target < 14 || target > 16) throw std::runtime_error("unsupported target order");
    std::ifstream graphs(argv[2]), proofs(argv[3]);
    if (!graphs || !proofs) throw std::runtime_error("cannot open inputs");
    CoreCounts counts;
    std::string line, proof;
    while (std::getline(graphs, line)) {
        Graph g(line);
        if (g.n != 13 || !std::getline(proofs, proof)) throw std::runtime_error("wrong catalogue or certificate file");
        ++counts.graphs;
        if (proof != "?") { hajos_verify::verify(g.n, 6, line, proof); ++counts.certified_base; continue; }
        extend_core(g.neighbors, g.n, target, counts);
    }
    if (graphs.bad() || proofs.bad() || std::getline(proofs, proof) || counts.graphs != 1184231)
        throw std::runtime_error("incomplete input");
    std::cerr << "inputs=" << counts.graphs << " base-certificates=" << counts.certified_base << '\n';
    for (int n = 14; n <= target; ++n)
        std::cerr << "n=" << n << " extensions=" << counts.extended[n] << " degree=" << counts.low_degree[n]
                  << " certificates=" << counts.witnesses[n] << '\n';
}
