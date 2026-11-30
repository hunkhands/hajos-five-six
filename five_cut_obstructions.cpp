// Necessary conditions on the two sides of an order-four separator in a
// smallest five-chromatic graph without TK5. Satisfiability is only an
// abstract profile. Each replacement used is a realizable smaller graph.
#define FOUR_PORT_FIVE_LIBRARY
#include "four_port_five.cpp"
#include "cadical.hpp"
#include <fstream>

struct PossibleSide {
    std::array<int,15> color{};
    std::array<std::array<int,64>,4> topology{};
    std::array<std::array<int,4>,4> degree{};
};
struct Obstructions {
    CaDiCaL::Solver solver;int variables=0,edges;
    PossibleSide sides[2];Labels labels{0,1,2,3};
    int index[4][4]{},star[4]{};
    explicit Obstructions(int f):edges(f) {
        int i=0;for(auto [u,v]:boundary_edges){star[u]|=1<<i;star[v]|=1<<i;index[u][v]=index[v][u]=i++;}
        for(auto& side:sides) {
            for(int& c:side.color)c=++variables;
            for(auto& family:side.topology)for(int& v:family)v=++variables;
            for(auto& port:side.degree)for(int j=1;j<=3;++j)port[j]=++variables;
        }
    }
    void clause(const std::vector<int>& q){for(int lit:q)solver.add(lit);solver.add(0);}
    void require_topology(PossibleSide& p,int gate,const Kern& k) {
        std::array<U,4> families{k.route,k.fan,k.danger,k.cap};
        for(int i=0;i<4;++i)for(U m=families[i];m;m&=m-1) {
            std::vector<int> q{p.topology[i][first(m)]};if(gate)q.push_back(-gate);clause(q);
        }
    }
    void recolor(PossibleSide& p,int c) {
        const auto& known=parts[4][c];std::array<std::array<int,4>,4> available{};
        for(int v=0;v<4;++v) {
            for(int& a:available[v])a=++variables;
            clause({available[v][known[v]]});int others=15^(1<<known[v]);
            for(int mask=others;mask;mask=(mask-1)&others) {
                std::vector<int> q{p.degree[v][size(mask)]};
                for(int s=mask;s;s&=s-1)q.push_back(available[v][first(s)]);
                clause(q);
            }
        }
        for(int word=0;word<256;++word) {
            Labels result(4);int code=word;for(int& d:result){d=code%4;code/=4;}
            unsigned target=restrict_colors(result,labels);
            if(!(bases[4][edges].color&(1u<<target)))continue;
            std::vector<int> q{-p.color[c],p.color[target]};
            for(int v=0;v<4;++v)q.push_back(-available[v][result[v]]);clause(q);
        }
    }
    int pair_lift(PossibleSide& p,PossibleSide& other,int x,int y,int common,std::map<unsigned,int>& palette) {
        int gate=++variables;
        for(int v:{x,y}){clause({-gate,p.degree[v][2]});clause({-gate,-p.degree[v][3]});}
        Labels terminals;for(int v=0;v<4;++v)if(v!=x&&v!=y)terminals.push_back(v);
        std::array<int,2> nx{2,3},ny=common==2?nx:(common==1?std::array<int,2>{2,4}:std::array<int,2>{4,5});
        for(int s=0;s<2;++s)for(int t=0;t<2;++t)for(int u:nx)for(int v:ny) {
            int routes=(1<<index[terminals[s]][x])|(1<<index[terminals[t]][y]);
            std::vector<int> choice{-gate,-other.topology[0][routes]};
            std::set<unsigned> possible;
            for(const auto& color:parts[6-common]) {
                if(*std::max_element(color.begin(),color.end())>=4)continue;
                if(color[s]==color[u]||color[t]==color[v])continue;
                if(!common&&(color[2]==color[4]||color[2]==color[3]||color[4]==color[5]))continue;
                unsigned image=0;Labels c(4);c[terminals[0]]=color[0];c[terminals[1]]=color[1];
                for(c[x]=0;c[x]<4;++c[x])for(c[y]=0;c[y]<4;++c[y]) {
                    if(c[x]==color[nx[0]]||c[x]==color[nx[1]]||c[y]==color[ny[0]]||c[y]==color[ny[1]])continue;
                    image|=1u<<restrict_colors(c,labels);
                }
                possible.insert(image);
            }
            for(unsigned image:possible) {
                auto [found,fresh]=palette.emplace(image,0);
                if(fresh) {
                    found->second=++variables;
                    for(unsigned m=image;m;m&=m-1)clause({-found->second,p.color[first(m)]});
                }
                choice.push_back(found->second);
            }
            clause(choice);
        }
        return gate;
    }
    void three_port_cycles(PossibleSide& p,PossibleSide& other) {
        std::map<unsigned,int> palette;std::map<std::tuple<int,int,int>,int> pair_gate;
        if(!edges)for(int x=0;x<4;++x)for(int s=0;s<4;++s)if(x!=s) {
            std::vector<int> can_equal{p.degree[x][2]};
            for(int c=0;c<15;++c)if(parts[4][c][x]==parts[4][c][s])can_equal.push_back(p.color[c]);
            clause(can_equal);
        }
        for(int omit=0;omit<4;++omit) {
            std::vector<int> feet;
            for(int v=0;v<4;++v)if(v!=omit)feet.push_back(v);
            int triangle=0;std::vector<int> cycles;
            for(int i=0;i<3;++i)triangle|=1<<index[feet[i]][feet[(i+1)%3]];
            cycles.push_back(p.topology[0][triangle]);
            for(int i=0;i<3;++i) {
                int u=feet[i],v=feet[(i+1)%3];
                int through=(triangle^(1<<index[u][v]))|(1<<index[u][omit])|(1<<index[omit][v]);
                cycles.push_back(p.topology[0][through]);
            }
            // A Watkins--Mesner lobe containing one foot and genuine interior
            // vertices must also contain the fourth terminal, by 4-connectivity.
            // Without a cycle, at most one non-thin foot can have degree above two
            // when all three feet see at least two interior vertices.
            for(int i=0;i<3;++i) {
                auto clause_terms=cycles;
                for(int f:feet)clause_terms.push_back(-p.degree[f][2]);
                clause_terms.push_back(-p.degree[feet[i]][3]);
                clause_terms.push_back(-p.degree[feet[(i+1)%3]][3]);
                clause(clause_terms);
            }
            if(!edges) {
                auto options=cycles;
                for(int f:feet)options.push_back(-p.degree[f][2]);
                for(int i=0;i<3;++i)for(int common=0;common<=2;++common) {
                    int x=feet[i],y=feet[(i+1)%3];if(x>y)std::swap(x,y);
                    auto [it,fresh]=pair_gate.emplace(std::make_tuple(x,y,common),0);
                    if(fresh)it->second=pair_lift(p,other,x,y,common,palette);
                    options.push_back(it->second);
                }
                clause(options);
            }
        }
    }
    void kempe_forests(PossibleSide& p) {
        std::array<int,15> connected{};
        std::array<std::vector<int>,15> forests;
        for(int& v:connected)v=++variables;
        for(int n=4;n<=6;++n) {
            Labels vertices(n);for(int i=0;i<n;++i)vertices[i]=i;
            const Edges allowed=pairs(vertices);
            for(int m=0;m<(1<<allowed.size());++m) {
                Local tree{};Labels component=vertices;bool cycle=false;
                for(int s=m;s;s&=s-1) {
                    auto [u,v]=allowed[first(s)];int a=component[u],b=component[v];
                    if(a==b){cycle=true;break;}
                    if(a>b)std::swap(a,b);
                    for(int& c:component)if(c==b)c=a;
                    add_link(tree,u,v);
                }
                if(cycle)continue;
                bool reduced=true;for(int i=4;i<n;++i)reduced&=size(tree[i])>=3;
                if(!reduced)continue;
                int partition=restrict_colors(component,labels);
                int option=++variables;forests[partition].push_back(option);
                add_edges(tree,initial,edges);
                require_topology(p,option,metrics(tree,n,initial));
            }
        }
        for(int f=0;f<15;++f){forests[f].push_back(-connected[f]);clause(forests[f]);}
        for(int c=0;c<15;++c) {
            if(!(bases[4][edges].color&(1u<<c)))continue;
            const auto& color=parts[4][c];
            // XOR with 1, 2, or 3 pairs the four colors in the three possible ways.
            for(int flip=1;flip<=3;++flip) {
                std::vector<int> choices{-p.color[c]};
                for(int f=0;f<15;++f) {
                    const auto& component=parts[4][f];bool compatible=true;
                    for(int j=0;j<6;++j) {
                        auto [u,v]=boundary_edges[j];
                        bool in_pair=color[u]==color[v]||(color[u]^color[v])==flip;
                        if(component[u]==component[v]&&!in_pair)compatible=false;
                        if((edges&(1<<j))&&in_pair&&component[u]!=component[v])compatible=false;
                    }
                    if(!compatible)continue;
                    int option=++variables;choices.push_back(option);
                    clause({-option,connected[f]});
                    unsigned images=0;
                    for(int swap=0;swap<16;++swap) {
                        Labels value=color;
                        for(int v=0;v<4;++v)if(swap&(1<<component[v]))value[v]^=flip;
                        images|=1u<<restrict_colors(value,labels);
                    }
                    for(;images;images&=images-1)clause({-option,p.color[first(images)]});
                }
                clause(choices);
            }
        }
    }
    void prepare() {
        for(int h=0;h<2;++h) {
            auto& p=sides[h];auto& t=p.topology;
            std::vector<int> some;
            for(int c=0;c<15;++c) {
                if(bases[4][edges].color&(1u<<c)){some.push_back(p.color[c]);recolor(p,c);}
                else clause({-p.color[c]});
            }
            clause(some);clause({-t[2][0]});clause({t[1][0]});
            for(int v=0;v<4;++v) {
                clause({p.degree[v][1]});
                if(h==0)clause({p.degree[v][2]});
                for(int i=1;i<3;++i)clause({-p.degree[v][i+1],p.degree[v][i]});
                if(h==1)for(int w=0;w<v;++w)clause({p.degree[v][2],p.degree[w][2]});
            }
            three_port_cycles(p,sides[1-h]);
            kempe_forests(p);
            for(int f=0;f<64;++f) {
                bool matching=true;
                for(int v=0;v<4;++v) {
                    if(size(star[v]&f)>1)matching=false;
                    if(f && !(f&~star[v]))clause({-p.degree[v][size(f)],t[0][f]});
                }
                if(matching)clause({t[0][f]});
                for(int i=0;i<4;++i) {
                    if(i<2)clause({-t[i][f],t[i][f|edges]});
                    else clause({-t[i][f|edges],t[i][f]});
                    for(int s=f;s;s&=s-1) {
                        int small=f^(s&-s);
                        if(i<2)clause({-t[i][f],t[i][small]});
                        else clause({-t[i][small],t[i][f]});
                    }
                }
                clause({-t[2][f],t[3][f]});
                for(int type=0;type<2;++type) {
                    Local g{};add_edges(g,initial,f);if(type)add_hub(g,4,initial);
                    require_topology(p,t[type][f],metrics(g,4+type,initial));
                }
            }
        }
        for(int c=0;c<15;++c)clause({-sides[0].color[c],-sides[1].color[c]});
        for(int f=0;f<64;++f)for(int h=0;h<2;++h)for(int j=0;j<2;++j)
            clause({-sides[h].topology[j+2][f],-sides[1-h].topology[j][f]});
    }
    void structure(const std::string& kind) {
        Local g{};add_link(g,4,5);
        if(kind=="diamond") {
            add_link(g,4,0);add_link(g,5,1);
            for(int v:{2,3}){add_link(g,4,v);add_link(g,5,v);}
        } else if(kind=="three") {
            for(int v:{0,1,2}){add_link(g,4,v);add_link(g,5,v);}
        } else throw std::runtime_error("unknown rooted graph");
        require_topology(sides[0],0,metrics(g,6,initial));
    }
    void replacement(PossibleSide& p,const Piece5& test) {
        std::vector<int> q;
        for(unsigned mask=test.color;mask;mask&=mask-1)q.push_back(p.color[first(mask)]);
        for(int f:maxima(test.k.route))q.push_back(p.topology[2][f]);
        for(int f:maxima(test.k.fan))q.push_back(p.topology[3][f]);
        for(int i=0;i<2;++i) {
            U group=i?test.k.cap:test.k.danger;
            for(U m=group;m;m&=m-1) {
                int f=first(m);bool minimum=true;
                for(int s=f;s&&minimum;s&=s-1)minimum=!(group&unit(f^(s&-s)));
                if(minimum)q.push_back(p.topology[i][f]);
            }
        }
        clause(q);
    }
    int run(const char* file,int size_a,int size_b) {
        std::ifstream in(file);if(!in)throw std::runtime_error("missing profile library");
        Piece5 p;int interior;size_t checks=0;
        while(in>>p.color>>p.k.route>>p.k.fan>>p.k.danger>>p.k.cap>>interior) {
            if(interior<size_b){replacement(sides[0],p);++checks;}
            if(interior<size_a){replacement(sides[1],p);++checks;}
        }
        if(!checks)throw std::runtime_error("empty replacement library");
        int status=solver.solve();std::cout<<"replacement checks="<<checks<<" status="<<status<<'\n';
        if(status==10)for(auto& side:sides) {
            unsigned colors=0;for(int j=0;j<15;++j)if(solver.val(side.color[j])>0)colors|=1u<<j;
            std::cout<<colors;
            for(const auto& family:side.topology){U state=0;for(int f=0;f<64;++f)if(solver.val(family[f])>0)state|=unit(f);std::cout<<' '<<state;}
            std::cout<<'\n';
        }
        return status==10||status==20?0:1;
    }
};
int main(int argc,char** argv) {
    if(argc!=6)throw std::runtime_error("supply edge mask, rooted shape, two interior sizes and profiles");
    setup(false);Obstructions problem(std::stoi(argv[1]));problem.prepare();problem.structure(argv[2]);
    return problem.run(argv[5],std::stoi(argv[3]),std::stoi(argv[4]));
}
