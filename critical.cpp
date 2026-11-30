// Produce explicit clique subdivisions for an ordered stream of small graph6 graphs.
// Output lists the branch vertices in ascending order, then the internal
// vertices for each missing branch edge in lexicographic order. A '.' ends
// each such path. Vertex 0 is A. A '?' flags a graph for further investigation.
#include "small_subdivision.hpp"

int main(int argc, char **argv) {
    if (argc != 2 || (std::string(argv[1]) != "5" && std::string(argv[1]) != "6")) {
        std::cerr << "Usage: critical 5|6 < graphs.g6 > witnesses.txt\n";
        return 2;
    }
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int k = std::stoi(argv[1]);
    unsigned long long total = 0, unresolved = 0;
    std::string line;
    while (std::getline(std::cin, line)) {
        auto cert = Finder(Graph(line), k).find();
        std::cout << cert << '\n';
        unresolved += (cert == "?");
        ++total;
    }
    if (std::cin.bad() || !std::cout) throw std::runtime_error("I/O error");
    std::cerr << total << " graphs, " << unresolved << " unresolved\n";
    return unresolved ? 1 : 0;
}
