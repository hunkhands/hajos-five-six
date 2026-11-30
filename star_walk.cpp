// Add a vertex to a subdivision-free graph. A proper coloring of the
// current graph gives the new vertex one choice for each missed color
// class. Summing these counts over all neighborhoods ranks the moves.
#include "critical_search_graph.hpp"
#include <map>
#include <set>

class ExtensionScores {
    const State& g;
    int q,cap,found=0;
    std::array<Mask,5> classes{};
    std::vector<unsigned> weight;
    void enumerate(Mask left,int used) {
        if(found>=cap)return;
        if(!left) {
            for(int i=0;i<used;++i)++weight[classes[i]];
            if(used<q)++weight[0];
            ++found;return;
        }
        int best=-1,rank=-1,choices=0;
        for(Mask m=left;m;m&=m-1) {
            int v=first(m),available=0;
            for(int c=0;c<std::min(q,used+1);++c)if(!(g.a[v]&classes[c]))available|=1<<c;
            if(!available)return;
            int value=64*(q-count(available))+count(g.a[v]&left);
            if(value>rank){best=v;rank=value;choices=available;}
        }
        for(int m=choices;m&&found<cap;m&=m-1) {
            int c=first(m);classes[c]|=bit(best);
            enumerate(left^bit(best),std::max(used,c+1));classes[c]^=bit(best);
        }
    }
public:
    ExtensionScores(const State& base,int limit,int max_colorings):g(base),q(limit),cap(max_colorings),weight(bit(g.n)) {
        enumerate(bit(g.n)-1,0);
        for(int i=0;i<g.n;++i)for(unsigned start=0;start<weight.size();start+=2u<<i)
            for(unsigned a=start;a<start+(1u<<i);++a)weight[a+(1u<<i)]+=weight[a];
    }
    unsigned after(Mask n)const{return weight[(bit(g.n)-1)^n];}
    bool complete()const{return found<cap;}
};

