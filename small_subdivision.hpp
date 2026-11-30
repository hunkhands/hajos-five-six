#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

#ifndef HAJOS_MAX_VERTICES
#define HAJOS_MAX_VERTICES 16
#endif
constexpr int max_vertices = HAJOS_MAX_VERTICES;
static_assert(max_vertices <= 62, "single-character graph6 order required");
#if HAJOS_MAX_VERTICES <= 30
using Mask = unsigned;
inline int count(Mask set) { return __builtin_popcount(set); }
inline int first(Mask set) { return __builtin_ctz(set); }
inline int last(Mask set) { return 31-__builtin_clz(set); }
#else
using Mask = uint64_t;
inline int count(Mask set) { return __builtin_popcountll(set); }
inline int first(Mask set) { return __builtin_ctzll(set); }
inline int last(Mask set) { return 63-__builtin_clzll(set); }
#endif
constexpr int max_pairs = 15;

inline Mask bit(int v) { return Mask(1) << v; }

struct Graph {
    int n;
    std::array<Mask, max_vertices> neighbors{};
    explicit Graph(const std::string &line) : n(line.empty() ? 0 : line[0] - 63) {
        if (n < 1 || n > max_vertices || line.size() != 1u + (n * (n-1) / 2 + 5) / 6)
            throw std::runtime_error("invalid graph6 record");
        int offset = 0;
        for (int v = 1; v < n; ++v) {
            for (int u = 0; u < v; ++u, ++offset) {
                int word = line[1 + offset/6] - 63;
                if (word < 0 || word > 63) throw std::runtime_error("bad graph6 character");
                if ((word >> (5 - offset%6)) & 1) {
                    neighbors[u] |= bit(v);
                    neighbors[v] |= bit(u);
                }
            }
        }
    }
};

struct MissingPair {
    int a, b, order;
    Mask common;
};

class Finder {
    const Graph &g;
    const int k;
    const Mask all;
    std::array<MissingPair, max_pairs> pair{};
    std::array<std::string, max_pairs> routes;
    int pairs = 0;
    Mask branch = 0;

    // For a fixed branch set, take direct edges whenever possible. Search
    // common neighbors first. The final pass also permits paths of any length.
    bool route(int i, Mask free, bool long_paths) {
        if (i == pairs) return true;
        const auto &p = pair[i];
        for (Mask choices = p.common & free; choices; choices &= choices - 1) {
            int v = first(choices);
            if (route(i + 1, free ^ bit(v), long_paths)) {
                routes[p.order].assign(1, char('A' + v));
                return true;
            }
        }
        if (!long_paths || count(free) < pairs - i + 1) return false;
        std::string path;
        return extend(i, p.a, free, path);
    }

    bool extend(int i, int v, Mask free, std::string &path) {
        const auto &p = pair[i];
        if (!path.empty() && (g.neighbors[v] & bit(p.b))) {
            // End immediately: any extension would leave fewer vertices for
            // the remaining pairs. Length-two paths were tried in route().
            if (path.size() >= 2 && route(i + 1, free, true)) {
                routes[p.order] = path;
                return true;
            }
            return false;
        }
        if (count(free) <= pairs - i - 1) return false;
        for (Mask choices = free & g.neighbors[v]; choices; choices &= choices - 1) {
            int w = first(choices);
            path.push_back(char('A' + w));
            if (extend(i, w, free ^ bit(w), path)) return true;
            path.pop_back();
        }
        return false;
    }

    bool try_set(Mask selected, bool long_paths) {
        Mask free = all ^ selected;
        pairs = 0;
        for (Mask left = selected; left; left &= left - 1) {
            int a = first(left);
            for (Mask missing = (left & (left - 1)) & ~g.neighbors[a]; missing; missing &= missing - 1) {
                int b = first(missing);
                Mask common = free & g.neighbors[a] & g.neighbors[b];
                if (!common && !long_paths) return false;
                if (pairs == g.n - k) return false;
                pair[pairs] = {a, b, pairs, common};
                ++pairs;
            }
        }
        std::sort(pair.begin(), pair.begin() + pairs, [](const auto &p, const auto &q) {
            return count(p.common) < count(q.common);
        });
        if (!route(0, free, long_paths)) return false;
        branch = selected;
        return true;
    }

