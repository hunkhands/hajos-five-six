// Test clique substitutions on prime quotient graphs. Every graph discarded
// by a coloring or a subdivision has its actual witness checked in this run.
#define HAJOS_MAX_VERTICES 30
#include "certified_graph.hpp"
#include <cstdint>

struct Totals {
    uint64_t bases=0, prime_imperfect=0, vectors=0, small=0, low_degree=0;
    uint64_t colored=0, noncritical=0, paths=0, unresolved=0;
    int largest=0;
};

class CliqueSubstitution {
    const Graph& base;
    const int b,k;
    const Mask all;
    Totals& total;
    std::vector<Mask> cliques;
    std::vector<int> order,weight;

    bool prime() const {
        for(Mask m=1;m<all;++m) {
            if(count(m)<2) continue;
            bool module=true;
            for(Mask rest=all^m;rest;rest &= rest-1) {
                Mask common=base.neighbors[first(rest)]&m;
                if(common && common!=m) {module=false;break;}
            }
            if(module) return false;
        }
        return true;
    }
    bool cycle(Mask m,bool complement) const {
        auto row=[&](int v){return m & (complement ? ~(base.neighbors[v]|bit(v)) : base.neighbors[v]);};
        for(Mask rest=m;rest;rest &= rest-1) if(count(row(first(rest)))!=2) return false;
        Mask visited=0,front=bit(first(m));
        while(front) {
            visited |= front;
            Mask next=0;
            for(Mask rest=front;rest;rest &= rest-1) next |= row(first(rest));
            front=next & ~visited;
        }
        return visited==m;
    }
    bool imperfect() const {
        for(Mask m=1;m<=all;++m)
            if(count(m)>=5 && count(m)%2 && (cycle(m,false)||cycle(m,true))) return true;
        return false;
    }
    // Return a witnessed multicoloring: each bag demands weight[v] distinct
    // colors and adjacent bags must receive disjoint sets.
    bool colorable() const {
        const Mask palette=bit(k-1)-1;
        std::array<Mask,12> chosen{};
        auto go=[&](auto&& self,Mask open)->bool {
            if(!open) return true;
            int best=-1,score=-1000;
            Mask choices=0;
            for(Mask cand=open;cand;cand &= cand-1) {
                int v=first(cand);
                Mask available=palette;
                for(Mask used=base.neighbors[v] & ~open;used;used &= used-1) available &= ~chosen[first(used)];
                if(count(available)<weight[v]) return false;
                int value=20*(weight[v]-count(available))+count(base.neighbors[v]&open);
                if(value>score) {score=value;best=v;choices=available;}
            }
            if(open==all) {
                chosen[best]=bit(weight[best])-1;
                return self(self,open ^ bit(best));
            }
            for(Mask s=choices;;s=(s-1)&choices) {
                if(count(s)==weight[best]) {
                    chosen[best]=s;
                    if(self(self,open ^ bit(best))) return true;
                }
                if(!s) break;
            }
            return false;
        };
        if(!go(go,all)) return false;
        for(int v=0;v<b;++v) {
            if(count(chosen[v])!=weight[v] || chosen[v]&~palette) throw std::runtime_error("invalid palette");
            for(Mask m=base.neighbors[v];m;m &= m-1)
                if(chosen[v]&chosen[first(m)]) throw std::runtime_error("adjacent bags share a color");
        }
        return true;
    }
    void check(int n) {
        ++total.vectors;
        if(n<=13) {++total.small;return;}
        for(int v=0;v<b;++v) {
            int degree=weight[v]-1;
            for(Mask m=base.neighbors[v];m;m &= m-1) degree+=weight[first(m)];
            if(degree<k-1) {++total.low_degree;return;}
        }
        if(colorable()) {++total.colored;return;}
        for(int v=0;v<b;++v) {
            --weight[v];
            bool smaller=colorable();
            ++weight[v];
            if(!smaller) {++total.noncritical;return;}
        }
        if(n>max_vertices) throw std::runtime_error("expanded graph exceeds certificate size");
        total.largest=std::max(total.largest,n);
        Matrix matrix{};
        int u=0;
        std::vector<int> bag;
        for(int v=0;v<b;++v) for(int i=0;i<weight[v];++i) {
            for(int j=0;j<u;++j) if(bag[j]==v || (base.neighbors[v]&bit(bag[j]))) {
                matrix[u]|=bit(j);matrix[j]|=bit(u);
            }
            bag.push_back(v);++u;
        }
        if(certified(matrix,n,k)) ++total.paths;
        else {++total.unresolved;std::cout<<graph6(matrix,n)<<'\n';}
    }
    void assign(int i,int n) {
        if(i==b) {check(n);return;}
        int v=order[i],increase=k-2;
        for(Mask c:cliques) if(c & bit(v)) {
            int sum=0;
            for(Mask m=c;m;m &= m-1) sum+=weight[first(m)];
            increase=std::min(increase,k-1-sum);
        }
        for(int add=0;add<=increase;++add) {
            weight[v]=1+add;
            assign(i+1,n+add);
        }
        weight[v]=1;
    }
public:
    CliqueSubstitution(const Graph& g,int threshold,Totals& t):base(g),b(g.n),k(threshold),all(bit(b)-1),total(t),weight(b,1) {}
    void run() {
        ++total.bases;
        if(!prime()||!imperfect()) return;
        ++total.prime_imperfect;
        for(Mask m=1;m<=all;++m) {
            Mask common=all;
            bool clique=true;
            for(Mask rest=m;rest;rest &= rest-1) {
                int v=first(rest);
                if((rest ^ bit(v)) & ~base.neighbors[v]) {clique=false;break;}
                common &= base.neighbors[v];
            }
            if(clique && !common) {
                if(count(m)>=k) return;
                cliques.push_back(m);
            }
        }
        for(int v=0;v<b;++v) order.push_back(v);
        std::sort(order.begin(),order.end(),[&](int x,int y){return count(base.neighbors[x])>count(base.neighbors[y]);});
        assign(0,b);
    }
};

int main(int argc,char** argv) {
    if(argc!=2) throw std::runtime_error("specify 5 or 6");
    int k=std::stoi(argv[1]);
    if(k!=5 && k!=6) throw std::runtime_error("unsupported threshold");
    std::ios::sync_with_stdio(false);
    std::string line;
    Totals t;
    while(std::getline(std::cin,line)) {
        Graph g(line);
        if(g.n>12) throw std::runtime_error("quotient exceeds palette storage");
        CliqueSubstitution(g,k,t).run();
    }
    if(std::cin.bad() || !std::cout) throw std::runtime_error("input or output error");
    if(t.vectors!=t.small+t.low_degree+t.colored+t.noncritical+t.paths+t.unresolved)
        throw std::runtime_error("lost weight vector");
    std::cerr<<"k="<<k<<" bases="<<t.bases<<" prime-imperfect="<<t.prime_imperfect<<" weights="<<t.vectors
       <<" small="<<t.small<<" low-degree="<<t.low_degree<<" colored="<<t.colored<<" noncritical="<<t.noncritical
       <<" verified="<<t.paths<<" largest="<<t.largest<<" unresolved="<<t.unresolved<<'\n';
    return t.unresolved?1:0;
}