class AddStar {
    State base;int k;Mask all;std::vector<char> bad;
    void forbid(Mask demand) {
        Mask free=all^demand;
        for(Mask s=free;;s=(s-1)&free){bad[demand|s]=true;if(!s)break;}
    }
    void cliques(Mask chosen,Mask options,int need) {
        if(!need){forbid(chosen);return;}
        while(count(options)>=need) {
            int v=first(options);options^=bit(v);
            cliques(chosen|bit(v),options&base.a[v],need-1);
        }
    }
    struct Trial {unsigned cost,shuffle;Mask neighbors;};
public:
    int models=0;bool solved=false;
    AddStar(const State& input,int target):base(input),k(target),all(bit(base.n)-1),bad(size_t(all)+1) {}
    std::vector<std::pair<unsigned,State>> best(int cap,int take) {
        ExtensionScores colors(base,k-1,cap);cliques(0,all,k-2);
        std::vector<Trial> options;int low=k-2,high=std::min(base.n,k+5);
        for(Mask s=1;s<=all;++s)if(!bad[s]&&count(s)>=low&&count(s)<=high)
            options.push_back({colors.after(s),unsigned(rng()),s});
        auto order=[](const Trial& a,const Trial& b){return a.cost!=b.cost?a.cost<b.cost:a.shuffle<b.shuffle;};
        std::vector<std::pair<unsigned,State>> results;
        // Examine score batches. A subdivision's incident edges at the new
        // vertex exclude every superset of that demand, at every later score.
        size_t pos=0;
        while(pos<options.size()&&int(results.size())<take) {
            size_t end=std::min(options.size(),pos+2048);
            if(end<options.size())std::nth_element(options.begin()+pos,options.begin()+end,options.end(),order);
            std::sort(options.begin()+pos,options.begin()+end,order);
            for(;pos<end&&int(results.size())<take;++pos) {
                auto [cost,tie,s]=options[pos];if(bad[s])continue;
                State g{add_vertex(base.a,base.n,s),base.n+1};
                auto model=decode_model(g,k,checked_proof(g.a,g.n,k,true));
                if(model.proof!="?") {
                    Mask demand=0;for(auto [u,v]:model.used)if(v==base.n)demand|=bit(u);
                    if(count(demand)!=2&&count(demand)!=k-1)throw std::runtime_error("bad star demand");
                    forbid(demand);++models;continue;
                }
                if(!cost) {
                    bool possible=SmallColoring(g.a,g.n,k-1).find();
                    if(colors.complete()&&possible)throw std::runtime_error("inconsistent coloring score");
                    if(!possible) {solved=true;return {{0,g}};}
                }
                results.emplace_back(cost,g);
            }
        }
        return results;
    }
};
State drop_random(const State& g,int frozen) {
    int v=frozen+draw(g.n-frozen);std::vector<int> label(g.n);
    for(int j=0;j<g.n;++j)label[j]=j==v?-1:j-(j>v);
    return project(g,label,g.n-1);
}
int main(int argc,char** argv) {
    if(argc!=6)throw std::runtime_error("supply k, maximum order, trials, seed, protected prefix; graph6 seeds on stdin");
    int k=std::stoi(argv[1]),maximum=std::stoi(argv[2]),trials=std::stoi(argv[3]),frozen=std::stoi(argv[5]);
    if(k<5||k>6||maximum>22||maximum<14||frozen<0||frozen>=maximum-2)throw std::runtime_error("invalid walk parameters");
    rng.seed(std::stoull(argv[4]));std::vector<State> seeds;std::string row;
    while(std::getline(std::cin,row)) {
        auto g=from_record(row);if(g.n>=maximum||g.n<frozen)continue;
        if(!SmallColoring(g.a,g.n,k-1).find())continue;
        if(!SmallColoring(g.a,g.n,k-2).find()&&checked_proof(g.a,g.n,k,true)=="?")seeds.push_back(g);
    }
    if(seeds.empty())throw std::runtime_error("no eligible seed");
    using Entry=std::pair<unsigned,State>;
    std::vector<Entry> bank;std::map<int,unsigned> record;std::set<std::string> recent;
    int updates=0,total_models=0;
    for(int trial=0;trial<trials;++trial) {
        State g=seeds[draw(seeds.size())];
        if(!bank.empty()&&draw(100)<88) {
            g=bank[draw(bank.size())].second;
            if(g.n>=maximum||draw(4)==0)g=drop_random(g,frozen);
            if(g.n>std::max(frozen+1,k+2)&&draw(5)==0)g=drop_random(g,frozen);
            if(SmallColoring(g.a,g.n,k-2).find())continue;
        }
        auto key=graph6(g.a,g.n);if(!recent.insert(key).second&&draw(6))continue;
        if(recent.size()>9000)recent.clear();
        AddStar add(g,k);auto next=add.best(10000,3+draw(5));total_models+=add.models;
        if(add.solved){std::cout<<graph6(next[0].second.a,next[0].second.n)<<std::endl;return 3;}
        for(auto& entry:next) {
            auto& [cost,graph]=entry;auto it=record.find(graph.n);
            if(it==record.end()||cost<it->second){record[graph.n]=cost;
                std::cerr<<"best n="<<graph.n<<" color score="<<cost<<" graph="<<graph6(graph.a,graph.n)<<'\n';}
            if(bank.size()<180)bank.push_back(entry);
            else {
                int index=draw(bank.size());
                for(int j=0;j<2;++j){int t=draw(bank.size());if(bank[t].first>bank[index].first)index=t;}
                if(cost<=bank[index].first||draw(100)<20)bank[index]=entry;
            }
        }
        if(++updates%100==0)std::cerr<<"star searches="<<updates<<" trial="<<trial<<" excluded models="<<total_models<<'\n';
    }
    std::cerr<<"complete star searches="<<updates<<" excluded models="<<total_models<<'\n';
}
