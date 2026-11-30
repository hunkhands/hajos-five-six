// Test connected odd multigraphs with maximum degree five and exactly one
// more edge than five maximum-size matchings can cover. Input: a complete
// graph6 catalogue of connected simple skeletons of one order. Every copy
// of a parallel edge becomes a distinct vertex of the line graph.
#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

struct Cut {
    unsigned side;
    std::vector<int> crossings;
};

struct Counts {
    std::uint64_t skeletons = 0, assignments = 0, clique = 0, fan = 0, colored = 0, exceptions = 0;
};

class Multigraphs {
    int n, goal;
    unsigned all;
    std::vector<std::pair<int,int>> edges;
    std::vector<int> degree, weight;
    std::vector<unsigned> remaining;
    std::vector<Cut> cuts;
    std::vector<std::array<int,3>> triangles;
    Counts &total;
    bool classify;

    bool color_edges(std::vector<unsigned> &used, std::vector<unsigned> &colors, int left) const {
        if (!left) return true;
        int chosen = -1, best_slack = 6;
        unsigned available = 0;
        for (unsigned i = 0; i < edges.size(); ++i) if (!colors[i]) {
            auto [a,b] = edges[i];
            unsigned palette = 31u & ~(used[a] | used[b]);
            int slack = __builtin_popcount(palette) - weight[i];
            if (slack < 0) return false;
            if (slack < best_slack) { chosen = i; available = palette; best_slack = slack; }
        }
        auto [a,b] = edges[chosen];
        for (unsigned group = available; group; group = (group - 1) & available) {
            if (__builtin_popcount(group) != weight[chosen]) continue;
            used[a] |= group; used[b] |= group; colors[chosen] = group;
            if (color_edges(used, colors, left - 1)) return true;
            used[a] ^= group; used[b] ^= group; colors[chosen] = 0;
            // The five colors can be permuted arbitrarily before the first edge.
            if (left == static_cast<int>(edges.size())) break;
        }
        return false;
    }

    bool five_colorable() const {
        std::vector<unsigned> used(n), colors(edges.size());
        if (!color_edges(used, colors, static_cast<int>(edges.size()))) return false;
        std::fill(used.begin(), used.end(), 0);
        for (unsigned i = 0; i < edges.size(); ++i) {
            auto [a,b] = edges[i];
            if (__builtin_popcount(colors[i]) != weight[i] || colors[i] >= 32 ||
                (used[a] & colors[i]) || (used[b] & colors[i]))
                throw std::runtime_error("bad five-edge-coloring");
            used[a] |= colors[i]; used[b] |= colors[i];
        }
        return true;
    }

    // Check the cut-based answer again by actually routing five integral
    // units from x to either endpoint. Terminate paths on reaching a or b.
    bool sends_five(int x, int a, int b) const {
        std::array<std::array<int,15>,15> residual{};
        for (unsigned i = 0; i < edges.size(); ++i) {
            auto [v,w] = edges[i];
            residual[v][w] = residual[w][v] = weight[i];
        }
        for (int flow = 0; flow < 5; ++flow) {
            std::array<int,15> previous{}, queue{};
            previous.fill(-1);
            previous[x] = x;
            queue[0] = x;
            int tail = 1, target = -1;
            for (int head = 0; head < tail && target < 0; ++head) {
                int v = queue[head];
                for (int w = 0; w < n; ++w) {
                    if (previous[w] >= 0 || residual[v][w] == 0) continue;
                    previous[w] = v;
                    queue[tail++] = w;
                    if (w == a || w == b) { target = w; break; }
                }
            }
            if (target < 0) return false;
            for (int v = target; v != x; v = previous[v]) {
                --residual[previous[v]][v];
                ++residual[v][previous[v]];
            }
        }
        return true;
    }

    void examine() {
        ++total.assignments;
        for (auto [i,j,k] : triangles) {
            if (weight[i] + weight[j] + weight[k] >= 6) { ++total.clique; return; }
        }
        unsigned centers = 0;
        for (int v = 0; v < n; ++v) if (degree[v] == 5) centers |= 1u << v;
        std::vector<unsigned> small;
        for (const Cut &cut : cuts) {
            int capacity = 0;
            for (int e : cut.crossings) capacity += weight[e];
            if (capacity < 5) small.push_back(cut.side);
        }
        for (auto [a,b] : edges) {
            unsigned ends = (1u << a) | (1u << b);
            unsigned candidates = centers & ~ends;
            for (unsigned side : small) {
                if ((side & ends) == ends) candidates &= side;
                else if (!(side & ends)) candidates &= all ^ side;
                if (!candidates) break;
            }
            if (candidates) {
                if (!sends_five(__builtin_ctz(candidates), a, b))
                    throw std::runtime_error("cut and routing certificates disagree");
                ++total.fan;
                return;
            }
        }
        if (classify && five_colorable()) { ++total.colored; return; }
        ++total.exceptions;
        std::cout << n;
        for (unsigned i = 0; i < edges.size(); ++i)
            std::cout << ' ' << edges[i].first << ',' << edges[i].second << ',' << weight[i];
        std::cout << '\n';
    }

