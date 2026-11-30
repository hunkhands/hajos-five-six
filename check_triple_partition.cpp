// Test the support calculation against explicit completions. Randomly relabel
// every prefix while retaining only the distinguished root. A group known
// from the full five-color assignment must remain among the returned supports.
#include "triple_partition.hpp"
#include <numeric>
#include <random>

int main() {
    std::mt19937 random(190761);
    uint64_t cases=0;
    for(int degree=6;degree<=10;++degree) {
        int far=15-degree;
        for(int pairs=std::max(0,far-5);2*pairs<=far;++pairs) {
            int single=far-2*pairs,empty=5-single-pairs;
            std::vector<int> far_group,near_group;
            for(int i=0;i<5;++i) {
                int f=i<empty?0:i<empty+single?1:2;
                far_group.insert(far_group.end(),f,i);
                near_group.insert(near_group.end(),3-f,i);
            }
            for(int trial=0;trial<80;++trial) for(int prefix=0;prefix<degree;++prefix) {
                int n=far+1+prefix;
                std::vector<int> labels(n),group(1,-1);
                std::iota(labels.begin(),labels.end(),0);
                std::shuffle(labels.begin()+1,labels.end(),random);
                group.insert(group.end(),far_group.begin(),far_group.end());
                group.insert(group.end(),near_group.begin(),near_group.begin()+prefix);
                Matrix adj{};
                Mask expected=0;
                for(int v=1;v<n;++v) {
                    if(group[v]==near_group[prefix]) expected|=bit(labels[v]);
                    for(int u=0;u<v;++u) {
                        bool edge=u==0 ? v>far : group[u]!=group[v] && random()%3!=0;
                        if(edge) {adj[labels[v]]|=bit(labels[u]);adj[labels[u]]|=bit(labels[v]);}
                    }
                }
                Graph g(graph6(adj,n));
                auto supports=next_triple_supports(g,degree,pairs);
                if(std::find(supports.begin(),supports.end(),expected)==supports.end())
                    throw std::runtime_error("explicit completion lost under rooted relabeling");
                ++cases;
            }
        }
    }
    std::cout<<cases<<" explicitly extendible relabeled prefixes retained\n";
}
