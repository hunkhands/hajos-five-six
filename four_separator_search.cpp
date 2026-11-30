// Enumerate the variable edges linking the four separator vertices to D.
// Each recursion node covers all graphs between two edge sets. A certified
// subdivision in the upper graph must lose an optional edge to stop existing.
#include "five_coloring.hpp"
#include <cstdint>
#include <sstream>

using Cross=uint64_t;
inline Cross cross_bit(int i) { return Cross{1}<<i; }
inline int pop(Cross x) { return __builtin_popcountll(x); }
inline int low(Cross x) { return __builtin_ctzll(x); }

struct Profile { int edges, forced; std::vector<Mask> rows; };
struct Counts { uint64_t bases=0, boxes=0, color=0, invalid=0, lower=0, paths=0, unresolved=0; };

class Separation {
    const int d,a,n;
    const Mask all_d;
    const int forced;
    Matrix fixed{};
    std::array<Mask,4> terminals{}, in_a{};
    std::vector<bool> clique;
    std::vector<Mask> components;
    std::vector<Cross> forbidden;
    Counts& counts;

    int index(int vertex,int s) const { return s*d+vertex; }
    Mask row(Cross edges,int s) const { return (edges>>(s*d)) & all_d; }
    Matrix matrix(Cross edges) const {
        Matrix adj=fixed;
        for (int s=0;s<4;++s) {
            Mask set=row(edges,s);
            adj[d+s] |= set;
            for (;set;set &= set-1) adj[first(set)] |= bit(d+s);
        }
        return adj;
    }
    bool upper_possible(Cross lower,Cross edges) const {
        std::array<Mask,4> rows;
        for(int s=0;s<4;++s) {
            rows[s]=row(edges,s);
            if(count(rows[s])+count(fixed[d+s])<5) return false;
            for(Mask comp:components) if (!(comp & rows[s])) return false;
            if(count(in_a[s])<a && !clique[all_d ^ rows[s]]) return false;
        }
        for(int v=0;v<d;++v) {
            int degree=count(fixed[v]);
            for(Mask r:rows) degree += (r>>v)&1;
            if(degree<5) return false;
        }
        // A forced-apart nonedge must have two exclusive neighbors at each end
        // in G-A. Otherwise the TK6 after identifying the endpoints lifts back.
        int pair_id=0;
        for(int s=0;s<4;++s) for(int t=s+1;t<4;++t,++pair_id) if(forced & (1<<pair_id)) {
            if(count(terminals[s] & ~terminals[t])+count(rows[s] & ~row(lower,t))<2) return false;
            if(count(terminals[t] & ~terminals[s])+count(rows[t] & ~row(lower,s))<2) return false;
        }
        for(int s=0;s<4;++s) for(int t=0;t<s;++t) {
            if(terminals[s]&bit(t)) continue;
            Mask missed=all_d & ~(rows[s]|rows[t]);
            if(!clique[missed] || (missed && count(in_a[s]|in_a[t])<a)) return false;
            for(int u=0;u<t;++u)
                if(!((terminals[s]|terminals[t])&bit(u)) && (missed & ~rows[u])) return false;
        }
        return true;
    }
    // Fewer than two absent pairs on a six-set are impossible in a minimum
    // counterexample. Store the minimal sets of cross edges that cause this.
    void make_forbidden() {
        for(Mask set=0;set<bit(n);++set) {
            if(count(set)!=6) continue;
            int absent=0; Cross extra=0;
            for(Mask vs=set;vs;vs &= vs-1){
                int v=first(vs);
                for(Mask us=(set & (bit(v)-1)) & ~fixed[v];us;us &= us-1){
                    int u=first(us);
                    if(u<d && v>=d && v<d+4) extra |= cross_bit(index(u,v-d));
                    else ++absent;
                }
            }
            if(absent>1) continue;
            if(absent==1 || !extra) forbidden.push_back(extra);
            else for(Cross s=extra;s;s &= s-1) forbidden.push_back(extra ^ cross_bit(low(s)));
        }
        std::sort(forbidden.begin(),forbidden.end(),[](Cross x,Cross y){return pop(x)<pop(y) || (pop(x)==pop(y)&&x<y);});
        std::vector<Cross> mins;
        for(Cross c:forbidden) {
            if(std::none_of(mins.begin(),mins.end(),[&](Cross p){return (c&p)==p;})) mins.push_back(c);
        }
        forbidden=std::move(mins);
    }
    Cross witness_edges(const Matrix& adj,const std::string& proof) const {
        size_t pos=6; Cross result=0;
        auto edge=[&](int u,int v){
            if(u>v) std::swap(u,v);
            if(u<d && v>=d && v<d+4) result |= cross_bit(index(u,v-d));
        };
        for(int i=0;i<6;++i) for(int j=i+1;j<6;++j) {
            int u=proof[i]-'A',v=proof[j]-'A';
            if(!(adj[u]&bit(v))) {
                while(proof.at(pos)!='.') {int w=proof.at(pos++)-'A'; edge(u,w); u=w;}
                ++pos;
            }
            edge(u,v);
        }
        if(pos!=proof.size()) throw std::runtime_error("incorrect certificate length");
        return result;
    }
    void visit(Cross lower,Cross upper) {
        ++counts.boxes;
        if(!upper_possible(lower,upper)) {++counts.invalid;return;}
        // A local near-clique requires no expensive subdivision search.
        Cross options=~Cross{0}; int best=65;
        for(Cross c:forbidden) if((c & upper)==c) {
            Cross open=c & ~lower;
            if(!open) {++counts.lower;return;}
            if(pop(open)<best) {options=open;best=pop(open);}
        }
        if(best>2) {
            Matrix graph=matrix(upper);
            if(SmallColoring(graph,n).find()) { ++counts.color;return; }
            std::string proof=checked_proof(graph,n);
            if(proof=="?") {
                // Even an upper graph may fail criticality while containing a
                // near-clique. If present, continue to branch on the near-clique.
                if(best==65) {++counts.unresolved;std::cout<<graph6(graph,n)<<'\n';return;}
            } else {
                ++counts.paths;
                Cross open=witness_edges(graph,proof) & ~lower;
                if(!open) {++counts.lower;return;}
                if(pop(open)<best) {options=open;best=pop(open);}
            }
        }
        // Partition all ways a hypothetical graph can omit an edge of this
        // obstruction, by the first edge it omits. Earlier choices become locked.
        while(options) {
            Cross next=options & -options;
            visit(lower,upper ^ next);
            lower |= next;
            options ^= next;
        }
    }
public:
    Separation(const Graph& g,const Profile& p,Counts& c):d(g.n),a(p.rows.size()),n(d+4+a),all_d(bit(d)-1),forced(p.forced),fixed(g.neighbors),clique(bit(d)),counts(c) {
        int e=0;
        for(int s=0;s<4;++s) for(int t=s+1;t<4;++t,++e) if(p.edges & (1<<e)) {
            terminals[s] |= bit(t); terminals[t] |= bit(s);
            fixed[d+s] |= bit(d+t); fixed[d+t] |= bit(d+s);
        }
        for(int i=0;i<a;++i) {
            int v=d+4+i;
            fixed=add_vertex(fixed,v,(p.rows[i]<<d)|((bit(i)-1)<<(d+4)));
            for(int s=0;s<4;++s) if(p.rows[i]&bit(s)) in_a[s] |= bit(i);
        }
        clique[0]=true;
        for(Mask m=1;m<=all_d;++m){Mask rest=m&(m-1);clique[m]=clique[rest] && !(rest&~fixed[first(m)]);}
        for(Mask left=all_d;left;){
            Mask comp=bit(first(left)),previous=0;
            while(previous!=comp){previous=comp;for(Mask m=previous;m;m &= m-1) comp |= g.neighbors[first(m)];}
            components.push_back(comp);left ^= comp;
        }
        make_forbidden();
    }
    void run() {++counts.bases;visit(0,cross_bit(4*d)-1);}
};

