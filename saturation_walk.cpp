// Keep the forbidden subdivision absent while attacking the remaining
// proper colorings. Every positive subdivision is checked before removing
// an edge from it. A reported counterexample is rechecked exhaustively.
#include "critical_search_graph.hpp"
#include <cmath>

class ColorSample {
    const State& g;int limit,quota;std::array<Mask,5> classes{};
    void visit(Mask left,int used) {
        if(counted>=quota)return;
        if(!left) {
            ++counted;
            for(auto s:classes)for(Mask a=s;a;a&=a-1)for(Mask b=a&(a-1);b;b&=b-1)
                ++equal[first(a)][first(b)];
            return;
        }
        int best=-1,score=-1,candidates=0;
        for(Mask s=left;s;s&=s-1) {
            int v=first(s),allowed=0;
            for(int c=0;c<std::min(limit,used+1);++c)if(!(g.a[v]&classes[c]))allowed|=1<<c;
            if(!allowed)return;
            int rank=64*(limit-count(allowed))+count(g.a[v]&left);
            if(rank>score){score=rank;best=v;candidates=allowed;}
        }
        for(int s=candidates;s&&counted<quota;s&=s-1) {
            int c=first(s);classes[c]|=bit(best);
            visit(left^bit(best),std::max(used,c+1));classes[c]^=bit(best);
        }
    }
public:
    int counted=0;std::array<std::array<int,max_vertices>,max_vertices> equal{};
    ColorSample(const State& g,int colors,int max_samples):g(g),limit(colors),quota(max_samples) {
        visit(bit(g.n)-1,0);
    }
};
bool clique_on(const State& g,Mask choices,int left) {
    if(!left)return true;
    while(count(choices)>=left) {
        int v=first(choices);choices^=bit(v);
        if(clique_on(g,choices&g.a[v],left-1))return true;
    }
    return false;
}
int measure(const State& g,const ColorSample& c,int k) {
    int value=0;
    for(int v=0;v<g.n;++v){int d=count(g.a[v]);value+=2*d-8*std::max(0,k-1-d);}
    return value-int(24*std::log2(1+c.counted));
}
State kuratowski_seed(int n,int subdivisions) {
    State seed;seed.n=n;
    if(subdivisions<0)return seed;
    int split=0;
    for(int a=0;a<3;++a)for(int b=3;b<6;++b) {
        if(split<subdivisions) {
            int via=6+split++;
            join_edge(seed,a,via);join_edge(seed,via,b);
        } else join_edge(seed,a,b);
    }
    return seed;
}
std::vector<Edge> removable(const State& g,const State& seed) {
    auto edges=pairs(g,true);
    edges.erase(std::remove_if(edges.begin(),edges.end(),[&](Edge e){
        return bool(seed.a[e.first]&bit(e.second));
    }),edges.end());
    return edges;
}
State start_graph(int n,int k,const State& seed,bool protect) {
    State g=seed;
    if(!protect)for(int i=0;i<n;++i)join_edge(g,i,(i+1)%n);
    auto absent=pairs(g,false);std::shuffle(absent.begin(),absent.end(),rng);
    for(auto [a,b]:absent)if(count(g.a[a])<k-2&&count(g.a[b])<k-2)join_edge(g,a,b);
    return g;
}
int main(int argc,char** argv) {
    if(argc!=5&&argc!=6)throw std::runtime_error("supply threshold, order, seed, iterations and optionally the number of K3,3 edges to subdivide");
    int k=std::stoi(argv[1]),n=std::stoi(argv[2]),steps=std::stoi(argv[4]);
    if((k!=5&&k!=6)||n<14||n>max_vertices)throw std::runtime_error("unsupported threshold or order");
    int subdivisions=argc==6?std::stoi(argv[5]):-1;
    if(subdivisions < -1 || subdivisions>std::min(n-6,9))throw std::runtime_error("invalid protected subdivision");
    bool protect=subdivisions>=0;
    State seed=kuratowski_seed(n,subdivisions);
    rng.seed(std::stoull(argv[3]));State current=start_graph(n,k,seed,protect),best=current;
    int best_score=-100000,candidate_models=0,best_colors=100000;
    for(int i=0;i<steps;++i) {
        if(i && i%170==0) {
            current=draw(3)?(protect?best:shuffle_labels(best)):start_graph(n,k,seed,protect);
            auto edges=removable(current,seed);std::shuffle(edges.begin(),edges.end(),rng);
            for(int j=0;j<std::min(3,int(edges.size()));++j)cut(current,edges[j].first,edges[j].second);
        }
        ColorSample sample(current,k-1,512);int old=measure(current,sample,k);
        if(!sample.counted) {
            if(SmallColoring(current.a,n,k-1).find()||checked_proof(current.a,n,k,true)!="?")
                throw std::runtime_error("inconsistent final check");
            std::cout<<graph6(current.a,n)<<std::endl;return 3;
        }
        if(old>best_score) {best_score=old;best=current;}
        if(sample.counted<best_colors) {
            best_colors=sample.counted;std::cerr<<"at="<<i<<" color partitions (capped at 512)="<<best_colors
                <<" edges="<<pairs(current,true).size()<<" graph="<<graph6(current.a,n)<<'\n';
        }
        std::vector<std::pair<int,Edge>> proposals;
        for(auto [a,b]:pairs(current,false)) {
            if(clique_on(current,current.a[a]&current.a[b],k-3))continue;
            int shortage=std::max(0,k-count(current.a[a]))+std::max(0,k-count(current.a[b]));
            int rank=sample.equal[a][b]*100/sample.counted+2*shortage+draw(38);
            proposals.push_back({rank,{a,b}});
        }
        if(proposals.empty()) {
            auto edges=removable(current,seed);
            if(!edges.empty()){auto [u,v]=edges[draw(edges.size())];cut(current,u,v);}
            continue;
        }
        std::sort(proposals.begin(),proposals.end(),std::greater<>());
        Edge added=proposals[draw(std::min(4,int(proposals.size())))].second;
        State trial=current;join_edge(trial,added.first,added.second);
        bool free=false;
        for(int repairs=0;repairs<6;++repairs) {
            auto model=decode_model(trial,k,checked_proof(trial.a,n,k,true));
            if(model.proof=="?"){free=true;break;}
            ++candidate_models;std::shuffle(model.used.begin(),model.used.end(),rng);
            int score=-100000,examined=0;Edge remove{-1,-1};
            for(auto e:model.used)if(e!=added&&!(seed.a[e.first]&bit(e.second))) {
                cut(trial,e.first,e.second);ColorSample check(trial,k-1,48);
                int value=measure(trial,check,k)+draw(12);
                join_edge(trial,e.first,e.second);
                if(value>score){score=value;remove=e;}
                if(++examined==4)break;
            }
            if(remove.first<0)break;
            cut(trial,remove.first,remove.second);
        }
        if(free) {
            ColorSample next(trial,k-1,512);int score=measure(trial,next,k);
            if(!next.counted || score>=old || draw(100)<(old-score<=8?32:5))current=trial;
        }
        if((i+1)%1000==0)std::cerr<<"steps="<<i+1<<" models="<<candidate_models<<" best partitions="<<best_colors<<'\n';
    }
}
