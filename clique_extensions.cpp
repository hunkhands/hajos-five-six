// Search all incidences from a fixed core to disjoint prescribed cliques.
// Hall's condition gives one constraint for every coloring of the core.
#define SYNTHESIS_LIBRARY
#include "twin_synthesis.cpp"
#include <map>

class CliqueExtensions : public Synthesis {
    int k,q,m;
    bool low_tree=false;
    bool vary_core=false;
    std::vector<int> ranks,types;
    std::vector<std::vector<int>> parts;
    std::map<std::pair<int,Mask>,int> hits;
    std::set<std::vector<Mask>> palettes;

    int hit(int v,Mask group) {
        auto key=std::make_pair(v,group);
        if(auto it=hits.find(key);it!=hits.end())return it->second;
        int id=++last_var;std::vector<int> options{-id};
        for(Mask s=group;s;s&=s-1) {
            int edge=ids[v][first(s)];options.push_back(edge);
            if(low_tree)clause({-edge,id});
        }
        clause(options);hits[key]=id;return id;
    }
    // A terminal clique or odd cycle with identical private lists blocks
    // the center precisely on the colors of that list. In a bad degree-list
    // assignment the block lists partition the available list at the center.
    void tree_condition(const std::vector<Mask>& groups,int guard) {
        auto require=[&](std::vector<int> literals){if(guard)literals.push_back(-guard);clause(literals);};
        std::vector<std::vector<int>> at_center(q);
        for(size_t j=0;j<parts.size();++j) {
            std::vector<int> in,out;
            for(int c=0;c<q;++c) {
                int flag=++last_var;in.push_back(flag);out.push_back(-flag);
                for(int earlier:at_center[c])clause({-earlier,-flag});
                at_center[c].push_back(flag);
                for(int v:parts[j]){int h=hit(v,groups[c]);require({flag,h});require({-flag,-h});}
            }
            at_least(in,ranks[j]);at_least(out,q-ranks[j]);
        }
        for(int c=0;c<q;++c) {
            int h=hit(m,groups[c]);auto options=at_center[c];options.push_back(h);require(options);
            for(int flag:at_center[c])require({-flag,-h});
        }
    }
    void block_coloring(const SmallColoring& cert) {
        Mask base_mask=bit(m)-1,remaining=base_mask;
        std::vector<Mask> groups;
        while(remaining) {
            Mask group=cert.class_of(first(remaining))&base_mask;
            groups.push_back(group);remaining&=~group;
        }
        groups.resize(q);std::sort(groups.begin(),groups.end());
        if(!palettes.insert(groups).second)throw std::runtime_error("previously excluded base coloring");
        if(low_tree){
            int guard=0;
            if(vary_core) {
                guard=++last_var;std::vector<int> broken{guard};
                for(Mask group:groups)for(Mask a=group;a;a&=a-1)for(Mask b=a&(a-1);b;b&=b-1)
                    if(int e=ids[first(a)][first(b)])broken.push_back(e);
                clause(broken);
            }
            tree_condition(groups,guard);++colors;return;
        }
        std::vector<int> alternatives;
        for(const auto& part:parts) {
            for(int sub=1;sub<(1<<part.size());++sub) {
                int needed=q-count(sub)+1;
                for(int cs=1;cs<(1<<q);++cs)if(count(cs)==needed) {
                    bool possible=true;
                    for(int b=cs;b;b&=b-1)if(!groups[first(b)])possible=false;
                    if(!possible)continue;
                    int witness=++last_var;alternatives.push_back(witness);
                    for(int a=sub;a;a&=a-1)for(int b=cs;b;b&=b-1)
                        clause({-witness,hit(part[first(a)],groups[first(b)])});
                }
            }
        }
        clause(alternatives);++colors;
    }
    void forbidden_stars(const State& core) {
        if(m>14)return;
        for(Mask set=1;set<bit(m);++set)if(count(set)==2||count(set)==q) {
            auto proof=checked_proof(add_vertex(core.a,m,set),m+1,k,false);
            if(proof=="?")continue;
            State with=core;with.a=add_vertex(core.a,m,set);++with.n;
            auto model=decode_model(with,k,proof);Mask demand=0;
            for(auto [u,v]:model.used){if(v==m)demand|=bit(u);if(u==m)demand|=bit(v);}
            if(!demand){clause({});return;}
            for(const auto& part:parts)for(int v:part) {
                std::vector<int> cut;
                for(Mask s=demand;s;s&=s-1)cut.push_back(-ids[v][first(s)]);
                clause(cut);
            }
        }
    }
public:
    CliqueExtensions(const State& core,int target,const std::string& sizes,int copies,bool minimal)
        :k(target),q(k-1),m(core.n) {
        fixed=core;
        vary_core=!sizes.empty()&&sizes.front()=='V';
        low_tree=vary_core||(!sizes.empty()&&sizes.front()=='T');
        SmallColoring planting(core.a,m,q);
        if(vary_core) {
            if(!planting.find())throw std::runtime_error("seed requires too many colors");
            fixed.a={};
        }
        if(low_tree)++fixed.n;
        for(char ch:sizes.substr(low_tree?1:0)) {
            bool cycle=low_tree&&(ch=='c'||ch=='d');
            int n=cycle?(ch=='c'?4:6):ch-'0';
            if(n<1||(!cycle&&n>q)||fixed.n+n>max_vertices)throw std::runtime_error("invalid block");
            std::vector<int> part;
            for(int i=0;i<n;++i) {
                int v=fixed.n++;
                if(cycle){if(i)join_edge(fixed,part.back(),v);}
                else for(int w:part)join_edge(fixed,w,v);
                if(low_tree&&(!cycle||!i||i+1==n))join_edge(fixed,m,v);
                part.push_back(v);
            }
            types.push_back(cycle?-n:n);ranks.push_back(cycle?2:n);
            parts.push_back(part);
        }
        if(low_tree&&count(fixed.a[m])>q)throw std::runtime_error("center degree exceeds low degree");
        host=fixed;
        if(vary_core)for(int v=0;v<m;++v)for(int u=0;u<v;++u)if(!(planting.class_of(u)&bit(v))) {
            join_edge(host,u,v);ids[u][v]=ids[v][u]=++last_var;variables.emplace_back(u,v);
        }
        for(int v=m;v<host.n;++v)for(int u=0;u<m;++u) {
            join_edge(host,u,v);ids[u][v]=ids[v][u]=++last_var;variables.emplace_back(u,v);
        }
        for(int trial=0;trial<=copies;++trial) {
            std::map<int,std::vector<int>> same;
            for(size_t i=0;i<parts.size();++i)same[types[i]].push_back(i);
            std::vector<int> rename(host.n);std::iota(rename.begin(),rename.end(),0);
            for(auto& [size,list]:same) {
                auto dst=list;if(trial)std::shuffle(dst.begin(),dst.end(),rng);
                for(size_t j=0;j<list.size();++j) {
                    auto vertices=parts[dst[j]];
                    if(trial&&size>0)std::shuffle(vertices.begin(),vertices.end(),rng);
                    if(trial&&size<0&&draw(2))std::reverse(vertices.begin(),vertices.end());
                    for(size_t a=0;a<vertices.size();++a)rename[parts[list[j]][a]]=vertices[a];
                }
            }
            std::vector<int> action(variables.size());
            for(size_t e=1;e<variables.size();++e){auto [u,v]=variables[e];action[e]=ids[rename[u]][rename[v]];}
            actions.push_back(std::move(action));
        }
        std::map<int,int> prev;
        for(size_t j=0;j<parts.size();++j) {
            const auto& part=parts[j];
            if(types[j]>0)for(size_t i=1;i<part.size();++i)order_rows(part[i-1],part[i]);
            else order_rows(part.front(),part.back());
            if(prev.count(types[j]))order_rows(prev[types[j]],part.front());
            prev[types[j]]=part.front();
        }
        if(vary_core) {
            Mask remaining=bit(m)-1;
            while(remaining) {
                Mask group=planting.class_of(first(remaining));remaining&=~group;
                for(Mask s=group;s&(s-1);s&=s-1)order_rows(first(s),first(s&(s-1)));
            }
            block_coloring(planting);
        }
        if(low_tree)for(int v=m;v<host.n;++v) {
            int needed=q-count(fixed.a[v]);
            std::vector<int> positive,negative;
            for(int w=0;w<m;++w){positive.push_back(ids[v][w]);negative.push_back(-ids[v][w]);}
            at_least(positive,needed);at_least(negative,m-needed);
        }
        if(minimal) {
            exclude_cliques(0,bit(host.n)-1,k-1);
            for(int v=0;v<host.n;++v) {
                std::vector<int> inc;for(int w=0;w<host.n;++w)if(ids[v][w])inc.push_back(ids[v][w]);
                at_least(inc,q-count(fixed.a[v]));
            }
        }
        if(!vary_core)forbidden_stars(core);
    }
    int search(int cap) {
        for(int t=1;t<=cap;++t) {
            int res=solver.solve();
            if(res==20){std::cerr<<"closed after "<<t-1<<" assignments, palettes="<<colors<<" subdivisions="<<models<<'\n';return 0;}
            if(res!=10)throw std::runtime_error("SAT search interrupted");
            State selected=fixed;
            for(size_t i=1;i<variables.size();++i)if(solver.val(i)>0)join_edge(selected,variables[i].first,variables[i].second);
            SmallColoring coloring(selected.a,selected.n,q);bool yes=coloring.find();
            if(yes)block_coloring(coloring);
            auto model=decode_model(selected,k,checked_proof(selected.a,selected.n,k,!yes));
            if(model.proof!="?") {
                std::vector<int> cut;for(auto [u,v]:model.used)if(ids[u][v])cut.push_back(-ids[u][v]);
                strengthen(cut);++models;
            }else if(!yes){std::cout<<graph6(selected.a,selected.n)<<std::endl;return 3;}
            if(t%1000==0)std::cerr<<"assignments="<<t<<" palettes="<<colors<<" subdivisions="<<models<<'\n';
        }
        std::cerr<<"iteration cutoff\n";return 1;
    }
};
int main(int argc,char** argv) {
    if(argc!=7)throw std::runtime_error("supply k, clique sizes, maximum iterations, symmetry samples, seed and minimal (0 or 1)");
    int k=std::stoi(argv[1]);if(k!=5&&k!=6)throw std::runtime_error("invalid k");
    rng.seed(std::stoull(argv[5]));std::string line;
    while(std::getline(std::cin,line))if(!line.empty()){
        auto g=from_record(line);std::cerr<<"core="<<line<<" cliques="<<argv[2]<<'\n';
        if(CliqueExtensions(g,k,argv[2],std::stoi(argv[4]),std::stoi(argv[6])).search(std::stoi(argv[3]))==3)return 3;
    }
}