    void assign(unsigned i, int extra) {
        if (!extra) { examine(); return; }
        if (i == edges.size()) return;
        int capacity = 0;
        for (unsigned vertices = remaining[i]; vertices; vertices &= vertices - 1)
            capacity += 5 - degree[__builtin_ctz(vertices)];
        if (capacity < 2 * extra) return;
        auto [a,b] = edges[i];
        int limit = std::min({extra, 5 - degree[a], 5 - degree[b]});
        for (int copies = 0; copies <= limit; ++copies) {
            weight[i] += copies;
            degree[a] += copies; degree[b] += copies;
            assign(i + 1, extra - copies);
            degree[a] -= copies; degree[b] -= copies;
            weight[i] -= copies;
        }
    }

public:
    Multigraphs(int order, Counts &counts, bool all_sizes)
        : n(order), goal(all_sizes ? (5 * order)/2 : 5 * (order/2) + 1),
          all((1u << order) - 1), degree(order), total(counts), classify(all_sizes) {}

    void run(const std::string &g6) {
        if (int(g6.size()) != 1 + (n*(n-1)/2 + 5)/6 || g6[0] - '?' != n)
            throw std::runtime_error("incorrect graph6 order or length");
        ++total.skeletons;
        std::vector<std::vector<int>> id(n, std::vector<int>(n, -1));
        for (int b = 1; b < n; ++b) for (int a = 0; a < b; ++a) {
            int index = b*(b-1)/2 + a;
            if ((g6[1+index/6] - '?') >> (5 - index%6) & 1) {
                id[a][b] = id[b][a] = static_cast<int>(edges.size());
                edges.emplace_back(a,b); ++degree[a]; ++degree[b];
            }
        }
        if (*std::max_element(degree.begin(), degree.end()) > 5 || int(edges.size()) > goal) return;
        weight.assign(edges.size(), 1);
        remaining.resize(edges.size() + 1);
        for (int i = int(edges.size()) - 1; i >= 0; --i) {
            auto [a,b] = edges[i];
            remaining[i] = remaining[i+1] | (1u << a) | (1u << b);
        }
        for (int c = 2; c < n; ++c) for (int b = 1; b < c; ++b) for (int a = 0; a < b; ++a)
            if (id[a][b] >= 0 && id[a][c] >= 0 && id[b][c] >= 0)
                triangles.push_back({id[a][b],id[a][c],id[b][c]});
        // A single vertex on one shore cannot separate a degree-five center
        // from both ends of an edge by a cut of size less than five.
        for (unsigned side = 2; side < all; side += 2) {
            int size = __builtin_popcount(side);
            if (size < 2 || size > n-2) continue;
            Cut cut{side, {}};
            for (unsigned i = 0; i < edges.size(); ++i) {
                auto [a,b] = edges[i];
                if (((side >> a) ^ (side >> b)) & 1u) cut.crossings.push_back(i);
            }
            if (cut.crossings.size() < 5) cuts.push_back(std::move(cut));
        }
        for (int size = classify ? std::max(14, int(edges.size())) : goal; size <= goal; ++size)
            assign(0, size - int(edges.size()));
    }
};

int main(int argc, char **argv) {
    bool all_sizes = argc == 3 && std::string(argv[2]) == "--all";
    if (argc != 2 && !all_sizes) { std::cerr << "Usage: overfull order [--all] < connected.g6\n"; return 2; }
    int order = std::stoi(argv[1]);
    if (order < 3 || order > 15 || (!all_sizes && order % 2 != 1)) return 2;
    std::ios::sync_with_stdio(false);
    Counts counts;
    std::string graph;
    while (std::getline(std::cin, graph)) Multigraphs(order, counts, all_sizes).run(graph);
    std::cerr << "order " << order << ", " << counts.skeletons << " connected skeletons, "
              << counts.assignments << " multiplicity assignments, " << counts.clique
              << " cliques, " << counts.fan << " fans, " << counts.colored
              << " five-colorings, " << counts.exceptions << " exceptions\n";
}
