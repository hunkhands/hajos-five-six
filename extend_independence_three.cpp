// Enumerate single-vertex extensions of TK6-free alpha<=3 cores. Record only
// unclosed extensions. A verified subdivision on a subset of the new vertex's
// neighbors also certifies every superset, since the same paths remain valid.
#include "certified_graph.hpp"
#include "triple_partition.hpp"
#include <cstdint>

struct NextCounts {
    uint64_t inputs = 0, inadmissible_base = 0, admissible = 0, certificates = 0, inherited = 0, output = 0;
};

// At order sixteen, deleting a degree-five vertex leaves five independent
// triples. Its ten nonneighbors contain no independent triple, so each color
// consists of one neighbor and a disjoint nonedge pair among the nonneighbors.
// With degree six there is one singleton nonneighbor shared by two
// nonadjacent neighbors in a triple, and four nonedge pairs. Add the two
// neighbors of that color first; later isomorphic relabelings may permute them.
std::vector<Mask> spare_color_supports(const Graph& g,int degree) {
    Mask all=bit(g.n)-1, near=g.neighbors[0], far=all & ~(near|1u);
    if(count(far)!=15-degree || count(near)>=degree) throw std::runtime_error("wrong rooted frontier");
    std::vector<Mask> available;
    std::array<Mask,5> matching{};
    auto record=[&](Mask m) {
        if(std::find(available.begin(),available.end(),m)==available.end()) available.push_back(m);
    };
    auto assign=[&](auto&& self,Mask left,Mask slots)->void {
        if(!left) {
            for(Mask m=slots;m;m &= m-1) {
                Mask pair=matching[first(m)];
                record(pair);
            }
            return;
        }
        int y=first(left);
        for(Mask m=slots;m;m &= m-1) {
            int i=first(m);
            if(!(matching[i]&g.neighbors[y])) self(self,left ^ bit(y),slots ^ bit(i));
        }
    };
    auto enumerate=[&](auto&& self,Mask left,int i,Mask singleton)->void {
        if(!left) {
            if(!singleton) {assign(assign,near,31);return;}
            Mask possible=near & ~g.neighbors[first(singleton)];
            if(count(near)<2) {
                if(possible==near) record(singleton);
                return;
            }
            for(Mask ys=possible;ys;ys &= ys-1) {
                int u=first(ys);
                for(Mask zs=(ys & (ys-1)) & ~g.neighbors[u];zs;zs &= zs-1)
                    assign(assign,near ^ bit(u) ^ bit(first(zs)),15);
            }
            return;
        }
        int u=first(left);Mask rest=left ^ bit(u);
        for(Mask choices=rest & ~g.neighbors[u];choices;choices &= choices-1) {
            int v=first(choices);matching[i]=bit(u)|bit(v);
            self(self,rest ^ bit(v),i+1,singleton);
        }
    };
    if(degree==5) enumerate(enumerate,far,0,0);
    else for(Mask us=far;us;us &= us-1) {
        Mask singleton=bit(first(us));
        enumerate(enumerate,far ^ singleton,0,singleton);
    }
    return available;
}

