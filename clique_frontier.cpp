// Exact finite-state search for an arbitrarily long sequence of cliques.
// At most four vertices stay active across each boundary. Each vertex can be
// omitted from intermediate cliques while its interval remains active.
#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <iostream>
#include <map>
#include <numeric>
#include <set>
#include <stdexcept>
#include <tuple>
#include <vector>

using U=uint64_t;
using Labels=std::vector<int>;
using Edges=std::vector<std::pair<int,int>>;
using Graph=std::array<int,8>;
U unit(int i) {return U(1)<<i;}
int first(U x) {return __builtin_ctzll(x);}
int size(U x) {return __builtin_popcountll(x);}
void edge(Graph& g,int a,int b) {g[a]|=1<<b;g[b]|=1<<a;}
Edges pairs(const Labels& v) {
    Edges es;for(size_t i=0;i<v.size();++i) for(size_t j=i+1;j<v.size();++j) es.emplace_back(v[i],v[j]);return es;
}
std::array<std::vector<Labels>,9> parts;
void partitions(Labels& a,int n,int used) {
    if(int(a.size())==n) {parts[n].push_back(a);return;}
    for(int c=0;c<std::min(5,used+1);++c) {a.push_back(c);partitions(a,n,std::max(used,c+1));a.pop_back();}
}
int restrict_colors(const Labels& p,const Labels& vs) {
    std::array<int,5> names{-1,-1,-1,-1,-1};Labels normalized;int used=0;
    for(int v:vs) {int c=p[v];if(names[c]<0) names[c]=used++;normalized.push_back(names[c]);}
    const auto& db=parts[vs.size()];return std::find(db.begin(),db.end(),normalized)-db.begin();
}
Graph filled(Graph g,const Edges& es,int mask) {
    for(int i=0;i<int(es.size());++i) if(mask&(1<<i)) edge(g,es[i].first,es[i].second);
    return g;
}
void paths(const Graph& g,int v,int target,int free,int used,std::vector<int>& out) {
    if(g[v]&(1<<target)) {out.push_back(used);return;}
    for(int m=g[v]&free;m;m &= m-1) {
        int w=first(m);paths(g,w,target,free&~g[v],used|(1<<w),out);
    }
}
U routing(const Graph& g,const Labels& roots,const Edges& es,int n) {
    int free=(1<<n)-1;for(int v:roots) free &= ~(1<<v);
    // Each packing state records the occupied interior and the supplied edges.
    std::array<U,256> states{};states[0]=1;
    for(int i=0;i<int(es.size());++i) {
        std::vector<int> choices;paths(g,es[i].first,es[i].second,free,0,choices);
        auto next=states;
        for(int used=0;used<(1<<n);++used) if(states[used]) for(int m:choices)
            if(!(used&m)) next[used|m]|=states[used]<<(1<<i);
        states=next;
    }
    U out=0;for(U choices:states) out|=choices;return out;
}
struct State {
    unsigned color=0;U route=1,danger=0;
    auto key() const {return std::make_tuple(color,route,danger);}
};
struct Move {
    int s,t,n,keep;Graph graph;
    std::array<unsigned,15> colors{};
    std::array<U,64> routes{},past_routes{},local_cliques{};
    Move(int s,int t,int keep,int n,const Graph& g):s(s),t(t),n(n),keep(keep),graph(g) {
        if(n>6) throw std::runtime_error("local graph has more than six vertices");
        Labels old(s),fresh;std::iota(old.begin(),old.end(),0);
        for(int i=0;i<s+t-size(keep);++i) if((keep&(1<<i)) || i>=s) fresh.push_back(i);
        auto old_edges=pairs(old),new_edges=pairs(fresh);
        for(const auto& p:parts[n]) {
            bool ok=true;
            for(int v=0;v<n && ok;++v) for(int m=g[v]&((1<<v)-1);m;m &= m-1)
                if(p[first(m)]==p[v]) {ok=false;break;}
            if(ok) colors[restrict_colors(p,old)] |= 1u<<restrict_colors(p,fresh);
        }
        for(int x=0;x<(1<<old_edges.size());++x) {
            auto h=filled(g,old_edges,x);routes[x]=routing(h,fresh,new_edges,n);
            if(n==6) for(int f=0;f<(1<<new_edges.size());++f) {
                auto joined=filled(h,new_edges,f);bool complete=true;
                for(int v=0;v<6;++v) if(size(joined[v])!=5) complete=false;
                if(complete) local_cliques[f]|=unit(x);
            }
        }
        for(int f=0;f<(1<<new_edges.size());++f) past_routes[f]=routing(filled(g,new_edges,f),old,old_edges,n);
    }
    State apply(const State& a) const {
        State b;
        for(unsigned m=a.color;m;m &= m-1) b.color|=colors[first(m)];
        for(U r=a.route;r;r &= r-1) b.route|=routes[first(r)];
        for(int f=0;f<(1<<(t*(t-1)/2));++f)
            if((a.route&local_cliques[f]) || (a.danger&past_routes[f])) b.danger|=unit(f);
        return b;
    }
};
struct Motion {std::array<int,15> patterns{};std::array<int,64> masks{};};
std::array<std::vector<Motion>,5> motions;
std::array<std::vector<Move>,5> moves;
std::array<std::vector<State>,5> bases;
U remap(U f,const int* table) {
    U out=0;for(;f;f &= f-1) out|=unit(table[first(f)]);return out;
}
State canonical(int s,State a) {
    State best=a;
    for(const auto& m:motions[s]) {
        State b{unsigned(remap(a.color,m.patterns.data())),remap(a.route,m.masks.data()),remap(a.danger,m.masks.data())};
        if(b.key()<best.key()) best=b;
    }
    return best;
}
bool dominates(const State& a,const State& b) {
    return !(a.color&~b.color) && !(a.route&~b.route) && !(a.danger&~b.danger);
}
void setup(bool general) {
    for(int s=0;s<=6;++s) {Labels a;partitions(a,s,0);}
    for(int s=0;s<=4;++s) {
        Labels labels(s);std::iota(labels.begin(),labels.end(),0);auto es=pairs(labels);
        for(int f=0;f<(1<<es.size());++f) {
            auto g=filled({},es,f);State b;b.route=routing(g,labels,es,s);
            for(int j=0;j<int(parts[s].size());++j) {
                bool good=true;for(auto [a,c]:es) if((g[a]&(1<<c)) && parts[s][j][a]==parts[s][j][c]) good=false;
                if(good) b.color |= 1u<<j;
            }
            bases[s].push_back(b);
        }
        do {
            Motion m;
            for(int j=0;j<int(parts[s].size());++j) m.patterns[j]=restrict_colors(parts[s][j],labels);
            // labels sends new positions to old ones, as in restrict_colors.
            for(int f=0;f<(1<<es.size());++f) {
                auto g=filled({},es,f);
                for(int j=0;j<int(es.size());++j) if(g[labels[es[j].first]]&(1<<labels[es[j].second])) m.masks[f]|=1<<j;
            }
            motions[s].push_back(m);
        } while(std::next_permutation(labels.begin(),labels.end()));
        if(general) for(auto [a,b]:es) {
            Graph g{};edge(g,a,b);moves[s].emplace_back(s,s,(1<<s)-1,s,g);
        }
        for(int t=0;t<=4;++t) for(int keep=0;keep<(1<<s);++keep) {
            int overlap=size(keep),n=s+t-overlap;if(overlap>t || n>6) continue;
            if(general) {
                Edges between;
                for(int a=0;a<s;++a) if(!(keep&(1<<a))) for(int b=s;b<n;++b) between.emplace_back(a,b);
                for(int f=0;f<(1<<between.size());++f) {
                    auto g=filled({},between,f);moves[s].emplace_back(s,t,keep,n,g);
                    if(n==6) continue;
                    // A vertex found only in this bag has degree at most five.
                    // In a smallest counterexample it must see all five others.
                    for(int a=n;a<6;++a) for(int b=0;b<a;++b) edge(g,a,b);
                    moves[s].emplace_back(s,t,keep,6,g);
                }
                continue;
            }
            // Vertices entering or leaving their active interval now belong
            // to this clique. Continuing vertices may either belong or pass.
            for(int in=keep;;in=(in-1)&keep) {
                int clique=((1<<n)-1)^(keep^in);
                if(size(clique)<=5) {
                    Graph g{};
                    for(int a=0;a<n;++a) for(int b=0;b<a;++b) if((clique&(1<<a)) && (clique&(1<<b))) edge(g,a,b);
                    moves[s].emplace_back(s,t,keep,n,g);
                }
                if(!in) break;
            }
        }
    }
}
struct Node {int s;State p;int parent,move;};
int main(int argc,char** argv) {
    int limit=argc>1?std::stoi(argv[1]):1000000;
    bool general=argc>2 && std::string(argv[2])=="general";
    setup(general);std::vector<Node> nodes;std::deque<int> pending;
    std::array<std::set<std::tuple<unsigned,U,U>>,5> seen;
    auto insert=[&](int s,State p,int parent,int move) {
        p=canonical(s,p);
        if(!seen[s].insert(p.key()).second) return;
        pending.push_back(nodes.size());nodes.push_back({s,p,parent,move});
    };
    for(int s=0;s<=4;++s) for(auto b:bases[s]) insert(s,b,-1,-1);
    uint64_t applied=0,replaced=0,positive=0;
    while(!pending.empty()) {
        int id=pending.front();pending.pop_front();auto [s,p,parent,from]=nodes[id];
        for(int j=0;j<int(moves[s].size());++j) {
            const auto& op=moves[s][j];auto q=op.apply(p);++applied;
            if(q.danger&1) {++positive;continue;}
            if(!q.color) {
                std::cout<<"candidate after prefix "<<id<<" and move "<<j<<'\n';
                std::vector<int> history;for(int z=id;z>=0;z=nodes[z].parent) history.push_back(z);
                for(auto i=history.rbegin();i!=history.rend();++i) {
                    auto& h=nodes[*i];std::cout<<"state "<<*i<<" active "<<h.s<<" colors "<<h.p.color<<" route "<<h.p.route<<" danger "<<h.p.danger<<" move "<<h.move<<'\n';
                }
                return 3;
            }
            bool basic=false;for(const auto& b:bases[op.t]) if(dominates(b,q)) {basic=true;break;}
            if(basic) {++replaced;continue;}
            insert(op.t,q,id,j);
        }
        if(nodes.size()>size_t(limit)) {std::cerr<<"limit reached states="<<nodes.size()<<" processed="<<id+1<<'\n';return 1;}
        if(id && id%10000==0) std::cerr<<"processed="<<id<<" discovered="<<nodes.size()<<" transitions="<<applied<<'\n';
    }
    std::cerr<<"exhausted states="<<nodes.size()<<" transitions="<<applied<<" base reductions="<<replaced<<" certified transitions="<<positive<<'\n';
    for(int i=0;i<=4;++i) std::cerr<<"boundary "<<i<<" states "<<seen[i].size()<<'\n';
    return 0;
}
