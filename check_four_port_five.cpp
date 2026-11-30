#define FOUR_PORT_FIVE_LIBRARY
#include "four_port_five.cpp"
#include <random>
unsigned color_direct(const Local& g,int n,const Four& roots) {
    std::array<int,10> v{};unsigned out=0;Labels rr(roots.begin(),roots.end());
    auto visit=[&](auto&& self,int pos,int used)->void {
        if(pos==n){Labels p(v.begin(),v.begin()+n);out|=1u<<restrict_colors(p,rr);return;}
        for(int c=0;c<std::min(4,used+1);++c){
            bool ok=true;for(int j=0;j<pos;++j)if((g[pos]&(1<<j)) && v[j]==c)ok=false;
            if(ok){v[pos]=c;self(self,pos+1,std::max(used,c+1));}
        }
    };
    visit(visit,0,0);return out;
}
int main() {
    setup(false);std::mt19937 random(927435);
    std::array<Junction5,3> j{Junction5(0),Junction5(1),Junction5(2)};
    int no_model=0,no_color=0;
    for(int sample=0;sample<2400;++sample) {
        auto& shape=j[sample%3];int x=random()%3,y=random()%3;
        while(shape.n+x+y>8) {if(y)--y;else --x;}
        std::array<Local,2> sub{};Local whole{};
        int n=shape.n;
        for(int side=0;side<2;++side) {
            int extra=side?y:x;const Four& b=side?shape.b:shape.a;
            std::array<int,6> map{};std::copy(b.begin(),b.end(),map.begin());
            for(int k=0;k<extra;++k)map[4+k]=n++;
            int density=20+random()%76;
            for(int v=0;v<4+extra;++v)for(int u=0;u<v;++u)if(int(random()%100)<density) {
                add_link(sub[side],u,v);add_link(whole,map[u],map[v]);
            }
        }
        Piece5 a{color_direct(sub[0],4+x,initial),bare_metrics(sub[0],4+x)};
        Piece5 b{color_direct(sub[1],4+y,initial),bare_metrics(sub[1],4+y)};
        Piece5 out;shape.combine(Oriented5(a,0),Oriented5(b,0),out,true);
        Local reordered{};std::array<int,9> relabel{};int used=0,k=0;
        for(int v:shape.c){relabel[v]=k++;used|=1<<v;}
        for(int s=((1<<n)-1)^used;s;s&=s-1)relabel[first(s)]=k++;
        for(int v=0;v<n;++v)for(int u=0;u<v;++u)if(whole[v]&(1<<u))add_link(reordered,relabel[v],relabel[u]);
        Piece5 direct{color_direct(whole,n,shape.c),bare_metrics(reordered,n)};
        if(out.key()!=direct.key()) {std::cerr<<"disagreement at "<<sample<<"\n";return 1;}
        no_model+=!(direct.k.danger&1);no_color+=!direct.color;
    }
    std::cout<<"agreed on 2400 full profiles, no subdivision="<<no_model<<" no coloring="<<no_color<<"\n";
}