void extend(const Graph& g, int max_core, int k, int root_mode, NextCounts& counts) {
    const Mask all = bit(g.n) - 1;
    // The -2 mode searches minimum counterexamples after the twelve-vertex
    // Ramsey-core and degree-eleven/twelve exclusions have been established.
    const bool five_free = max_core == -3;
    const bool bounded = max_core == -2 || five_free;
    const bool partitioned = root_mode>=100;
    const bool fixed_near = root_mode>=40 && root_mode<50;
    const bool minimum_edges = root_mode>=20 && root_mode<40;
    const int degree_cap = root_mode>=200 ? 8 : fixed_near ? root_mode-40 : minimum_edges ? root_mode-20 : 10;
    const int core_bound = bounded ? 11 : max_core;
    Mask saturated = 0;
    if (bounded) {
        for (int v=0; v<g.n; ++v) {
            int d=count(g.neighbors[v]);
            if (d>degree_cap) { ++counts.inadmissible_base; return; }
            if (d==degree_cap) saturated |= bit(v);
        }
    }
    std::vector<unsigned char> has_pair(all+1), has_triple(all+1), certified_subset(all+1);
    for (Mask m = 1; m <= all; ++m) {
        int v = first(m);
        Mask rest = m & (m-1), nonneighbors = rest & ~g.neighbors[v];
        has_pair[m] = has_pair[rest] || nonneighbors;
        has_triple[m] = has_triple[rest] || has_pair[nonneighbors];
    }
    // Optional critical-counterexample search. The largest K4-free induced
    // subset is fixed to max_core. Every new set of size max_core+1 would
    // contain the new vertex and an existing K4-free max_core-set.
    std::vector<Mask> cores;
    std::vector<unsigned char> triangle, forbidden;
    if (max_core) {
        std::vector<unsigned char> edge(all+1), four(all+1);
        triangle.resize(all+1);
        forbidden.resize(all+1);
        for (Mask m=1; m<=all; ++m) {
            int v=first(m); Mask rest=m&(m-1), common=rest&g.neighbors[v];
            edge[m]=edge[rest] || common;
            triangle[m]=triangle[rest] || edge[common];
            four[m]=four[rest] || triangle[common];
            if (five_free && four[common]) { ++counts.inadmissible_base; return; }
            if (core_bound>0 && !four[m] && count(m)==core_bound) cores.push_back(m);
            if (core_bound>0 && !four[m] && count(m)==core_bound+1) {++counts.inadmissible_base;return;}
            if (five_free || (count(m)!=5 && count(m)!=6)) continue;
            int missing_twice=0;
            for (Mask vs=m;vs && missing_twice<=2;vs &= vs-1)
                missing_twice+=count(m & ~g.neighbors[first(vs)])-1;
            if (missing_twice>2) continue;
            if (count(m)==6) {++counts.inadmissible_base;return;}
            if (missing_twice==2) forbidden[m]=true;
            else for (Mask vs=m;vs;vs &= vs-1) forbidden[m ^ bit(first(vs))]=true;
        }
        if (max_core>0 && cores.empty()) throw std::runtime_error("input lacks specified K4-free core");
        if (five_free) forbidden=std::move(four);
        else for (Mask m=1;m<=all;++m) if (forbidden[m]) {
            for (Mask choices=all ^ m;choices;choices &= choices-1) forbidden[m|bit(first(choices))]=true;
        }
    }
    std::vector<Mask> pairs;
    Mask must_see=0;
    int target_degree=root_mode==3?6:5;
    const Mask far=all & ~(g.neighbors[0] | 1u);
    int max_far_degree=g.n;
    unsigned last_rank=~0u;
    if (fixed_near) {
        Mask near=g.neighbors[0];
        if(count(near)!=degree_cap || !five_free) throw std::runtime_error("wrong maximum-degree cone");
        int missing=16-g.n;
        for(int v=0;v<g.n;++v) {
            int d=count(g.neighbors[v]);
            if(d+missing<7) return;
            if(d+missing==7) must_see |= bit(v);
        }
        for(Mask vs=far;vs;vs &= vs-1)
            max_far_degree=std::min(max_far_degree,count(g.neighbors[first(vs)]&near));
        // Each neighbor of the root must ultimately miss a nonedge in the
        // fixed total set of 15-Delta nonneighbors. Its other incidences into
        // that set cannot exceed 13-Delta.
        for(Mask vs=near;vs;vs &= vs-1) {
            int v=first(vs),used=count(g.neighbors[v]&far);
            if(used>13-degree_cap || count(g.neighbors[v]&near)+1+13-degree_cap<7) return;
            if(used==13-degree_cap) saturated |= bit(v);
        }
    } else if (partitioned) {
        target_degree=(root_mode%100)/10;
        int match_count=(root_mode-100)%10;
        if(!five_free) throw std::runtime_error("the edge-minimal search requires the sixteen-vertex bounds");
        pairs=next_triple_supports(g,target_degree,match_count);
        if(pairs.empty()) return;
        int singles=count(far)-2*match_count, empty=5-singles-match_count;
        int early=3*empty+2*singles;
        std::vector<int> old;
        for(Mask ys=g.neighbors[0];ys;ys &= ys-1)
            old.push_back(count(far & g.neighbors[first(ys)]));
        std::sort(old.begin(),old.end());
        if(int(old.size())>early) max_far_degree=old[early];
        int first_size=empty?3:singles?2:1;
        if(!old.empty() && int(old.size())<first_size) max_far_degree=old.front();
        for(int v=0;v<g.n;++v) {
            int possible=count(g.neighbors[v])+16-g.n;
            if(possible<target_degree) return;
            if(possible==target_degree) must_see |= bit(v);
        }
    } else if (minimum_edges) {
        if(count(far)!=15-degree_cap || !five_free) throw std::runtime_error("incorrect fixed nonneighbors");
        for(Mask ys=g.neighbors[0];ys;ys &= ys-1) {
            Mask mask=far & g.neighbors[first(ys)];
            last_rank=std::min(last_rank,(unsigned(count(mask))<<16)|mask);
            if(!has_pair[far ^ mask]) throw std::runtime_error("unsupported old center edge");
        }
        // All still-missing vertices are neighbors of 0. Degree at least six
        // is already proved for the complete candidate.
        for(int v=0;v<g.n;++v) {
            int possible=count(g.neighbors[v])+16-g.n;
            if(possible<6) return;
            if(possible==6) must_see |= bit(v);
        }
    } else if(root_mode>=2) {
        pairs=spare_color_supports(g,target_degree);
        if(pairs.empty()) return;
        for(int v=0;v<g.n;++v) {
            int possible=count(g.neighbors[v])+16-g.n;
            if(possible<target_degree) return;
            if(possible==target_degree) must_see |= bit(v);
        }
        if (five_free && target_degree==6) {
            std::vector<int> old;
            for(Mask ys=g.neighbors[0];ys;ys &= ys-1)
                old.push_back(count(far & g.neighbors[first(ys)]));
            std::sort(old.begin(),old.end());
            // Start with the two vertices of the shared triple, in decreasing
            // far-degree, then add the other four in decreasing far-degree.
            // The third smallest previous degree bounds the smallest among
            // the old singletons, regardless of the rooted canonical labeling.
            if(old.size()==1) max_far_degree=old.front();
            if(old.size()>=3) max_far_degree=old[2];
        }
    }
    for (Mask neighbors = 0; neighbors <= all; ++neighbors) {
        if (bounded && ((neighbors & saturated) || count(neighbors)>degree_cap)) continue;
        if (has_triple[all ^ neighbors]) continue;
        if (root_mode==1 && (neighbors & 1)) continue;
        if (fixed_near) {
            if((neighbors&1) || (neighbors&must_see)!=must_see || count(neighbors)+15-g.n<7) continue;
            if(count(neighbors&g.neighbors[0])>max_far_degree) continue;
            if(g.n>=14) {
                bool viable=true;
                for(Mask ys=g.neighbors[0];viable && ys;ys &= ys-1) {
                    int y=first(ys);
                    Mask absent=far & ~g.neighbors[y];
                    if(has_pair[absent]) continue;
                    if(g.n==14) viable=bool(absent)||!(neighbors & bit(y));
                    else viable=!(neighbors & bit(y)) && bool(absent & ~neighbors);
                }
                if(!viable) continue;
            }
        } else if (partitioned) {
            if(!(neighbors&1) || (neighbors&must_see)!=must_see || count(neighbors)+15-g.n<target_degree) continue;
            if(count(neighbors&far)>max_far_degree || !has_pair[far & ~neighbors]) continue;
            if(std::none_of(pairs.begin(),pairs.end(),[&](Mask support){return !(neighbors&support);})) continue;
        } else if (minimum_edges) {
            if(!(neighbors & 1) || (neighbors&must_see)!=must_see || count(neighbors)+15-g.n<6) continue;
            Mask mask=neighbors&far;
            if(((unsigned(count(mask))<<16)|mask)>last_rank || !has_pair[far ^ mask]) continue;
        } else if (root_mode>=2) {
            if (!(neighbors&1) || (neighbors&must_see)!=must_see || count(neighbors)+15-g.n<target_degree) continue;
            // In degree five at least one pair is nonadjacent (otherwise K6).
            // In degree six begin with the two members of the shared triple.
            if (count(g.neighbors[0])==1 && (neighbors&g.neighbors[0])) continue;
            if (count(neighbors & far)>max_far_degree) continue;
            if (std::none_of(pairs.begin(),pairs.end(),[&](Mask pair){return !(neighbors&pair);})) continue;
        }
        if (max_core && (forbidden[neighbors] || std::any_of(cores.begin(),cores.end(),
                [&](Mask c){return !triangle[neighbors & c];}))) continue;
        ++counts.admissible;
        if (certified_subset[neighbors]) { ++counts.inherited; continue; }
        Matrix extended = add_vertex(g.neighbors, g.n, neighbors);
        if (!certified(extended, g.n+1,k)) {
            std::cout << graph6(extended, g.n+1) << '\n';
            ++counts.output;
            continue;
        }
        ++counts.certificates;
        Mask rest = all ^ neighbors;
        for (Mask extra = rest; extra; extra = (extra-1) & rest)
            certified_subset[neighbors | extra] = true;
    }
}