int main(int argc,char**argv) {
    if(argc<4 || argc>6) throw std::runtime_error("expected clique size, D size, profiles, [first base], [limit]");
    const int a=std::stoi(argv[1]),d=std::stoi(argv[2]);
    if(a<2||a>5||d<5||d>10||d+4+a>16) throw std::runtime_error("unsupported order");
    std::ifstream file(argv[3]); if(!file) throw std::runtime_error("cannot read profiles");
    std::vector<Profile> profiles;std::string line;
    while(std::getline(file,line)) {
        std::istringstream in(line);int size;Profile p;
        if(!(in>>size>>p.edges>>p.forced)) throw std::runtime_error("bad profile");
        Mask val;while(in>>val) p.rows.push_back(val);
        if(int(p.rows.size())!=size) throw std::runtime_error("wrong number of rows");
        // On C4, rainbow forces the two disjoint missing pairs to have
        // disjoint Kempe paths. Together with the universal K2 this gives TK6.
        if(size==2 && p.edges==30) continue;
        if(size==a) profiles.push_back(p);
    }
    Counts c;int read=0,used=0;
    const int start=argc>=5?std::stoi(argv[4]):0,limit=argc>=6?std::stoi(argv[5]):10000000;
    while(std::getline(std::cin,line)) {
        if(read++<start)continue;
        if(used==limit)break;
        ++used;Graph graph(line);
        if(graph.n!=d) throw std::runtime_error("wrong graph order");
        if(certified(graph.neighbors,d))continue;
        for(const auto&p:profiles) Separation(graph,p,c).run();
    }
    if(file.bad() || std::cin.bad() || !std::cout)throw std::runtime_error("I/O error");
    std::cerr<<"A="<<a<<" D="<<d<<" inputs="<<used<<" profiles="<<c.bases<<" boxes="<<c.boxes<<" color="<<c.color<<" infeasible="<<c.invalid<<" lower="<<c.lower<<" witnesses="<<c.paths<<" unresolved="<<c.unresolved<<'\n';
    return c.unresolved?1:0;
}
