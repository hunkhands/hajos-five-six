// Search for a minimum six-color counterexample of order 14 or 15 and alpha <= 3.
// Vertex zero has maximum degree, with its entire neighborhood in the first core.
#include "five_coloring.hpp"
#include <cstdint>

struct Counts {
    uint64_t bases=0, impossible=0, upper_color=0, admissible=0, paths=0, colors=0, output=0;
};

// Recover exactly which edges at the newest vertex a checked subdivision uses.
Mask incident_support(const Graph& graph, const std::string& proof) {
    int last=graph.n-1;
    Mask support=0;
    auto edge=[&](int a,int b) {
        if(a==last) support |= bit(b);
        if(b==last) support |= bit(a);
    };
    size_t at=6;
    for(int i=0;i<6;++i) for(int j=i+1;j<6;++j) {
        int a=proof[i]-'A', b=proof[j]-'A';
        if(!(graph.neighbors[a]&bit(b))) {
            while(proof.at(at)!='.') {
                int next=proof[at++]-'A';
                edge(a,next);a=next;
            }
            ++at;
        }
        edge(a,b);
    }
    if(at!=proof.size()) throw std::runtime_error("bad certificate length");
    return support;
}

void supersets(std::vector<unsigned char>& flags, Mask required, Mask domain) {
    if(required & ~domain) return;
    Mask options=domain ^ required;
    for(Mask extra=options;;extra=(extra-1)&options) {
        flags[required|extra]=1;
        if(!extra) break;
    }
}

