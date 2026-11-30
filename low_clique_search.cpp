// Synthesize the exterior of four mutually adjacent degree-five vertices.
// Hall's theorem forces their port pairs to use one common rainbow pair
// in every five-coloring of that exterior.
#define SYNTHESIS_LIBRARY
#include "twin_synthesis.cpp"

class LowClique : public Synthesis {
    void other_orientation(int n,int m,int i,int j) {
        std::vector<std::array<int,5>> color(n);
        for(int v=0;v<n;++v) {
            std::vector<int> row;
            for(int c=0;c<5;++c) {color[v][c]=++last_var;row.push_back(last_var);}
            clause(row);
            for(int c=0;c<5;++c) for(int d=0;d<c;++d) clause({-row[c],-row[d]});
            if(v<2*m) for(int c=2;c<5;++c) clause({-row[c]});
        }
        for(int k=0;k<m;++k) for(int c=0;c<2;++c) clause({-color[k][c],-color[m+k][c]});
        clause({color[i][0]});clause({color[j][1]});
        for(size_t l=1;l<variables.size();++l) {
            auto [u,v]=variables[l];
            for(int c=0;c<5;++c) clause({-int(l),-color[u][c],-color[v][c]});
        }
    }
public:
    LowClique(const std::array<int,5>& sizes,bool repeat) {
        int m=repeat?3:4,n=std::accumulate(sizes.begin(),sizes.end(),0);
        if(sizes[0]<m || sizes[1]<m || n+4>max_vertices ||
           *std::min_element(sizes.begin(),sizes.end())<1) throw std::runtime_error("bad class sizes");
        fixed.n=n+4;planted.resize(n);
        for(int i=0;i<m;++i) {
            blocks[0].push_back(i);blocks[1].push_back(i+m);planted[i+m]=1;
        }
        int next=2*m;
        for(int c=0;c<5;++c) while(int(blocks[c].size())<sizes[c]) {
            planted[next]=c;blocks[c].push_back(next++);
        }
        for(int j=0;j<4;++j) {
            for(int k=0;k<j;++k) join_edge(fixed,n+j,n+k);
            int index=repeat?std::max(0,j-1):j;
            join_edge(fixed,n+j,index);join_edge(fixed,n+j,m+index);
        }
        host=fixed;
        for(int v=1;v<n;++v) for(int u=0;u<v;++u) {
            if(planted[v]==planted[u] || (v<2*m && u%m!=v%m)) continue;
            ids[u][v]=ids[v][u]=variables.size();variables.emplace_back(u,v);join_edge(host,u,v);
        }
        last_var=variables.size()-1;
        for(int v=0;v<n;++v) {
            std::vector<int> allowed;
            for(int u=0;u<n;++u) if(ids[u][v]) allowed.push_back(ids[u][v]);
            at_least(allowed,5-count(fixed.a[v]));
        }
        exclude_cliques(0,bit(n+4)-1,5);
        for(int i=0;i<m;++i) kempe_cuts(i,m+i,0,1);
        for(int c=0;c<2;++c) for(int d=2;d<5;++d)
            for(int j=1;j<m;++j) kempe_cuts(c*m,c*m+j,c,d);
        for(int i=0;i<m;++i) for(int j=0;j<i;++j) other_orientation(n,m,i,j);
        for(int run=0;run<24;++run) {
            std::vector<int> perm(n);std::iota(perm.begin(),perm.end(),0);
            if(run) {
                std::vector<int> p(m);std::iota(p.begin(),p.end(),0);
                std::shuffle(p.begin()+repeat,p.end(),rng);
                for(int i=0;i<m;++i) {perm[i]=p[i];perm[m+i]=m+p[i];}
                for(int c=0;c<5;++c) {
                    auto extra=blocks[c];auto start=extra.begin()+(c<2?m:0);
                    std::shuffle(start,extra.end(),rng);
                    for(size_t k=start-extra.begin();k<extra.size();++k) perm[blocks[c][k]]=extra[k];
                }
            }
            std::vector<int> map(variables.size());
            for(size_t k=1;k<variables.size();++k) {
                auto [u,v]=variables[k];map[k]=ids[perm[u]][perm[v]];
                if(!map[k]) throw std::runtime_error("non-invariant edge set");
            }
            actions.push_back(std::move(map));
        }
    }
};
int main(int argc,char** argv) {
    if(argc!=9) throw std::runtime_error("supply five class sizes, repeat 0/1, seed, limit");
    std::array<int,5> sizes;for(int i=0;i<5;++i) sizes[i]=std::stoi(argv[i+1]);
    rng.seed(std::stoull(argv[7]));
    return LowClique(sizes,std::stoi(argv[6])).run(std::stoi(argv[8]));
}
