// Verify a complete stream of positive subdivision witnesses. This program
// reads graph6 edges by their triangular index, independently of the finder.
#include "verify_subdivision.hpp"

using hajos_verify::require;
using hajos_verify::verify;

int main(int argc, char **argv) {
    if (argc != 6) {
        std::cerr << "Usage: verify_critical n k expected-count graphs.g6 witnesses.txt\n";
        return 2;
    }
    int n = std::stoi(argv[1]), k = std::stoi(argv[2]);
    auto expected = std::stoull(argv[3]);
    require((k == 5 || k == 6) && k <= n && n <= 16, "unsupported inputs");
    std::ifstream graphs(argv[4]), proofs(argv[5]);
    require(graphs.good() && proofs.good(), "cannot open inputs");
    std::string graph, proof;
    unsigned long long rows = 0;
    try {
        while (std::getline(graphs, graph)) {
            require(static_cast<bool>(std::getline(proofs, proof)), "too few witnesses");
            verify(n, k, graph, proof);
            ++rows;
        }
        require(!graphs.bad() && !proofs.bad() && !std::getline(proofs, proof),
                "read error or extra witnesses");
        require(rows == expected, "catalog count mismatch");
    } catch (const std::exception &error) {
        std::cerr << "n=" << n << " k=" << k << " row " << rows + 1 << ": " << error.what() << '\n';
        return 1;
    }
    std::cout << "n=" << n << " k=" << k << " verified " << rows << " subdivisions\n";
}
