// Branch decompositions with at most four vertices on each middle set.
// A ternary junction has at most six vertices across its three middle sets.
#define main path_frontier_driver
#include "clique_frontier.cpp"
#undef main
#include <memory>
#include <sstream>

using Table=std::array<std::array<U,64>,64>;
int graph_count(int s) {return 1<<(s*(s-1)/2);}
struct Oriented {
    State p;
    std::vector<int> maximal;
    int permutation;
    Oriented(State q,int s,int id):p(q),permutation(id) {
        int all=graph_count(s)-1;
        for(U m=q.route;m;m &= m-1) {
            int f=first(m);bool maximal_set=true;
            for(int e=all^f;e && maximal_set;e &= e-1)
                maximal_set=!(q.route&unit(f|(e&-e)));
            if(maximal_set) maximal.push_back(f);
        }
    }
};
struct Record {
    int s,id,depth;
    bool live=true;
    std::string history;
    std::vector<Oriented> orbit;
    Record(int s,int id,int depth,State p,std::string h):s(s),id(id),depth(depth),history(std::move(h)) {
        std::set<decltype(p.key())> seen;
        for(size_t i=0;i<motions[s].size();++i) {
            auto& m=motions[s][i];
            State q{unsigned(remap(p.color,m.patterns.data())),remap(p.route,m.masks.data()),remap(p.danger,m.masks.data())};
            if(seen.insert(q.key()).second) orbit.emplace_back(q,s,i);
        }
    }
};
struct Junction {
    int x,y,z,w,n,s,t,u;
    std::array<std::array<unsigned,15>,15> colors{};
    Table toward_a{},toward_b{},toward_c{},complete{};
    Junction(int x,int y,int z,int w):x(x),y(y),z(z),w(w),n(x+y+z+w),s(x+y+w),t(x+z+w),u(y+z+w) {
        Labels a,b,c;
        for(int i=0;i<n;++i) {
            if(i<x+y || i>=x+y+z) a.push_back(i);
            if(i<x || i>=x+y) b.push_back(i);
            if(i>=x) c.push_back(i);
        }
        for(auto& p:parts[n]) colors[restrict_colors(p,a)][restrict_colors(p,b)] |= 1u<<restrict_colors(p,c);
        auto ea=pairs(a),eb=pairs(b),ec=pairs(c);
        for(int i=0;i<graph_count(s);++i) for(int j=0;j<graph_count(t);++j) {
            auto g=filled(filled({},ea,i),eb,j);toward_c[i][j]=routing(g,c,ec,n);
            if(n==6) for(int k=0;k<graph_count(u);++k) {
                auto full=filled(g,ec,k);bool yes=true;
                for(int v=0;v<6;++v) if(size(full[v])!=5) yes=false;
                if(yes) complete[i][j]|=unit(k);
            }
        }
        for(int j=0;j<graph_count(t);++j) for(int k=0;k<graph_count(u);++k)
            toward_a[j][k]=routing(filled(filled({},eb,j),ec,k),a,ea,n);
        for(int i=0;i<graph_count(s);++i) for(int k=0;k<graph_count(u);++k)
            toward_b[i][k]=routing(filled(filled({},ea,i),ec,k),b,eb,n);
    }
    bool hosted(const Oriented& a,const Oriented& b,int f) const {
        for(int g:b.maximal) if(a.p.danger&toward_a[g][f]) return true;
        for(int g:a.maximal) if(b.p.danger&toward_b[g][f]) return true;
        return false;
    }
    // 0 for a terminal-graph reduction, 1 for an already present TK6,
    // 2 for an undetermined profile, 3 for a concrete counterexample.
    int merge(const Oriented& a,const Oriented& b,State& out,bool raw=false) const {
        if(hosted(a,b,0)) {out.danger|=1;if(!raw) return 1;}
        for(int i:a.maximal) for(int j:b.maximal) {
            out.route|=toward_c[i][j];out.danger|=complete[i][j];
        }
        if((out.danger&1) && !raw) return 1;
        for(unsigned ca=a.p.color;ca;ca &= ca-1) for(unsigned cb=b.p.color;cb;cb &= cb-1)
            out.color|=colors[first(ca)][first(cb)];
        if(!raw) {
            if(!out.color) return 3;
            for(U m=out.route;m;m &= m-1) if(!(bases[u][first(m)].color&~out.color)) return 0;
        }
        for(int f=1;f<graph_count(u);++f) {
            bool yes=bool(out.danger&unit(f));
            for(int e=f;e && !yes;e &= e-1) yes=bool(out.danger&unit(f^(e&-e)));
            if(yes || hosted(a,b,f)) out.danger|=unit(f);
        }
        return 2;
    }
};

