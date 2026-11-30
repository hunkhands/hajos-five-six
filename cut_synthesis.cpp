// Synthesize one or both actual sides of a prescribed four-vertex cut.
// The color profiles required on opposite sides are disjoint. In the full
// mode, any reported graph must also pass a direct whole-graph search.
#define SYNTHESIS_LIBRARY
#include "twin_synthesis.cpp"

using Four=std::array<int,4>;
struct CutSide {
    std::vector<int> vertices{0,1,2,3};
    std::vector<Four> forbidden;
    std::array<std::vector<int>,5> groups;
};
class CutSearch: public Synthesis {
    std::array<CutSide,2> halves;
    int boundary,first_side,target=6;
    uint64_t rooted_count=0,connectivity_cuts=0;
    static constexpr std::array<int,3> matching={33,18,12};
    void exclude(const Model& model,const std::vector<int>& vertices) {
        std::vector<int> support;
        for(auto [a,b]:model.used) {int id=ids[vertices[a]][vertices[b]];if(id) support.push_back(-id);}
        strengthen(support);
    }
    State local_graph(const State& g,const CutSide& s) {
        State part;part.n=s.vertices.size();
        for(int v=0;v<part.n;++v) for(int u=0;u<v;++u)
            if(g.a[s.vertices[u]]&bit(s.vertices[v])) join_edge(part,u,v);
        return part;
    }
    bool relative_connectivity(const State& g,const CutSide& s) {
        auto full=g;for(auto [a,b]:terminal_pairs) join_edge(full,a,b);
        for(int i=0;i<g.n;++i) for(int j=i+1;j<g.n;++j) for(int k=j+1;k<g.n;++k) {
            Mask remaining=(bit(g.n)-1)^bit(i)^bit(j)^bit(k);
            Mask reached=remaining&15,front=reached;
            while(front) {
                Mask ns=0;for(Mask a=front;a;a &= a-1) ns|=full.a[first(a)];
                front=ns&remaining&~reached;reached|=front;
            }
            if(reached==remaining) continue;
            std::vector<int> cut;
            for(Mask a=reached;a;a &= a-1) for(Mask b=remaining^reached;b;b &= b-1) {
                int id=ids[s.vertices[first(a)]][s.vertices[first(b)]];if(id) cut.push_back(id);
            }
            strengthen(cut);++connectivity_cuts;return false;
        }
        return true;
    }
    bool check_side(const State& selected,int which,int turn) {
        auto& side=halves[which];auto g=local_graph(selected,side);bool rejected=false;
        for(const auto& p:side.forbidden) {
            SmallColoring check(g.a,g.n,target-1);
            if(check.precolored(p)) {add_scoped_colors(g,check,side.vertices,4,target-1);rejected=true;}
        }
        if(which==1 || target==5) {
            std::string record=graph6(g.a,g.n);Graph graph(record);
            auto proof=Finder(graph,4).rooted(15);
            if(proof!="?") {
                hajos_verify::verify(g.n,4,record,proof);exclude(decode_model(g,4,proof),side.vertices);
                ++rooted_count;rejected=true;
            }
        }
        for(int j=0;j<3;++j) {
            auto h=g;int extra=matching[(j+turn)%3];
            for(int e=0;e<6;++e) if(extra&(1<<e)) join_edge(h,terminal_pairs[e].first,terminal_pairs[e].second);
            auto model=decode_model(h,target,checked_proof(h.a,h.n,target,!rejected));
            if(model.proof!="?") {exclude(model,side.vertices);++models;rejected=true;break;}
        }
        if((!rejected || turn%8==0) && !relative_connectivity(g,side)) rejected=true;
        return rejected;
    }
public:
    CutSearch(const std::string& shape,const std::array<std::string,2>& counts,int copies,bool single):first_side(single?1:0) {
        Four p_left{},p_right{0,1,2,3};unsigned right_allowed,left_allowed=0;
        if(shape=="path") {boundary=13;p_left={0,1,0,2};right_allowed=(1u<<14)|(1u<<6);}
        else if(shape=="star") {boundary=7;p_left={0,1,1,2};right_allowed=(1u<<14)|(1u<<9);}
        else if(shape=="independent") {boundary=0;p_left={0,1,0,2};right_allowed=(1u<<14)|(1u<<13);}
        else if(shape=="parity5") {
            target=5;boundary=0;p_left={0,1,2,3};p_right={0,0,0,0};
            left_allowed=16712;right_allowed=15505;
        } else if(shape=="diamond5") {
            target=5;boundary=0;p_left={0,1,2,3};p_right={0,1,1,2};
            left_allowed=24576;right_allowed=7168;
        } else if(shape=="tripod5") {
            target=5;boundary=0;p_left={0,0,1,2};
            left_allowed=624;right_allowed=32142;
        }
        else throw std::runtime_error("unknown cut shape");
        if(!left_allowed)left_allowed=32767^right_allowed;
        if(left_allowed&right_allowed)throw std::runtime_error("overlapping prescribed palettes");
        std::array<Four,2> planted_root{p_left,p_right};
        int index=0;
        for(int b=0;b<=1;++b) for(int c=0;c<=std::max(0,b)+1;++c) for(int d=0;d<=std::max(b,c)+1;++d) {
            Four p{0,b,c,d};bool proper=true;
            for(int e=0;e<6;++e) if((boundary&(1<<e)) && p[terminal_pairs[e].first]==p[terminal_pairs[e].second]) proper=false;
            if(proper&&!(left_allowed&(1u<<index)))halves[0].forbidden.push_back(p);
            if(proper&&!(right_allowed&(1u<<index)))halves[1].forbidden.push_back(p);
            ++index;
        }
        if(index!=15) throw std::runtime_error("bad partition count");
        int next=4;
        for(int w=first_side;w<2;++w) {
            if(counts[w].size()!=5) throw std::runtime_error("five class-size digits required on each side");
            if(target==5 && counts[w][4]!='0')throw std::runtime_error("four-color search has four classes");
            for(int c=0;c<5;++c) {
                if(counts[w][c]<'0' || counts[w][c]>'9') throw std::runtime_error("invalid size");
                for(int j=0;j<counts[w][c]-'0';++j) {
                    if(next>=max_vertices) throw std::runtime_error("graph too large");
                    halves[w].groups[c].push_back(next);halves[w].vertices.push_back(next++);
                }
            }
        }
        fixed.n=next;
        for(int e=0;e<6;++e) if(boundary&(1<<e)) join_edge(fixed,terminal_pairs[e].first,terminal_pairs[e].second);
        host=fixed;
        for(int w=first_side;w<2;++w) {
            auto& h=halves[w];std::vector<int> labels(next,-1);
            for(int r=0;r<4;++r) labels[r]=planted_root[w][r];
            for(int c=0;c<5;++c) for(int v:h.groups[c]) labels[v]=c;
            for(int v:h.vertices) if(v>=4) for(int u:h.vertices) if(u<v && labels[u]!=labels[v]) {
                ids[u][v]=ids[v][u]=variables.size();variables.emplace_back(u,v);join_edge(host,u,v);
            }
        }
        last_var=variables.size()-1;
        for(int v=4;v<next;++v) {
            std::vector<int> ns;for(int u=0;u<next;++u) if(ids[u][v]) ns.push_back(ids[u][v]);
            at_least(ns,target-1);
        }
        for(int v=0;v<4;++v) {
            std::vector<int> all;
            for(int w=first_side;w<2;++w) {
                std::vector<int> ns;for(int u:halves[w].vertices) if(ids[u][v]) ns.push_back(ids[u][v]);
                int need=1;
                if(w==1 && ((shape=="star" && v!=0) || (shape=="path" && v>=2))) need=2;
                if(target==5&&w==0)need=2;
                if(shape=="parity5")need=3;
                at_least(ns,need);all.insert(all.end(),ns.begin(),ns.end());
            }
            if(!single) at_least(all,target-1-count(fixed.a[v]));
        }
        exclude_cliques(0,bit(next)-1,target-1);
        for(auto& side:halves) for(auto& group:side.groups)
            for(size_t j=1;j<group.size();++j) order_rows(group[j-1],group[j]);
        for(int trial=0;trial<std::max(1,copies);++trial) {
            std::vector<int> order(next);std::iota(order.begin(),order.end(),0);
            if(trial) for(auto& side:halves) for(auto& group:side.groups) {
                auto perm=group;std::shuffle(perm.begin(),perm.end(),rng);
                for(size_t j=0;j<group.size();++j) order[group[j]]=perm[j];
            }
            std::vector<int> motion(variables.size());
            for(size_t j=1;j<variables.size();++j) {
                auto [u,v]=variables[j];motion[j]=ids[order[u]][order[v]];
                if(!motion[j]) throw std::runtime_error("incorrect cut symmetry");
            }
            actions.push_back(std::move(motion));
        }
    }
    int run_cut(int limit) {
        for(int t=1;t<=limit;++t) {
            int result=solver.solve();
            if(result==20) {std::cerr<<"exhausted after "<<t<<" iterations\n";return 0;}
            if(result!=10) throw std::runtime_error("solver interrupted");
            auto g=fixed;
            for(size_t i=1;i<variables.size();++i) if(solver.val(i)>0) join_edge(g,variables[i].first,variables[i].second);
            bool bad=false;for(int w=first_side;w<2;++w) if(check_side(g,w,t)) bad=true;
            if(!bad && !first_side) {
                if(SmallColoring(g.a,g.n,target-1).find()) throw std::runtime_error("incompatible profiles admitted a global coloring");
                auto model=decode_model(g,target,checked_proof(g.a,g.n,target,true));
                if(model.proof!="?") {
                    std::vector<int> labels(g.n);std::iota(labels.begin(),labels.end(),0);exclude(model,labels);++models;bad=true;
                }
            }
            if(!bad) {
                std::cout<<graph6(g.a,g.n)<<std::endl;
                std::cerr<<(first_side?"rooted piece":"full candidate")<<" at iteration "<<t<<'\n';return 3;
            }
            if(t%1000==0) std::cerr<<"iterations="<<t<<" forbidden colors="<<colors<<" rooted="<<rooted_count
                <<" filled subdivisions="<<models<<" small cuts="<<connectivity_cuts<<'\n';
        }
        std::cerr<<"iteration limit\n";return 1;
    }
};
int main(int argc,char** argv) {
    if(argc!=8) throw std::runtime_error("supply single or both, shape, two interior palettes, symmetries, seed and limit");
    std::string mode=argv[1];if(mode!="both" && mode!="single") throw std::runtime_error("unknown mode");
    rng.seed(std::stoull(argv[6]));
    return CutSearch(argv[2],{argv[3],argv[4]},std::stoi(argv[5]),mode=="single").run_cut(std::stoi(argv[7]));
}
