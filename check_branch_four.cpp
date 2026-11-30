// Check each branch-junction and path transition against ordinary graphs.
// The direct linkage algorithm enumerates deletion or smoothing at each
// nonterminal, independent of the transition program's disjoint-path search.
#define BRANCH_PROFILE_ONLY
#define Graph LocalBag
#include "branch_four.cpp"
#undef Graph
#define HAJOS_MAX_VERTICES 30
#include "certified_graph.hpp"
#include <random>
#include <unordered_set>

void add_real(Matrix& g,int u,int v) {g[u]|=bit(v);g[v]|=bit(u);}
bool extend_coloring(const Matrix& g,Mask todo,std::array<Mask,5>& classes) {
    if(!todo) return true;
    int best=-1,choices=0,length=6;
    for(Mask m=todo;m;m &= m-1) {
        int v=first(m),a=0;
        for(int i=0;i<5;++i) if(!(classes[i]&g[v])) a|=1<<i;
        int k=count(a);if(!k) return false;
        if(k<length) {length=k;best=v;choices=a;}
    }
    for(int i=0;i<5;++i) if(choices&(1<<i)) {
        classes[i]|=bit(best);bool ok=extend_coloring(g,todo^bit(best),classes);
        classes[i]^=bit(best);if(ok) return true;
    }
    return false;
}
void smooth(const Matrix& g,int n,int s,U& result,std::unordered_set<std::string>& seen) {
    if(result&unit(graph_count(s)-1)) return;
    if(n==s) {
        int f=0,j=0;
        for(int u=0;u<s;++u) for(int v=u+1;v<s;++v,++j) if(g[u]&bit(v)) f|=1<<j;
        for(int q=f;;q=(q-1)&f) {result|=unit(q);if(!q) break;}
        return;
    }
    if(!seen.insert(graph6(g,n)).second) return;
    int v=n-1;Matrix less=g;Mask neighbors=g[v];
    for(Mask a=neighbors;a;a &= a-1) less[first(a)] &= ~bit(v);
    less[v]=0;
    smooth(less,n-1,s,result,seen);
    for(Mask a=neighbors;a;a &= a-1) for(Mask b=(a&(a-1))&~less[first(a)];b;b &= b-1) {
        auto next=less;add_real(next,first(a),first(b));smooth(next,n-1,s,result,seen);
    }
}
State direct(const Matrix& in,int n,const Labels& roots) {
    int s=roots.size();Labels order=roots;
    for(int v=0;v<n;++v) if(std::find(roots.begin(),roots.end(),v)==roots.end()) order.push_back(v);
    Matrix g{};for(int v=0;v<n;++v) for(int u=0;u<v;++u) if(in[order[v]]&bit(order[u])) add_real(g,u,v);
    State out{};
    for(size_t j=0;j<parts[s].size();++j) {
        std::array<Mask,5> classes{};bool ok=true;
        for(int v=0;v<s;++v) {
            int c=parts[s][j][v];if(g[v]&classes[c]) ok=false;classes[c]|=bit(v);
        }
        if(ok && extend_coloring(g,(bit(n)-1)^(bit(s)-1),classes)) out.color|=1u<<j;
    }
    std::unordered_set<std::string> seen;smooth(g,n,s,out.route,seen);
    if(n>=6) for(int f=0;f<graph_count(s);++f) {
        auto filled=g;int j=0;
        for(int u=0;u<s;++u) for(int v=u+1;v<s;++v,++j) if(f&(1<<j)) add_real(filled,u,v);
        if(certified(filled,n)) out.danger|=unit(f);
    }
    return out;
}
int main(int argc,char** argv) {
    int repeats=argc>1?std::stoi(argv[1]):12;std::mt19937 rng(1301993);setup(false);
    int junction_count=0,path_count=0;long long tested_fills=0;
    for(int x=0;x<=4;++x) for(int y=0;x+y<=4;++y)
        for(int z=0;x+z<=4 && y+z<=4;++z) for(int w=0;w+std::max({x+y,x+z,y+z})<=4;++w) {
            Junction j(x,y,z,w);Labels a,b,c;
            for(int v=0;v<j.n;++v) {
                if(v<x+y || v>=x+y+z) a.push_back(v);
                if(v<x || v>=x+y) b.push_back(v);
                if(v>=x) c.push_back(v);
            }
            for(int t=0;t<repeats;++t) {
                Matrix real{},left{},right{};int next=j.n;
                auto make=[&](const Labels& s,Matrix& half) {
                    int k=s.size(),n=k+1+rng()%4;Labels map=s;
                    for(int v=k;v<n;++v) map.push_back(next++);
                    int density=15+rng()%81;
                    for(int u=0;u<n;++u) for(int v=u+1;v<n;++v) if(int(rng()%100)<density) {
                        add_real(half,u,v);add_real(real,map[u],map[v]);
                    }
                    Labels fixed(k);std::iota(fixed.begin(),fixed.end(),0);return direct(half,n,fixed);
                };
                auto l=make(a,left),r=make(b,right);
                auto expected=direct(real,next,c); State found;
                j.merge(Oriented(l,j.s,0),Oriented(r,j.t,0),found,true);
                if(found.key()!=expected.key()) throw std::runtime_error("ternary disagreement on "+graph6(real,next));
                ++junction_count;tested_fills+=graph_count(j.u);
            }
        }
    for(int s=0;s<=4;++s) for(int t=0;t<=4;++t) for(int keep=0;keep<(1<<s);++keep) {
        int common=size(keep),k=s+t-common;if(common>t || k>6) continue;
        for(int trial=0;trial<2*repeats;++trial) {
            int n=k+rng()%(7-k),old_extra=1+rng()%4;
            int full=n+old_extra;LocalBag local{};Matrix real{},old{};
            Labels oldroots(s),fresh;std::iota(oldroots.begin(),oldroots.end(),0);
            for(int v=0;v<k;++v) if(v>=s || (keep&(1<<v))) fresh.push_back(v);
            for(int v=0;v<n;++v) for(int u=0;u<v;++u) if(rng()%10<6) {
                edge(local,u,v);add_real(real,u,v);
            }
            for(int v=0;v<s+old_extra;++v) for(int u=0;u<v;++u) if(rng()%10<6) {
                add_real(old,u,v);add_real(real,u<s?u:u+n-s,v<s?v:v+n-s);
            }
            auto p=direct(old,s+old_extra,oldroots),expected=direct(real,full,fresh);
            if(Move(s,t,keep,n,local).apply(p).key()!=expected.key())
                throw std::runtime_error("path disagreement on "+graph6(real,full));
            ++path_count;tested_fills+=graph_count(t);
        }
    }
    std::cout<<"matched "<<junction_count<<" branch junctions and "<<path_count
             <<" path transitions, covering "<<tested_fills<<" boundary fillings\n";
}
