// Lifting a K5 subdivision after identifying two vertices that share three
// specified neighbors. Suppress all unmarked interiors of its ten paths.
#include "certified_graph.hpp"
#include <cstdint>

void edge(Matrix& g,int a,int b) {
    if(a==b) throw std::runtime_error("unexpected loop");
    g[a]|=bit(b);
    g[b]|=bit(a);
}

struct Stats {
    uint64_t total=0, verified=0, marked=0;
};

class Placements {
    const Matrix base;
    const int n;
    const std::vector<std::pair<int,int>> edges;
    const std::vector<int> hubs;
    const Mask unmarked_branches;
    const Mask private_y;
    std::vector<std::vector<int>> interiors;
    Stats& stats;
    void visit(size_t at) {
        if(at==hubs.size()) {
            Matrix g=base;
            for(size_t e=0;e<edges.size();++e) {
                int v=edges[e].first;
                for(int h:interiors[e]) {edge(g,v,h);v=h;}
                edge(g,v,edges[e].second);
            }
            ++stats.total;
            if(certified(g,n,5)) {++stats.verified;return;}
            bool all=true;
            for(Mask marks=unmarked_branches;;marks=(marks-1)&unmarked_branches) {
                Matrix full=g;
                for(Mask vs=unmarked_branches;vs;vs &= vs-1)
                    edge(full,first(vs),(marks&bit(first(vs)))?1:0);
                if(!certified(full,n,5)) {
                    std::cout<<"unresolved "<<graph6(full,n)<<' '<<(marks|private_y)<<'\n';
                    all=false;
                } else ++stats.marked;
                if(!marks) break;
            }
            if(all) ++stats.verified;
            return;
        }
        visit(at+1); // this hub is outside the model
        for(auto& path:interiors) {
            const int length=path.size();
            for(int pos=0;pos<=length;++pos) {
                path.insert(path.begin()+pos,hubs[at]);
                visit(at+1);
                path.erase(path.begin()+pos);
            }
        }
    }
public:
    Placements(const Matrix& g,int order,const std::vector<std::pair<int,int>>& paths,
               const std::vector<int>& free,Mask unmarked,Mask marks,Stats& counts):
        base(g),n(order),edges(paths),hubs(free),unmarked_branches(unmarked),private_y(marks),
        interiors(paths.size()),stats(counts) {}
    void run() {visit(0);}
};

void models(bool interior,int left,int right,Mask used_hubs,Stats& stats) {
    const int privates=left+right;
    std::vector<int> ports,unused;
    for(int i=0;i<privates;++i) ports.push_back(5+i);
    for(int h=0;h<3;++h) {
        if(used_hubs&bit(h)) ports.push_back(h);
        else unused.push_back(h);
    }
    const int stems=interior?2:4;
    if(int(ports.size())!=stems) throw std::runtime_error("invalid incidence count");
    for(Mask marks=0;marks<bit(privates);++marks) {
        Matrix local{};
        edge(local,0,1);
        for(int h=0;h<3;++h) for(int z:{3,4}) edge(local,h,z);
        for(int i=0;i<privates;++i) {
            edge(local,5+i,i<left?3:4);
            edge(local,5+i,(marks&bit(i))?1:0);
        }
        for(Mask coincident=0;coincident<bit(stems);++coincident) {
            Matrix base=local;
            int n=5+privates;
            std::array<int,5> branch{};
            for(int i=0;i<stems;++i) {
                branch[i]=(coincident&bit(i))?ports[i]:n++;
                if(branch[i]!=ports[i]) edge(base,ports[i],branch[i]);
            }
            // If the merged vertex was a branch, no unused neighbor can be
            // another branch in a shortest model; its incidence would be direct.
            // For an interior occurrence a hub can be any of three other branches.
            // Relabel those three free branches so the occupied ones come first.
            for(Mask here=0;here<(interior?bit(unused.size()):1);++here) {
                int cap=n, next=stems;
                std::vector<int> free;
                for(size_t i=0;i<unused.size();++i) {
                    if(here&bit(i)) branch[next++]=unused[i];
                    else free.push_back(unused[i]);
                }
                const int order=interior?5:4;
                while(next<order) branch[next++]=cap++;
                std::vector<std::pair<int,int>> paths;
                for(int i=0;i<order;++i) for(int j=i+1;j<order;++j) {
                    if(interior && i==0 && j==1) continue;
                    paths.emplace_back(branch[i],branch[j]);
                }
                Mask unmarked=(bit(cap)-1) & ~(bit(5+privates)-1);
                Placements(base,cap,paths,free,unmarked,marks<<5,stats).run();
            }
        }
    }
}

int main() {
    Stats branch,internal;
    for(Mask shared=0;shared<8;++shared)
        for(int left=1;left<=2;++left) for(int right=left;right<=2;++right)
            if(left+right+count(shared)==4) models(false,left,right,shared,branch);
    models(true,1,1,0,internal);
    std::cout<<"branch: "<<branch.verified<<'/'<<branch.total
             <<" interior: "<<internal.verified<<'/'<<internal.total
             <<" extra marked witnesses: "<<branch.marked+internal.marked<<'\n';
    if(branch.total!=145600 || internal.total!=26336 ||
       branch.total-branch.verified!=8 || internal.total-internal.verified!=8)
        throw std::runtime_error("unexpected set of residual identification models");
}
