// In a regular graph of order 16, fixing both graphs induced by the
// neighbors and nonneighbors of a root fixes the cross-incidence sums.
#include "certified_graph.hpp"
#include <cstdint>

struct Totals {
    uint64_t pairs=0, nodes=0, partial=0, complete=0, private_edges=0, subdivisions=0, unresolved=0;
};

bool contains_clique(const Graph& g,int size) {
    for(Mask m=1;m<bit(g.n);++m) if(count(m)==size) {
        bool ok=true;
        for(Mask vs=m;vs;vs &= vs-1)
            if((vs & (vs-1)) & ~g.neighbors[first(vs)]) {ok=false;break;}
        if(ok) return true;
    }
    return false;
}

template<int degree> class Regular {
    static constexpr int far_size=15-degree, offset=degree+1;
    static constexpr Mask limit=1u<<far_size;
    const Graph& near;
    const Graph& far;
    Totals& totals;
    std::array<std::vector<Mask>,degree> options;
    std::array<Mask,degree> rows{};
    std::array<int,degree> order{};
    std::array<int,far_size> need{};
    std::array<bool,limit> pair{}, nonedge{}, triangle{}, four{};
    bool admissible(int y,Mask nb,Mask assigned) const {
        for(Mask vs=assigned;vs;vs &= vs-1) {
            int v=first(vs);
            Mask common=nb & rows[v], missing=(limit-1) ^ (nb|rows[v]);
            bool adjacent=bool(near.neighbors[y]&bit(v));
            if(adjacent && triangle[common]) return false;
            if(!adjacent && nonedge[missing]) return false;
            for(Mask us=vs & (vs-1);us;us &= us-1) {
                int u=first(us);
                if(adjacent && (near.neighbors[y]&near.neighbors[v]&bit(u)) && pair[common&rows[u]]) return false;
                if(!adjacent && !((near.neighbors[y]|near.neighbors[v])&bit(u)) && (missing & ~rows[u])) return false;
            }
        }
        return true;
    }
    Matrix lower_graph(Mask assigned,Mask mandatory) const {
        Matrix adj{};
        adj[0]=bit(offset)-2;
        for(int z=0;z<far_size;++z) adj[offset+z]=far.neighbors[z]<<offset;
        for(int y=0;y<degree;++y) {
            Mask known=(assigned&bit(y))?rows[y]:mandatory;
            adj[1+y]=1u|(near.neighbors[y]<<1)|(known<<offset);
            for(Mask zs=known;zs;zs &= zs-1) adj[offset+first(zs)]|=bit(1+y);
        }
        return adj;
    }
    void finish(Mask assigned) {
        ++totals.complete;
        Matrix adj=lower_graph(assigned,0);
        for(int v=0;v<16;++v) {
            if(count(adj[v])!=degree) throw std::runtime_error("nonregular leaf");
            for(Mask us=adj[v] & (bit(v)-1);us;us &= us-1) {
                int u=first(us);
                Mask common=65535 & ~(adj[v]|adj[u]);
                bool support=false;
                for(Mask vs=common;vs;vs &= vs-1)
                    if((vs&(vs-1)) & ~adj[first(vs)]) {support=true;break;}
                if(!support) return;
            }
        }
        ++totals.private_edges;
        if(certified(adj,16,6)) ++totals.subdivisions;
        else {++totals.unresolved;std::cout<<graph6(adj,16)<<'\n';}
    }
    void visit(int level,Mask assigned) {
        ++totals.nodes;
        if(level==degree) {finish(assigned);return;}
        Mask mandatory=0, saturated=0;
        for(int z=0;z<far_size;++z) {
            if(need[z]==degree-level) mandatory|=bit(z);
            if(!need[z]) saturated|=bit(z);
        }
        if(degree>6 && level>=3 && checked_proof(lower_graph(assigned,mandatory),16,6,false)!="?") {
            ++totals.partial;return;
        }
        int y=order[level];
        for(Mask m:options[y]) {
            if((m & mandatory)!=mandatory || (m & saturated) || !admissible(y,m,assigned)) continue;
            rows[y]=m;
            for(Mask zs=m;zs;zs &= zs-1) --need[first(zs)];
            visit(level+1,assigned|bit(y));
            for(Mask zs=m;zs;zs &= zs-1) ++need[first(zs)];
        }
    }
public:
    Regular(const Graph& ys,const Graph& zs,Totals& counts):near(ys),far(zs),totals(counts) {}
    void run() {
        int row_edges=0,column_edges=0;
        for(int v=0;v<degree;++v) row_edges+=degree-1-count(near.neighbors[v]);
        for(int z=0;z<far_size;++z) {
            need[z]=degree-count(far.neighbors[z]);
            if(need[z]<0 || need[z]>degree) return;
            column_edges+=need[z];
        }
        if(row_edges!=column_edges) return;
        ++totals.pairs;
        for(Mask m=1;m<limit;++m) {
            int v=first(m);Mask rest=m&(m-1), common=rest&far.neighbors[v];
            pair[m]=pair[rest]||common;
            nonedge[m]=nonedge[rest]||bool(rest & ~far.neighbors[v]);
            triangle[m]=triangle[rest]||pair[common];
            four[m]=four[rest]||triangle[common];
        }
        for(int y=0;y<degree;++y) {
            order[y]=y;
            int demand=degree-1-count(near.neighbors[y]);
            for(Mask m=0;m<limit;++m)
                if(count(m)==demand && nonedge[(limit-1)^m] && !four[m]) options[y].push_back(m);
            if(options[y].empty()) return;
        }
        std::sort(order.begin(),order.end(),[&](int u,int v){return options[u].size()<options[v].size();});
        visit(0,0);
    }
};

int main(int argc,char** argv) {
    if(argc!=3 && argc!=4) throw std::runtime_error("supply neighborhood and nonneighborhood graph files and optional regular degree");
    int degree=argc==4?std::stoi(argv[3]):6;
    if(degree<6||degree>8) throw std::runtime_error("expected degree 6, 7 or 8");
    std::ifstream ys(argv[1]),zs(argv[2]);
    if(!ys||!zs) throw std::runtime_error("input file missing");
    std::vector<Graph> near,far;
    std::string row;
    while(std::getline(ys,row)) {
        Graph g(row);if(g.n!=degree) throw std::runtime_error("wrong neighborhood order");
        if(!contains_clique(g,4)) near.push_back(g);
    }
    while(std::getline(zs,row)) {
        Graph g(row);if(g.n!=15-degree) throw std::runtime_error("wrong nonneighborhood order");
        if(!contains_clique(g,5) && !certified(g.neighbors,g.n,6)) far.push_back(g);
    }
    Totals counts;
    for(const auto& y:near) for(const auto& z:far) {
        if(degree==6) Regular<6>(y,z,counts).run();
        else if(degree==7) Regular<7>(y,z,counts).run();
        else Regular<8>(y,z,counts).run();
    }
    if(ys.bad()||zs.bad()||!std::cout||counts.private_edges!=counts.subdivisions+counts.unresolved)
        throw std::runtime_error("incomplete check");
    std::cerr<<"neighborhoods="<<near.size()<<" nonneighborhoods="<<far.size()<<" pairs="<<counts.pairs
             <<" nodes="<<counts.nodes<<" partial-certificates="<<counts.partial<<" complete="<<counts.complete<<" edge-minimal="<<counts.private_edges
             <<" verified="<<counts.subdivisions<<" unresolved="<<counts.unresolved<<'\n';
    return counts.unresolved?1:0;
}