int main(int argc, char** argv) {
    if (argc < 2 || argc > 5) throw std::runtime_error("supply input order and optional maximum K4-free core size and target clique order");
    const int max_core=argc>=3?std::stoi(argv[2]):0;
    const int k=argc>=4?std::stoi(argv[3]):6;
    int root_mode=0;
    if(argc==5) {
        std::string mode=argv[4];
        if(mode=="fixed-apex") root_mode=1;
        else if(mode=="degree-five") root_mode=2;
        else if(mode=="degree-six") root_mode=3;
        else if(mode.rfind("max-degree-",0)==0) {
            int d=std::stoi(mode.substr(11));
            if(d<6||d>10) throw std::runtime_error("invalid maximum degree");
            root_mode=20+d;
        }
        else if(mode.rfind("cone-sixteen-",0)==0) {
            int d=std::stoi(mode.substr(13));
            if(d<7||d>9) throw std::runtime_error("invalid sixteen-vertex maximum");
            root_mode=40+d;
        }
        else if(mode.rfind("triples-",0)==0 || mode.rfind("tight-triples-",0)==0) {
            bool tight=mode.rfind("tight-triples-",0)==0;
            auto start=tight?14u:8u;
            auto sep=mode.find('-',start);
            if(sep==std::string::npos) throw std::runtime_error("missing matching count");
            int d=std::stoi(mode.substr(start,sep-start)),p=std::stoi(mode.substr(sep+1));
            if(d<6||d>10||p<0||p>4) throw std::runtime_error("invalid rooted color options");
            root_mode=(tight?200:100)+10*d+p;
        }
        else throw std::runtime_error("unknown apex option");
    }
    if ((k!=5 && k!=6) || (max_core && k!=6)) throw std::runtime_error("unsupported bounds");
    int n=std::stoi(argv[1]);
    if (n < 5 || n > 15) throw std::runtime_error("expected 5 through 15");
    if (max_core < -3 || (max_core>0 && (max_core>n || max_core<4))) throw std::runtime_error("invalid core size");
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    NextCounts counts;
    std::string record;
    while (std::getline(std::cin,record)) {
        Graph g(record);
        if (g.n != n) throw std::runtime_error("wrong input order");
        ++counts.inputs;
        extend(g,max_core,k,root_mode,counts);
    }
    if (std::cin.bad() || !std::cout || counts.admissible != counts.certificates+counts.inherited+counts.output)
        throw std::runtime_error("lost input or extension");
    std::cerr << "cores=" << counts.inputs << " excluded-cores=" << counts.inadmissible_base << " admissible=" << counts.admissible
              << " verified=" << counts.certificates << " supersets=" << counts.inherited
              << " survivors=" << counts.output << '\n';
}
