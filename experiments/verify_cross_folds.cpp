// Check all supplied cross-side matchings on the 17-vertex Hajós join.
#include "../critical_search_graph.hpp"
#include <algorithm>
#include <array>
#include <map>

using Records = std::map<std::string, int>;

void generate(const State& root, int left, Mask available,
              std::vector<std::pair<int, int>>& matching, Records& records) {
    if (left == 9 || matching.size() == 3) {
        std::vector<int> representative(root.n);
        std::iota(representative.begin(), representative.end(), 0);
        for (auto [a, b] : matching) representative[b] = a;
        std::vector<int> labels(root.n, -1);
        int order = 0;
        for (int v = 0; v < root.n; ++v) {
            if (representative[v] == v) labels[v] = order++;
            else labels[v] = labels[representative[v]];
        }
        State image = project(root, labels, order);
        ++records[graph6(image.a, image.n)];
        return;
    }
    generate(root, left + 1, available, matching, records);
    for (Mask choices = available & ~root.a[left]; choices; choices &= choices - 1) {
        int right = first(choices);
        matching.emplace_back(left, right);
        generate(root, left + 1, available ^ bit(right), matching, records);
        matching.pop_back();
    }
}

int main(int argc, char** argv) {
    if (argc != 3) throw std::runtime_error("supply the join and the cross-fold records");
    std::ifstream roots(argv[1]), graphs(argv[2]);
    std::string line, extra;
    if (!std::getline(roots, line) || std::getline(roots, extra) || !graphs)
        throw std::runtime_error("expected one root and a readable file of images");
    State root = from_record(line);
    if (root.n != 17) throw std::runtime_error("expected the 17-vertex root");
    Records expected;
    std::vector<std::pair<int, int>> matching;
    generate(root, 1, (bit(17) - 1) ^ (bit(9) - 1), matching, expected);
    std::array<int, 18> counts{};
    while (std::getline(graphs, line)) {
        auto found = expected.find(line);
        if (found == expected.end()) throw std::runtime_error("unexpected fold or multiplicity");
        if (--found->second == 0) expected.erase(found);
        State image = from_record(line);
        if (checked_proof(image.a, image.n, 6, true) == "?")
            throw std::runtime_error("no verified K6 subdivision in an image");
        ++counts.at(image.n);
    }
    if (graphs.bad() || !expected.empty() || counts[14] != 17934 || counts[15] != 1519 ||
        counts[16] != 63 || counts[17] != 1) throw std::runtime_error("incomplete replay");
    std::cout << "Verified complete matching coverage and 19,517 subdivisions.\n";
}
