#pragma once
#include "certified_graph.hpp"

// In G-x a critical 16-vertex graph has five independent color triples.
// Its 15-d nonneighbors form fixed blocks of sizes 0, 1, or 2 in the five
// triples. Fill the corresponding neighbor groups largest first. The graph
// may be canonically relabeled between stages, so recover all feasible choices.
inline std::vector<Mask> next_triple_supports(const Graph& g,int d,int pairs) {
    Mask near=g.neighbors[0],far=(bit(g.n)-1) & ~(1u|near);
    int single=15-d-2*pairs, empty=5-single-pairs;
    if(count(far)!=15-d || count(near)>=d || single<0 || empty<0 || pairs<0)
        throw std::runtime_error("invalid triple partition");
    std::array<int,5> sizes{},used{};
    int remaining=count(near),next=-1;
    for(int i=0;i<5;++i) {
        sizes[i]=i<empty?0:i<empty+single?1:2;
        used[i]=std::min(remaining,3-sizes[i]);
        remaining-=used[i];
        if(next<0 && used[i]<3-sizes[i]) next=i;
    }
    if(remaining||next<0) throw std::runtime_error("inconsistent group sizes");
    auto independent=[&](Mask m) {
        for(;m;m &= m-1) if((m & (m-1)) & g.neighbors[first(m)]) return false;
        return true;
    };
    std::array<std::vector<Mask>,3> far_blocks;
    std::array<std::vector<Mask>,4> near_blocks;
    for(Mask m=far;;m=(m-1)&far) {
        if(count(m)<=2 && independent(m)) far_blocks[count(m)].push_back(m);
        if(!m) break;
    }
    for(Mask m=near;;m=(m-1)&near) {
        if(count(m)<=3 && independent(m)) near_blocks[count(m)].push_back(m);
        if(!m) break;
    }
    std::vector<Mask> supports;
    // The unused far vertices must be divisible into the indicated singles
    // and nonedge pairs. A matching of the requested size is sufficient.
    auto matching=[&](auto&& self,Mask left,int need)->bool {
        if(!need) return true;
        if(count(left)<2*need) return false;
        int u=first(left);
        Mask rest=left ^ bit(u);
        for(Mask vs=rest & ~g.neighbors[u];vs;vs &= vs-1)
            if(self(self,rest ^ bit(first(vs)),need-1)) return true;
        return count(rest)>=2*need && self(self,rest,need);
    };
    auto assign=[&](auto&& self,int i,Mask f,Mask y)->void {
        for(Mask fb:far_blocks[sizes[i]]) if((f&fb)==fb)
            for(Mask yb:near_blocks[used[i]]) if((y&yb)==yb && independent(fb|yb)) {
                if(i<next) {self(self,i+1,f^fb,y^yb);continue;}
                if(y!=yb) throw std::runtime_error("unplaced existing neighbor");
                Mask support=fb|yb;
                if(std::find(supports.begin(),supports.end(),support)!=supports.end()) continue;
                int future_pairs=0;
                for(int j=i+1;j<5;++j) future_pairs+=sizes[j]==2;
                if(matching(matching,f^fb,future_pairs)) supports.push_back(support);
            }
    };
    assign(assign,0,far,near);
    return supports;
}
