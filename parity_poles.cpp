// A loopless multigraph on p odd vertices with (5p-5)/2 edges and maximum
// degree five has five missing incidences. Give four of them marked dangling
// edges, and in its line graph add an adjacent pair complete to the four marks.
// Every five-edge-coloring with all five dangling edges would use five distinct
// colors on them, by parity. The adjacent pair therefore forces a sixth color.
#define HAJOS_MAX_VERTICES 62
#include "five_coloring.hpp"
#include <cstdint>
#include <set>

using Pair=std::pair<int,int>;
struct Count {uint64_t supports=0,poles=0,base_paths=0,closures=0;};
class Pole {
    const Graph& support;Count& c;int triples;
    std::vector<Pair> simple,multi;
    std::vector<int> degree;
    bool hit=false;
    // Merge three deficits at distinct ground vertices into a single
    // rank-three hyperedge. The remaining singletons are deletable vertices
    // of degree four in the line graph. On an odd five-regular ground set
    // each color must contain an odd-cardinality hyperedge, but there are
    // just three such edges in total.
    void triple_closures(const Matrix& adj,int n,std::vector<Mask>& added,Mask least) {
        if(int(added.size())==triples) {
            ++c.closures;
            if(checked_proof(adj,n)=="?") {
                if(SmallColoring(adj,n).find()) throw std::runtime_error("hypergraph parity failed");
                std::cout<<graph6(adj,n)<<std::endl;hit=true;
                std::cerr<<"hypergraph support "<<graph6(support.neighbors,support.n)<<" triples";
                for(Mask m:added) std::cerr<<' '<<m;
                std::cerr<<'\n';for(auto [u,v]:multi) std::cerr<<u<<','<<v<<' ';std::cerr<<'\n';
            }
            return;
        }
        for(int a=0;a<support.n && !hit;++a) if(degree[a]<5)
            for(int b=a+1;b<support.n && !hit;++b) if(degree[b]<5)
                for(int h=b+1;h<support.n && !hit;++h) if(degree[h]<5) {
                    Mask group=bit(a)|bit(b)|bit(h);if(group<least) continue;
                    Mask meet=0;
                    for(int i=0;i<int(multi.size());++i)
                        if(group&(bit(multi[i].first)|bit(multi[i].second))) meet|=bit(i);
                    for(int i=0;i<int(added.size());++i)
                        if(added[i]&group) meet|=bit(multi.size()+i);
                    ++degree[a];++degree[b];++degree[h];added.push_back(group);
                    triple_closures(add_vertex(adj,n,meet),n+1,added,group);
                    added.pop_back();--degree[a];--degree[b];--degree[h];
                }
    }
    void check() {
        ++c.poles;std::vector<int> ports;
        for(int v=0;v<support.n;++v) for(int j=degree[v];j<5;++j) ports.push_back(v);
        if(int(ports.size())!=(triples?3+2*triples:5)) throw std::runtime_error("wrong pole boundary");
        Matrix base{};int m=multi.size();
        for(int j=0;j<m;++j) for(int i=0;i<j;++i) {
            auto [a,b]=multi[i];auto [u,v]=multi[j];
            if(a==u || a==v || b==u || b==v) {base[i]|=bit(j);base[j]|=bit(i);}
        }
        if(checked_proof(base,m,6,false)!="?") {++c.base_paths;return;}
        if(triples) {
            std::vector<Mask> added;triple_closures(base,m,added,0);return;
        }
        for(int i=0;i<5 && !hit;++i) {
            if(i && ports[i]==ports[i-1]) continue;
            Matrix g=base;std::vector<int> marked;int n=m;
            for(int j=0;j<5;++j) if(j!=i) {
                int v=ports[j];Mask ns=0;
                for(int e=0;e<m;++e) if(multi[e].first==v || multi[e].second==v) ns|=bit(e);
                for(int k=0;k<int(marked.size());++k) if(marked[k]==v) ns|=bit(m+k);
                g=add_vertex(g,n++,ns);marked.push_back(v);
            }
            Mask four=Mask(15)<<m;
            g=add_vertex(g,n,four);++n;
            g=add_vertex(g,n,four|bit(n-1));++n;
            ++c.closures;
            if(checked_proof(g,n)=="?") {
                if(SmallColoring(g,n).find()) throw std::runtime_error("parity or graph construction failed");
                std::cout<<graph6(g,n)<<std::endl;hit=true;
                std::cerr<<"pole support "<<graph6(support.neighbors,support.n)<<", omitted incidence "<<i<<'\n';
                for(auto [a,b]:multi) std::cerr<<a<<','<<b<<' ';
                std::cerr<<'\n';
            }
        }
    }
    void enumerate(size_t pos,int left) {
        if(hit) return;
        if(!left) {check();return;}
        if(pos==simple.size()) return;
        Mask active=0;int edge_cap=0;
        for(size_t j=pos;j<simple.size();++j) {
            auto [a,b]=simple[j];edge_cap+=5-std::max(degree[a],degree[b]);active|=bit(a)|bit(b);
        }
        int cap=0;for(Mask s=active;s;s &= s-1) cap+=5-degree[first(s)];
        if(cap/2<left || edge_cap<left) return;
        auto [a,b]=simple[pos];int limit=std::min(left,5-std::max(degree[a],degree[b]));
        enumerate(pos+1,left);
        for(int w=1;w<=limit;++w) {
            ++degree[a];++degree[b];multi.push_back({a,b});enumerate(pos+1,left-w);
        }
        degree[a]-=limit;degree[b]-=limit;multi.resize(multi.size()-limit);
    }
public:
    Pole(const Graph& g,Count& counts,int r):support(g),c(counts),triples(r),degree(g.n) {
        for(int v=0;v<g.n;++v) {
            degree[v]=count(g.neighbors[v]);
            if(degree[v]>5) throw std::runtime_error("wrong support degree");
            for(int u=0;u<v;++u) if(g.neighbors[v]&bit(u)) simple.emplace_back(u,v);
        }
        multi=simple;
    }
    bool run() {
        ++c.supports;
        int target=(5*support.n-(triples?3+2*triples:5))/2;
        if(support.n%2!=1 || target+(triples?triples:6)>max_vertices) throw std::runtime_error("unsupported pole order");
        if(target>=int(simple.size())) enumerate(0,target-simple.size());
        return hit;
    }
};
int main(int argc,char** argv) {
    int r=argc==2?std::stoi(argv[1]):0;
    if(argc>2 || r<0 || r>3) throw std::runtime_error("optional argument is number of triple edges, 0 to 3");
    std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
    Count c;std::string row;
    while(std::getline(std::cin,row)) {
        Graph s(row);if(Pole(s,c,r).run()) return 3;
        if(c.supports%5000==0) std::cerr<<"supports="<<c.supports<<" poles="<<c.poles<<" closures="<<c.closures<<'\n';
    }
    if(std::cin.bad()) throw std::runtime_error("input error");
    std::cerr<<"completed supports="<<c.supports<<" poles="<<c.poles<<" base-paths="<<c.base_paths<<" closures="<<c.closures<<'\n';
}
