// A piece is an edge-deleted k-chromatic graph. Every (k-1)-coloring
// gives its two terminals the same color. Identify one pair of terminals
// of two pieces, add an edge between the other pair, then identify further
// pairs across the pieces. All proper quotients still require k colors.
#define HAJOS_MAX_VERTICES 62
#include "critical_search_graph.hpp"
#include <set>

struct Joined {State graph;Mask left,right;};
State edge_core(State g,int k) {
    auto edges=pairs(g,true);std::shuffle(edges.begin(),edges.end(),rng);
    for(auto [a,b]:edges){cut(g,a,b);if(SmallColoring(g.a,g.n,k-1).find())join_edge(g,a,b);}
    std::vector<int> labels(g.n,-1);int n=0;
    for(int i=0;i<g.n;++i)if(g.a[i])labels[i]=n++;
    return project(g,labels,n);
}
State terminals_first(const State& g,int a,int b) {
    std::vector<int> map(g.n);int n=2;
    for(int i=0;i<g.n;++i)map[i]=i==a?0:(i==b?1:n++);
    return project(g,map,g.n);
}
Joined combine(const State& a,const State& b) {
    Joined out{a,bit(a.n)-2,0};out.graph.n=a.n+b.n-1;
    auto map=[&](int v){return v?a.n+v-1:0;};
    for(auto [u,v]:pairs(b,true))join_edge(out.graph,map(u),map(v));
    join_edge(out.graph,1,map(1));
    out.right=(bit(out.graph.n)-1)^(bit(a.n)-1);
    return out;
}
Mask project_side(Mask mask,int i,int j) {
    int lo=std::min(i,j),hi=std::max(i,j);
    mask&=~(bit(lo)|bit(hi));
    return (mask&(bit(hi)-1))|((mask&~(bit(hi)-1))>>1);
}
std::vector<Edge> possible(const Joined& j,const Model& m,int k) {
    Mask branches=0;for(int i=0;i<k;++i)branches|=bit(m.proof[i]-'A');
    Matrix common{};
    for(const auto& path:m.routes) {
        Mask used=0;for(int v:path)used|=bit(v);
        for(int v:path)common[v]|=used;
    }
    std::vector<Edge> out;
    for(Mask l=m.vertices&j.left;l;l&=l-1) {
        int u=first(l);Mask disallow=common[u];
        if(branches&bit(u))disallow&=~branches;
        for(Mask r=m.vertices&j.right&~disallow&~j.graph.a[u];r;r&=r-1)out.emplace_back(u,first(r));
    }
    return out;
}
bool has_clique(const Matrix& a,Mask possible,int n) {
    if(!n)return true;
    while(count(possible)>=n) {
        int v=first(possible);possible^=bit(v);
        if(has_clique(a,possible&a[v],n-1))return true;
    }
    return false;
}
class Interleaving {
    int k,per_root;
    bool all_folds;
    std::vector<State> pieces;
    std::set<std::string> seen;
    std::set<std::string> known_pieces;
    size_t tested=0,depth=0,starts=0,leaves=0;
    bool check(const State& g) {
        if(SmallColoring(g.a,g.n,k-1).find())throw std::runtime_error("chromatic invariant failed");
        std::cout<<graph6(g.a,g.n)<<std::endl;return false;
    }
    bool explore(const Joined& j,int level,int& budget) {
        if(j.graph.n<=13||!budget)return true;
        if(!seen.insert(graph6(j.graph.a,j.graph.n)+":"+std::to_string(j.left)+":"+std::to_string(j.right)).second)return true;
        --budget;++tested;depth=std::max(depth,size_t(level));
        auto model=decode_model(j.graph,k,checked_proof(j.graph.a,j.graph.n,k,true));
        if(model.proof=="?")return check(j.graph);
        auto choices=possible(j,model,k);
        if(all_folds) {
            choices.erase(std::remove_if(choices.begin(),choices.end(),[&](const Edge& e){
                // The merged vertex would complete a clique which survives
                // every further legal identification.
                return e.first>=e.second||has_clique(j.graph.a,j.graph.a[e.first]|j.graph.a[e.second],k-2);
            }),choices.end());
        }
        if(choices.empty())++leaves;
        std::shuffle(choices.begin(),choices.end(),rng);
        // A bounded depth-first search. The budget applies to the current
        // pair of pieces; no exhaustive conclusion is inferred from a cutoff.
        for(auto [u,v]:choices) {
            Joined next{identify(j.graph,u,v),project_side(j.left,u,v),project_side(j.right,u,v)};
            if(all_folds)next.left=next.right=bit(next.graph.n)-1;
            if(!explore(next,level+1,budget))return false;
            if(!budget)break;
        }
        return true;
    }
public:
    Interleaving(int k,int budget,bool unrestricted):k(k),per_root(budget),all_folds(unrestricted){}
    void save_terminals(const State& g,int u,int v) {
        if(all_folds&&has_clique(g.a,bit(g.n)-1,k-1))return;
        for(auto ends:{Edge{u,v},Edge{v,u}}) {
            auto piece=terminals_first(g,ends.first,ends.second);
            if(known_pieces.insert(graph6(piece.a,piece.n)).second)pieces.push_back(piece);
        }
    }
    bool seed(const State& input) {
        SmallColoring witness(input.a,input.n,k-1);
        if(witness.find()) {
            if(checked_proof(input.a,input.n,k,true)!="?")return true;
            for(auto [u,v]:pairs(input,false)) {
                if(witness.class_of(u)&bit(v)) {
                    State with=input;join_edge(with,u,v);
                    if(SmallColoring(with.a,with.n,k-1).find())continue;
                    if(checked_proof(with.a,with.n,k,true)=="?")return check(with);
                    if(all_folds) {
                        State numbered=terminals_first(with,u,v);
                        for(int i=0;i<2;++i){auto small=edge_core(numbered,k);cut(small,0,1);save_terminals(small,0,1);}
                    }else save_terminals(input,u,v);
                }else if(input.n>14) {
                    State folded=identify(input,u,v);
                    if(!SmallColoring(folded.a,folded.n,k-1).find()&&
                       checked_proof(folded.a,folded.n,k,true)=="?")return check(folded);
                }
            }
            return true;
        }
        for(int repeat=0;repeat<3;++repeat) {
            State root=edge_core(input,k);
            auto model=decode_model(root,k,checked_proof(root.a,root.n,k,true));
            if(model.proof=="?")return check(root);
            for(auto [u,v]:model.used) {
                cut(root,u,v);
                if(checked_proof(root.a,root.n,k,true)=="?") {
                    save_terminals(root,u,v);
                }
                join_edge(root,u,v);
            }
        }
        return true;
    }
    bool run(int trials) {
        if(pieces.empty()){std::cerr<<"no admissible equality pieces\n";return true;}
        std::cerr<<"equality pieces="<<pieces.size()<<'\n';
        for(int i=0;i<trials;++i) {
            State a=pieces[draw(pieces.size())];const State& b=pieces[draw(pieces.size())];
            if(all_folds&&draw(3)) {
                const State& c=pieces[draw(pieces.size())];
                if(a.n+c.n+b.n-2>max_vertices)continue;
                // Chain two equality gadgets. Their unshared terminals are
                // equal in every coloring using k-1 colors.
                Joined chain=combine(a,c);int target=a.n;
                cut(chain.graph,1,target);a=terminals_first(chain.graph,1,target);
            }
            if(a.n+b.n-1>max_vertices)continue;
            int budget=per_root;seen.clear();++starts;
            Joined root=combine(a,b);
            if(all_folds) {
                if(has_clique(root.graph.a,bit(root.graph.n)-1,k-1))continue;
                root.left=root.right=bit(root.graph.n)-1;
            }
            if(!explore(root,0,budget))return false;
            if(starts%250==0)std::cerr<<"joins="<<starts<<" graphs="<<tested<<" deepest="<<depth<<" closed="<<leaves<<'\n';
        }
        std::cerr<<"finished joins="<<starts<<" graphs="<<tested<<" deepest="<<depth<<'\n';return true;
    }
};
int main(int argc,char** argv) {
    if(argc!=5&&argc!=6)throw std::runtime_error("supply k, joins, graphs per join, seed, optional all");
    int k=std::stoi(argv[1]);if(k!=5&&k!=6)throw std::runtime_error("invalid threshold");
    if(argc==6&&std::string(argv[5])!="all")throw std::runtime_error("unknown fold mode");
    rng.seed(std::stoull(argv[4]));Interleaving search(k,std::stoi(argv[3]),argc==6);
    std::string line;while(std::getline(std::cin,line))if(!search.seed(from_record(line)))return 3;
    return search.run(std::stoi(argv[2]))?0:3;
}
