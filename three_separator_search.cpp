// Check the last three-vertex separation in three_vertex_separators.md.
// Input is the complete graph6 list from triangle_free_complements.cpp.
#include "certified_graph.hpp"

void verify_lift(const Matrix& filled, const Matrix& actual, int n, const std::string& proof) {
    std::string lifted = proof.substr(0, 6);
    size_t pos = 6;
    for (int i = 0; i < 6; ++i) {
        for (int j = i + 1; j < 6; ++j) {
            int a = proof[i] - 'A', b = proof[j] - 'A';
            std::vector<int> path{a};
            if (!(filled[a] & bit(b))) {
                while (proof.at(pos) != '.') path.push_back(proof.at(pos++) - 'A');
                ++pos;
            }
            path.push_back(b);
            if (actual[a] & bit(b)) continue;
            for (size_t step = 1; step < path.size(); ++step) {
                int u = path[step - 1], v = path[step];
                if (u >= n && v >= n) {
                    // The third terminal's index labels a different new triangle
                    // vertex for each unordered pair of the three terminals.
                    int third = 3 - (u - n) - (v - n);
                    lifted += char('A' + n + 3 + third);
                }
                if (step + 1 < path.size()) lifted += char('A' + v);
            }
            lifted += '.';
        }
    }
    if (pos != proof.size()) throw std::runtime_error("unused certificate data");
    hajos_verify::verify(n + 6, 6, graph6(actual, n + 6), lifted);
}

bool connected(const Graph& graph) {
    Mask reached = 1;
    while (true) {
        Mask previous = reached;
        for (Mask m = previous; m; m &= m - 1) reached |= graph.neighbors[first(m)];
        if (previous == reached) break;
    }
    return count(reached) == graph.n;
}

struct Totals {
    long long inputs = 0, bases = 0, pairs = 0, triples = 0;
    long long completed = 0, original = 0;
};

void check_base(const Graph& graph, Totals& total) {
    const int n = graph.n;
    const auto& adj = graph.neighbors;
    const Mask all = bit(n) - 1;
    if (!connected(graph) || certified(adj, n)) return;

    std::vector<bool> is_clique(all + 1), contains_four_clique(all + 1);
    std::vector<Mask> five_cliques, five_with_one_missing;
    for (Mask chosen = 0; chosen <= all; ++chosen) {
        int size = count(chosen), twice_edges = 0;
        for (Mask m = chosen; m; m &= m - 1) twice_edges += count(adj[first(m)] & chosen);
        is_clique[chosen] = twice_edges == size * (size - 1);
        if (size == 6 && twice_edges >= 28) return;
        if (size == 5 && twice_edges == 20) five_cliques.push_back(chosen);
        if (size == 5 && twice_edges == 18) five_with_one_missing.push_back(chosen);
        if (size == 4 && is_clique[chosen]) {
            Mask outside = all ^ chosen;
            for (Mask extra = outside;; extra = (extra - 1) & outside) {
                contains_four_clique[chosen | extra] = true;
                if (!extra) break;
            }
        }
    }
    ++total.bases;
    std::vector<Mask> attachments;
    for (Mask neighbors = 0; neighbors <= all; ++neighbors) {
        if (count(neighbors) < 2) continue;
        // A K6 missing at most one edge in D plus this single vertex.
        if (std::any_of(five_cliques.begin(), five_cliques.end(),
                [&](Mask five) { return count(five & neighbors) >= 4; })) continue;
        if (std::any_of(five_with_one_missing.begin(), five_with_one_missing.end(),
                [&](Mask five) { return (five & neighbors) == five; })) continue;
        if (!certified(add_vertex(adj, n, neighbors), n + 1)) attachments.push_back(neighbors);
    }

    const auto size = attachments.size();
    std::vector<std::vector<bool>> compatible(size, std::vector<bool>(size));
    std::vector<std::vector<size_t>> successors(size);
    for (size_t i = 0; i < size; ++i) {
        for (size_t j = i; j < size; ++j) {
            Mask a = attachments[i], b = attachments[j];
            if (!is_clique[all ^ (a | b)] || contains_four_clique[a & b]) continue;
            // One vertex of the separated triangle can realize the artificial edge.
            Matrix pair = add_vertex(add_vertex(adj, n, a), n + 1, b | bit(n));
            if (certified(pair, n + 2)) continue;
            compatible[i][j] = compatible[j][i] = true;
            successors[i].push_back(j);
            ++total.pairs;
        }
    }

    for (size_t i = 0; i < size; ++i) {
        for (size_t j : successors[i]) {
            for (size_t k : successors[j]) {
                if (!compatible[i][k]) continue;
                Mask a = attachments[i], b = attachments[j], c = attachments[k];
                if ((a | b | c) != all) continue;
                bool low_degree = false;
                for (int v = 0; v < n; ++v) {
                    int new_edges = ((a >> v) & 1) + ((b >> v) & 1) + ((c >> v) & 1);
                    if (count(adj[v]) + new_edges < 5) { low_degree = true; break; }
                }
                if (low_degree) continue;
                ++total.triples;
                // Each of the three sides of the artificial triangle can use a
                // different interior vertex from the separated three-clique.
                Matrix two = add_vertex(add_vertex(adj, n, a), n + 1, b | bit(n));
                Matrix filled = add_vertex(two, n + 2, c | bit(n) | bit(n + 1));
                Matrix actual = add_vertex(add_vertex(add_vertex(adj, n, a), n + 1, b), n + 2, c);
                Mask separator = 7u << n;
                for (int h = 0; h < 3; ++h) {
                    Mask earlier = (bit(h) - 1) << (n + 3);
                    actual = add_vertex(actual, n + 3 + h, separator | earlier);
                }
                auto proof = checked_proof(filled, n + 3);
                if (proof != "?") {
                    verify_lift(filled, actual, n, proof);
                    ++total.completed;
                    continue;
                }
                if (!certified(actual, n + 6))
                    throw std::runtime_error("unresolved graph: " + graph6(actual, n + 6));
                ++total.original;
            }
        }
    }
}

int main(int argc, char **argv) {
    if (argc != 2) throw std::runtime_error("supply the order of the component D");
    const int n = std::stoi(argv[1]);
    if (n < 8 || n > 10) throw std::runtime_error("expected order 8, 9, or 10");
    const std::array<long long, 3> expected_inputs{410, 1897, 12172};
    const std::array<long long, 3> expected_triples{704697, 265887, 16102};
    Totals total;
    std::string line;
    while (std::getline(std::cin, line)) {
        Graph g(line);
        if (g.n != n) throw std::runtime_error("incorrect input order");
        ++total.inputs;
        check_base(g, total);
    }
    if (std::cin.bad() || total.inputs != expected_inputs[n - 8] ||
        total.triples != expected_triples[n - 8] || total.completed + total.original != total.triples)
        throw std::runtime_error("unexpected enumeration counts");
    std::cout << "D order " << n << ", bases " << total.bases << ", pairs " << total.pairs
              << ", triples " << total.triples << ", checked in completed graph " << total.completed
              << ", checked in original graph " << total.original << '\n';
}
