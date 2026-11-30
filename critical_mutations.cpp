// Search directly among graphs of chromatic number at least six. Hajós and
// Ore compositions, nonedge identifications and checked edge exchanges
// retain this property. Every reported subdivision is independently checked.
#include "critical_search_graph.hpp"

State damaging_fold(const State& g,const Model& m) {
    std::vector<Edge> choices;
    for(auto [a,b]:pairs(g,false)) {
        if(!(m.vertices&bit(a)) || !(m.vertices&bit(b))) continue;
        // Two points on the same path can be shortcut after identification.
        // Two branch vertices still collide, even on their connecting path.
        bool both_branch=m.proof.substr(0,6).find(char('A'+a))!=std::string::npos &&
                         m.proof.substr(0,6).find(char('A'+b))!=std::string::npos;
        bool same=false;
        for(const auto& path:m.routes) if(std::find(path.begin(),path.end(),a)!=path.end() &&
                                         std::find(path.begin(),path.end(),b)!=path.end()) same=true;
        if(both_branch || !same) choices.emplace_back(a,b);
    }
    if(choices.empty()) choices=pairs(g,false);
    if(choices.empty()) return g;
    auto [a,b]=choices[draw(choices.size())];return identify(g,a,b);
}
State exchange(State g,int additions) {
    auto absent=pairs(g,false);std::shuffle(absent.begin(),absent.end(),rng);
    auto old=pairs(g,true);std::shuffle(old.begin(),old.end(),rng);
    auto model=read_model(g,false);
    if(model.proof!="?") {
        std::stable_partition(old.begin(),old.end(),[&](auto e){
            return std::find(model.used.begin(),model.used.end(),e)!=model.used.end();
        });
    }
    for(int i=0;i<std::min(additions,int(absent.size()));++i) {
        auto [a,b]=absent[i];join_edge(g,a,b);old.emplace_back(a,b);
    }
    return criticalize(g,std::move(old));
}
int main(int argc,char** argv) {
    if(argc!=4) throw std::runtime_error("supply seed pool, RNG seed and number of trials");
    rng.seed(std::stoull(argv[2]));int trials=std::stoi(argv[3]);
    std::ifstream data(argv[1]);if(!data) throw std::runtime_error("missing seed pool");
    std::vector<State> seeds;std::string row;
    while(std::getline(data,row)) seeds.push_back(from_record(row));
    if(seeds.empty()) throw std::runtime_error("empty seed pool");
    struct Entry {State graph;int score;};
    std::vector<Entry> archive;
    std::vector<int> best_at(max_vertices+1,-1);
    int six_checked=0,folds=0;
    for(int i=0;i<trials;++i) {
        State g=seeds[draw(seeds.size())];
        if(!archive.empty() && draw(100)<78) g=archive[draw(archive.size())].graph;
        if(draw(100)<47 || g.n<14) {
            const State& b=seeds[draw(seeds.size())];
            if(g.n+b.n-1<=max_vertices) {
                g=compose(g,b,draw(2));
                int steps=std::min(g.n-14,1+draw(6));
                for(int j=0;j<steps;++j) {
                    auto m=read_model(g,true);
                    if(m.proof=="?") {
                        if(SmallColoring(g.a,g.n).find()) throw std::runtime_error("composition lost criticality");
                        std::cout<<graph6(g.a,g.n)<<std::endl;return 3;
                    }
                    g=damaging_fold(g,m);++folds;
                }
                if(read_model(g,true).proof=="?") {
                    if(SmallColoring(g.a,g.n).find()) throw std::runtime_error("fold lost criticality");
                    std::cout<<graph6(g.a,g.n)<<std::endl;return 3;
                }
            }
        }
        g=shuffle_labels(g);
        g=exchange(g,1+draw(6));
        if(g.n<14) continue;
        if(SmallColoring(g.a,g.n).find()) throw std::runtime_error("criticality lost");
        ++six_checked;
        int score=max_vertices;
        for(int repeat=0;repeat<4;++repeat) {
            g=shuffle_labels(g);
            auto m=read_model(g,true);
            if(m.proof=="?") {
                std::cout<<graph6(g.a,g.n)<<std::endl;return 3;
            }
            score=std::min(score,m.interiors);
            if(!score) break;
        }
        if(score>best_at[g.n]) {
            best_at[g.n]=score;
            std::cerr<<"record n="<<g.n<<" smallest observed interiors="<<score<<" graph="<<graph6(g.a,g.n)<<'\n';
        }
        if(archive.size()<160) archive.push_back({g,score});
        else {
            int j=draw(archive.size());
            if(score>=archive[j].score || draw(100)<5) archive[j]={g,score};
        }
        if(six_checked%500==0) std::cerr<<"trial="<<i<<" checked="<<six_checked<<" folds="<<folds<<'\n';
    }
    std::cerr<<"trials="<<trials<<" six-chromatic checked="<<six_checked<<" guided folds="<<folds<<'\n';
}
