#pragma once
#include "small_subdivision.hpp"
#include <vector>

struct PathChoice {Mask inside;std::string order;};
class Linkages {
    const Graph& g;
    int k;
    Mask all;
    std::array<Mask,max_vertices> compatible{};
    std::array<std::vector<PathChoice>,15> choices;
    std::array<std::string,15> answers;
    int missing=0;
    std::string result="?";
    void cuts(int start,int left,Mask deleted) {
        if(left) {
            for(int v=start;v+left<=g.n;++v) cuts(v+1,left-1,deleted|bit(v));
            return;
        }
        Mask rest=all^deleted;
        while(rest) {
            Mask component=rest&-rest,front=component;
            while(front) {
                Mask more=0;for(Mask s=front;s;s &= s-1) more|=g.neighbors[first(s)];
                front=more&rest&~component;component|=front;
            }
            rest &= ~component;
            if(rest) for(Mask s=component;s;s &= s-1) compatible[first(s)] &= ~rest;
            if(rest) for(Mask s=rest;s;s &= s-1) compatible[first(s)] &= ~component;
        }
    }
    void paths(int index,int current,int target,Mask next,Mask used,int budget,std::string& path) {
        if(g.neighbors[current]&bit(target)) {choices[index].push_back({used,path});return;}
        if(!budget) return;
        for(Mask s=g.neighbors[current]&next;s;s &= s-1) {
            int v=first(s);path.push_back(char('A'+v));
            paths(index,v,target,next&~g.neighbors[current],used|bit(v),budget-1,path);
            path.pop_back();
        }
    }
    bool pack(Mask needed,Mask free) {
        if(!needed) return true;
        int best=-1,fewest=100000000;int min_total=0;
        for(Mask s=needed;s;s &= s-1) {
            int i=first(s),count_fits=0,shortest=max_vertices+1;
            for(const auto& p:choices[i]) if(!(p.inside&~free)) {
                ++count_fits;shortest=std::min(shortest,count(p.inside));
            }
            if(!count_fits) return false;
            min_total+=shortest;
            if(count_fits<fewest) {fewest=count_fits;best=i;}
        }
        if(min_total>count(free)) return false;
        for(const auto& p:choices[best]) if(!(p.inside&~free) &&
             pack(needed^bit(best),free^p.inside)) {answers[best]=p.order;return true;}
        return false;
    }
    bool test(Mask q) {
        Mask free=all^q;std::vector<std::pair<int,int>> absent;
        for(Mask s=q;s;s &= s-1) for(Mask t=(s&(s-1))&~g.neighbors[first(s)];t;t &= t-1)
            absent.emplace_back(first(s),first(t));
        missing=absent.size();if(missing>count(free)) return false;
        for(int i=0;i<missing;++i) {
            choices[i].clear();std::string route;
            paths(i,absent[i].first,absent[i].second,free,0,count(free)-missing+1,route);
            if(choices[i].empty()) return false;
            std::sort(choices[i].begin(),choices[i].end(),[](const auto& a,const auto& b){return a.order.size()<b.order.size();});
        }
        if(!pack(bit(missing)-1,free)) return false;
        result.clear();for(Mask s=q;s;s &= s-1) result.push_back(char('A'+first(s)));
        for(int i=0;i<missing;++i) result+=answers[i]+".";
        return true;
    }
    bool choose(Mask q,Mask possible,int need) {
        if(!need) return test(q);
        while(count(possible)>=need) {
            int v=first(possible);possible^=bit(v);
            if(choose(q|bit(v),possible&compatible[v],need-1)) return true;
        }
        return false;
    }
public:
    Linkages(const Graph& graph,int level):g(graph),k(level),all(bit(g.n)-1) {compatible.fill(all);}
    std::string solve() {
        Mask eligible=0;for(int v=0;v<g.n;++v) if(count(g.neighbors[v])>=k-1) eligible|=bit(v);
        if(count(eligible)<k) return "?";
        // Every separator of smaller order can be enlarged to k-2 vertices
        // still avoiding any surviving separated pair.
        cuts(0,k-2,0);choose(0,eligible,k);return result;
    }
};