void extend_root(const Graph& g,int target,int degree,bool pair,Counts& totals) {
    ++totals.bases;
    int n=g.n,remaining=target-n;
    Mask all=bit(n)-1, near=g.neighbors[0],far=all & ~(1u|near), allowed=all^1u,must=0;
    if(count(near)!=degree || remaining<1) throw std::runtime_error("invalid rooted core");
    // If the far set contains a nonedge, put its two endpoints last. In the
    // last core the penultimate vertex has its own canonical-label color.
    if(pair && remaining==1) {
        if(!(far&bit(1))) throw std::runtime_error("lost marked endpoint");
        allowed &= ~bit(1);
    }
    if(!pair) must |= far;
    for(int v=0;v<n;++v) {
        int d=count(g.neighbors[v]);
        int possible=remaining-(pair && remaining==1 && v==1);
        if(d>degree || d+possible<5) {++totals.impossible;return;}
        if(d==degree) allowed &= ~bit(v);
        if(d+possible==5 && possible==remaining) must |= bit(v);
    }
    // In a vertex-critical graph, two nonadjacent vertices cannot have
    // nested neighborhoods: a coloring without the dominated one extends.
    for(int a=0;a<n;++a) for(int b=0;b<n;++b) {
        if(a==b || (g.neighbors[a]&bit(b)) || (g.neighbors[a]&~g.neighbors[b])) continue;
        if(count(g.neighbors[a])==degree) {++totals.impossible;return;}
        if(remaining==1) {must |= bit(a);allowed &= ~bit(b);}
    }
    // Minimize edges among the minimum-order counterexamples of alpha <= 3.
    // At order 15 every five-coloring must consist of five independent triples.
    // An edge without a common nonneighbor can be deleted: no new triple or
    // independent four-set containing both of its ends can be created.
    if(target==15 && remaining==1) {
        for(int a=0;a<n;++a) for(Mask ns=g.neighbors[a];ns;ns &= ns-1) {
            int b=first(ns);
            if(!(all & ~(g.neighbors[a]|g.neighbors[b]))) allowed &= ~(bit(a)|bit(b));
        }
    }
    if(must & ~allowed) {++totals.impossible;return;}
    int max_near=degree;
    if(!pair || remaining>2)
        for(Mask s=far;s;s &= s-1) max_near=std::min(max_near,count(near&g.neighbors[first(s)]));
    if(pair && remaining==1) max_near=count(near&g.neighbors[1]);
    Matrix upper=g.neighbors;
    for(int t=n;t<target;++t) {
        Mask possible=(bit(t)-1)^1u;
        for(int v=1;v<n;++v) if(count(g.neighbors[v])==degree) possible &= ~bit(v);
        if(pair && t==target-1) possible &= ~bit(remaining==1?1:target-2);
        if(remaining==1) possible &= allowed;
        upper=add_vertex(upper,t,possible);
    }
    if(SmallColoring(upper,target).find()) {++totals.upper_color;return;}
    std::vector<unsigned char> independent_pair(all+1),independent_triple(all+1),blocked(all+1);
    // A six-clique missing at most one edge cannot occur in a vertex-critical
    // counterexample. Its four other vertices form a clique separator or
    // an outside path replaces the missing edge.
    for(Mask m=1;m<=all;++m) {
        int v=first(m);Mask rest=m&(m-1), absent=rest&~g.neighbors[v];
        independent_pair[m]=independent_pair[rest] || absent;
        independent_triple[m]=independent_triple[rest] || independent_pair[absent];
        int size=count(m);
        if(size!=5 && size!=6) continue;
        int lost=0;
        for(Mask vs=m;vs && lost<=2;vs &= vs-1) lost+=count(m&~g.neighbors[first(vs)])-1;
        if(lost>2) continue;
        if(size==6) {++totals.impossible;return;}
        if(lost==2) supersets(blocked,m,allowed);
        else for(Mask vs=m;vs;vs &= vs-1) supersets(blocked,m^bit(first(vs)),allowed);
    }
    const Mask options=allowed ^ must;
    for(Mask extra=0;;extra=(extra-options)&options) {
        Mask ns=extra|must;
        bool final_ok=true;
        if(remaining==1 && !blocked[ns]) {
            for(Mask vs=all^ns;vs && final_ok;vs &= vs-1) {
                Mask old=g.neighbors[first(vs)];
                final_ok=bool(ns&~old) && bool(old&~ns);
            }
            if(target==15) for(Mask vs=ns;vs && final_ok;vs &= vs-1) {
                int v=first(vs);
                final_ok=bool(all & ~(g.neighbors[v]|ns|bit(v)));
            }
        }
        if(final_ok && !blocked[ns] && !independent_triple[all^ns] &&
           count(ns)<=degree && count(ns)+remaining-1-(pair && remaining==2)>=5 &&
           count(ns&near)<=max_near) {
            Matrix adj=add_vertex(g.neighbors,n,ns);
            ++totals.admissible;
            bool closed=false;
            if(remaining==1) {
                SmallColoring coloring(adj,n+1);
                if(coloring.find()) {
                    Mask safe=allowed & ~coloring.class_of(n);
                    for(Mask z=safe;;z=(z-1)&safe) {
                        blocked[z]=1;
                        if(!z) break;
                    }
                    ++totals.colors;closed=true;
                }
            }
            if(!closed) {
                auto proof=checked_proof(adj,n+1);
                if(proof=="?") {
                    std::cout << graph6(adj,n+1) << '\n';
                    ++totals.output;
                } else {
                    Graph full(graph6(adj,n+1));
                    Mask support=incident_support(full,proof);
                    if(support & ~ns) throw std::runtime_error("nonedge in certificate support");
                    supersets(blocked,support,allowed);
                    ++totals.paths;
                }
            }
        }
        if(extra==options) break;
    }
}

int main(int argc,char** argv) {
    if(argc!=4) throw std::runtime_error("supply target order, maximum degree and pair or clique");
    int target=std::stoi(argv[1]),degree=std::stoi(argv[2]);
    std::string family=argv[3];
    if((target!=14 && target!=15) || degree<6 || degree>9 || (family!="pair" && family!="clique"))
        throw std::runtime_error("unsupported rooted family");
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Counts c;std::string row;
    while(std::getline(std::cin,row)) extend_root(Graph(row),target,degree,family=="pair",c);
    if(std::cin.bad() || !std::cout || c.admissible!=c.paths+c.colors+c.output)
        throw std::runtime_error("unaccounted candidate");
    std::cerr<<"bases="<<c.bases<<" impossible="<<c.impossible<<" upper-colorings="<<c.upper_color
             <<" tested="<<c.admissible<<" paths="<<c.paths<<" final-colorings="<<c.colors
             <<" remaining="<<c.output<<'\n';
}
