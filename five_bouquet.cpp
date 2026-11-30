// Search any number of arms with a common five-vertex boundary.
#define FIVE_STARS_LIBRARY
#include "five_stars.cpp"
#include "cadical.hpp"

std::vector<int> keep_maximal(const std::vector<int>& masks) {
    Family result;
    for(int i:masks) for(int f=i;;f=(f-1)&i) {result.add(f);if(!f) break;}
    return maximal_masks(result);
}
void add_unions(std::vector<int>& out,const std::vector<int>& a,const std::vector<int>& b) {
    for(int x:a) for(int y:b) out.push_back(x|y);
}
bool full_model(const std::vector<const Arm*>& arms) {
    for(size_t host=0;host<arms.size();++host) {
        std::vector<int> routes{0},fans;
        for(size_t i=0;i<arms.size();++i) if(i!=host) {
            std::vector<int> r,a;add_unions(r,routes,arms[i]->routes);
            add_unions(a,routes,arms[i]->fans);add_unions(a,fans,arms[i]->routes);
            routes=keep_maximal(r);fans=keep_maximal(a);
            for(int f:routes) if(arms[host]->p->danger.has(f)) return true;
            for(int f:fans) if(arms[host]->p->apex.has(f)) return true;
        }
    }
    return false;
}
class Anchored {
    CaDiCaL::Solver sat;
    const Arm& anchor;
    std::vector<const Arm*> pool{nullptr};
    std::vector<bool> expanded;
    unsigned long long& trials;
    void clause(const std::vector<int>& literals) {
        for(int v:literals) sat.add(v);
        sat.add(0);
    }
    bool conflicts(const Arm& b,const Arm& c) const {
        return glue_contains(*b.p,*c.p) || hosts(anchor,b,c) || hosts(b,anchor,c) || hosts(c,anchor,b);
    }
    bool expand(int id,const std::vector<int>& chosen) {
        bool added=false;
        for(size_t j=1;j<pool.size();++j) if(int(j)!=id && !expanded[j] && conflicts(*pool[id],*pool[j])) {
            clause({-id,-int(j)});
            if(std::find(chosen.begin(),chosen.end(),int(j))!=chosen.end()) added=true;
        }
        expanded[id]=true;return added;
    }
    std::vector<const Arm*> graph(const std::vector<int>& selected) const {
        std::vector<const Arm*> g{&anchor};for(int id:selected) g.push_back(pool[id]);return g;
    }
public:
    Anchored(const Arm& a,const std::vector<Arm>& choices,unsigned long long& trials):anchor(a),trials(trials) {
        for(const Arm& b:choices) {
            U c=a.p->color&b.p->color;
            if(pop(b.p->color)>=pop(a.p->color) && c!=a.p->color && c!=b.p->color && !glue_contains(*a.p,*b.p))
                pool.push_back(&b);
        }
        expanded.resize(pool.size());sat.reserve(pool.size()-1);
        for(size_t j=1;j<pool.size();++j) sat.phase(-int(j));
        for(U colors=a.p->color;colors;colors &= colors-1) {
            U marked=one(low(colors));std::vector<int> constraint;
            for(size_t j=1;j<pool.size();++j) if(!(pool[j]->p->color&marked)) constraint.push_back(j);
            clause(constraint);
        }
    }
    bool search() {
        for(;;) {
            int status=sat.solve();if(status==20) return false;
            if(status!=10) throw std::runtime_error("interrupted");
            ++trials;
            std::vector<int> chosen;
            for(size_t j=1;j<pool.size();++j) if(sat.val(j)>0) chosen.push_back(j);
            for(size_t i=0;i<chosen.size();) {
                U common=anchor.p->color;
                for(size_t j=0;j<chosen.size();++j) if(i!=j) common &= pool[chosen[j]]->p->color;
                if(!common) chosen.erase(chosen.begin()+i);else ++i;
            }
            bool conflict=false;
            for(int id:chosen) if(!expanded[id]) conflict|=expand(id,chosen);
            if(conflict) continue;
            if(!full_model(graph(chosen))) {
                std::cerr<<"candidate with "<<chosen.size()+1<<" arms\n";
                for(const Arm* a:graph(chosen)) write_profile(*a->p,std::cout);
                return true;
            }
            for(size_t i=0;i<chosen.size();) {
                auto smaller=chosen;smaller.erase(smaller.begin()+i);
                if(full_model(graph(smaller))) chosen=std::move(smaller);else ++i;
            }
            for(int& id:chosen) id=-id;
            clause(chosen);
        }
    }
};
int main(int argc,char** argv) {
    if(argc!=2) throw std::runtime_error("supply reduced library");
    setup();std::ifstream in(argv[1]);if(!in) throw std::runtime_error("missing profiles");
    OrientedBank library;Profile p;while(read_profile(in,p)) library.add(p);
    std::vector<Arm> pool;for(const auto& q:library.states) pool.emplace_back(q);
    unsigned long long trials=0;
    for(size_t i=0;i<library.canonical_states.size();++i) {
        Arm anchor(library.canonical_states[i]);Anchored problem(anchor,pool,trials);
        if(problem.search()) return 3;
        if((i+1)%20==0) std::cerr<<"anchors="<<i+1<<" minimal covers tested="<<trials<<'\n';
    }
    std::cerr<<"exhausted anchors="<<library.canonical_states.size()<<" minimal covers tested="<<trials<<" candidates=0\n";return 0;
}