    bool choose_branches(Mask options, Mask selected, int needed, bool long_paths) {
        if (!needed) return try_set(selected, long_paths);
        int available=count(options);
        if (available<needed) return false;
        if (available==needed) return try_set(selected | options, long_paths);
        Mask top=bit(last(options));
        Mask rest=options ^ top;
        return choose_branches(rest, selected | top, needed-1, long_paths) ||
               choose_branches(rest, selected, needed, long_paths);
    }

    bool try_greedy_paths(Mask selected) {
        // try_set(selected,false) can stop before collecting every missing
        // pair. Rebuild the list before trying disjoint shortest paths.
        pairs=0;
        for(Mask as=selected;as;as &= as-1) {
            int a=first(as);
            for(Mask bs=(as&(as-1))&~g.neighbors[a];bs;bs &= bs-1) {
                int b=first(bs);
                pair[pairs]={a,b,pairs,(all^selected)&g.neighbors[a]&g.neighbors[b]};
                ++pairs;
            }
        }
        if(pairs>g.n-k) return false;
        std::sort(pair.begin(),pair.begin()+pairs,[](const auto& a,const auto& b){
            return count(a.common)<count(b.common);
        });
        for(int pass=0;pass<3;++pass) {
            Mask free=all^selected;
            bool found=true;
            for(int step=0;step<pairs && found;++step) {
                const auto& p=pair[pass==0?step:pass==1?pairs-1-step:(step+pairs/2)%pairs];
                std::array<int,max_vertices> pred{},queue{};
                int start=0,end=1,finish=-1;
                queue[0]=p.a;Mask unseen=free;
                while(start<end && finish<0) {
                    int v=queue[start++];
                    if(g.neighbors[v]&bit(p.b)) {finish=v;break;}
                    Mask next=unseen&g.neighbors[v];unseen &= ~next;
                    for(;next;next &= next-1) {
                        int w=first(next);pred[w]=v;queue[end++]=w;
                    }
                }
                if(finish<0) {found=false;continue;}
                std::string route;
                for(int v=finish;v!=p.a;v=pred[v]) {route+=char('A'+v);free &= ~bit(v);}
                std::reverse(route.begin(),route.end());routes[p.order]=route;
            }
            if(found) {branch=selected;return true;}
        }
        return false;
    }

    std::string certificate() const {
        if (!branch) return "?";
        std::string result;
        for (Mask s=branch;s;s &= s-1) result.push_back(char('A'+first(s)));
        for (int i=0;i<pairs;++i) result+=routes[i]+".";
        return result;
    }

public:
    Finder(const Graph &graph, int colors) : g(graph), k(colors), all(bit(g.n) - 1) {}

    std::string rooted(Mask branches) {
        if ((branches & ~all) || count(branches)!=k) throw std::runtime_error("invalid branch set");
        if (!try_set(branches,false)) try_set(branches,true);
        return certificate();
    }

    std::string find(bool exhaustive = true) {
        Mask eligible = 0;
        for (int v = 0; v < g.n; ++v)
            if (count(g.neighbors[v]) >= k - 1) eligible |= bit(v);
        if (count(eligible) < k) return "?";
        for (Mask roots = eligible; roots && !branch; roots &= roots - 1) {
            Mask chosen = bit(first(roots));
            while (count(chosen) < k) {
                int best = -1, best_score = -1;
                for (Mask choices = eligible ^ chosen; choices; choices &= choices - 1) {
                    int v = first(choices);
                    int score = (max_vertices + 1) * count(g.neighbors[v] & chosen) + count(g.neighbors[v]);
                    if (score > best_score) { best = v; best_score = score; }
                }
                chosen |= bit(best);
            }
            if(!try_set(chosen, false) && g.n>16) try_greedy_paths(chosen);
        }
        for (bool long_paths : {false, true}) {
            if (branch || !exhaustive) break;
            choose_branches(eligible, 0, k, long_paths);
        }
        return certificate();
    }
};
