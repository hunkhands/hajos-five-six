// Read a complete small graph6 catalogue. Write the complements of its
// triangle-free graphs, keeping the catalogue's labels and order.
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>

int main(int argc, char **argv) {
    if (argc > 2) throw std::runtime_error("supply at most one order");
    int n = argc == 2 ? std::stoi(argv[1]) : 10;
    if (n < 8 || n > 10) throw std::runtime_error("expected order 8, 9, or 10");
    const std::array<unsigned long, 3> catalogue_sizes{12346, 274668, 12005168};
    const std::array<unsigned long, 3> triangle_free_sizes{410, 1897, 12172};
    std::ios::sync_with_stdio(false);
    std::string line;
    unsigned long rows = 0, saved = 0;
    while (std::getline(std::cin, line)) {
        if (line.size() != 1u + (n * (n - 1) / 2 + 5) / 6 || line[0] != '?' + n)
            throw std::runtime_error("incorrect graph6 order or length");
        std::array<unsigned, 10> adjacent{};
        bool triangle = false;
        std::string complement(line.size(), '?');
        complement[0] = line[0];
        int index = 0;
        for (int v = 1; v < n && !triangle; ++v) {
            for (int u = 0; u < v; ++u, ++index) {
                int bit = 1 << (5 - index % 6);
                if ((line[1 + index / 6] - '?') & bit) {
                    if (adjacent[u] & adjacent[v]) {
                        triangle = true;
                        break;
                    }
                    adjacent[u] |= 1u << v;
                    adjacent[v] |= 1u << u;
                } else {
                    complement[1 + index / 6] += bit;
                }
            }
        }
        ++rows;
        if (!triangle) {
            std::cout << complement << '\n';
            ++saved;
        }
    }
    if (std::cin.bad() || !std::cout || rows != catalogue_sizes[n - 8] || saved != triangle_free_sizes[n - 8])
        throw std::runtime_error("incomplete catalogue or incorrect triangle-free count");
}