struct Closure {
    std::array<std::vector<std::shared_ptr<Record>>,5> database;
    std::vector<std::shared_ptr<Record>> all;
    uint64_t attempts=0,accepted=0,positives=0,base=0;
    bool insert(int s,State p,int depth,const std::string& description) {
        auto& db=database[s];
        for(const auto& h:db) if(h->live)
            for(const auto& at:h->orbit) if(dominates(at.p,p)) return false;
        auto fresh=std::make_shared<Record>(s,all.size(),depth,p,description);
        for(const auto& h:db) if(h->live && std::any_of(fresh->orbit.begin(),fresh->orbit.end(),
                [&](const auto& r){return dominates(r.p,h->orbit[0].p);})) h->live=false;
        db.erase(std::remove_if(db.begin(),db.end(),[](const auto& a){return !a->live;}),db.end());
        db.push_back(fresh);all.push_back(fresh);++accepted;return true;
    }
    void trace(int id,std::set<int>& used) const {
        if(!used.insert(id).second) return;
        auto h=all[id];std::cout<<id<<' '<<h->history<<'\n';
        std::istringstream in(h->history);std::string tag;in>>tag;
        if(tag=="join") {
            int x,y,z,w,i,j,pa,pb;in>>x>>y>>z>>w>>i>>pa>>j>>pb;
            trace(i,used);trace(j,used);
        }
    }
    void profiles() const {
        std::vector<int> orders(all.size());
        for(const auto& h:all) {
            std::istringstream input(h->history);std::string tag;input>>tag;
            if(tag=="base") orders[h->id]=h->s;
            else {
                int x,y,z,w,i,j,pa,pb;input>>x>>y>>z>>w>>i>>pa>>j>>pb;
                orders[h->id]=orders[i]+orders[j]-x-w;
            }
            if(h->s==4) for(const auto& o:h->orbit)
                std::cout<<o.p.color<<' '<<o.p.route<<' '<<o.p.danger<<' '<<orders[h->id]<<'\n';
        }
    }
};
#ifndef BRANCH_PROFILE_ONLY
int main(int argc,char** argv) {
    setup(false);
    int max_depth=argc>1?std::stoi(argv[1]):100;
    std::vector<std::unique_ptr<Junction>> junctions;
    Closure search;
    for(int s=0;s<=4;++s) for(int f=0;f<graph_count(s);++f)
        search.insert(s,bases[s][f],0,"base "+std::to_string(s)+" "+std::to_string(f));
    for(int x=0;x<=4;++x) for(int y=0;x+y<=4;++y) for(int z=0;x+z<=4 && y+z<=4;++z)
        for(int w=0;w+std::max({x+y,x+z,y+z})<=4;++w)
            if(y<=z) junctions.push_back(std::make_unique<Junction>(x,y,z,w));
    for(int d=1;d<=max_depth;++d) {
        auto old=search.database;int before=search.all.size();
        for(const auto& ptr:junctions) {
            const auto& j=*ptr;
            for(auto& l:old[j.s]) for(auto& r:old[j.t]) {
                if(!l->live || !r->live || std::max(l->depth,r->depth)!=d-1) continue;
                if(j.y==j.z && l->id>r->id) continue;
                for(const auto& a:l->orbit) for(const auto& b:r->orbit) {
                    State p;++search.attempts;
                    int result=j.merge(a,b,p);
                    if(result==0) {++search.base;continue;}
                    if(result==1) {++search.positives;continue;}
                    std::ostringstream desc;
                    desc<<"join "<<j.x<<' '<<j.y<<' '<<j.z<<' '<<j.w<<' '<<l->id<<' '<<a.permutation<<' '<<r->id<<' '<<b.permutation;
                    if(result==3) {
                        std::cout<<"candidate "<<desc.str()<<'\n';std::set<int> used;
                        search.trace(l->id,used);search.trace(r->id,used);return 3;
                    }
                    search.insert(j.u,p,d,desc.str());
                }
            }
        }
        std::cerr<<"depth="<<d<<" live";for(const auto& b:search.database) std::cerr<<' '<<b.size();
        std::cerr<<" accepted="<<search.accepted<<" merges="<<search.attempts<<" local="<<search.base<<" paths="<<search.positives<<'\n';
        if(int(search.all.size())==before) {
            std::cerr<<"fixed point\n";
            if(argc>2 && std::string(argv[2])=="profiles") search.profiles();
            return 0;
        }
    }
    return 1;
}
#endif
