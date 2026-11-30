#pragma once
// Graph operations and independently checked models for the two critical-graph searches.
#ifndef HAJOS_MAX_VERTICES
#define HAJOS_MAX_VERTICES 30
#endif
#include "five_coloring.hpp"
#include <fstream>
#include <numeric>
#include <random>
#ifdef HAJOS_INCREMENTAL_COLORS
#include "cadical.hpp"
#endif

using Edge=std::pair<int,int>;
struct State { Matrix a{};int n=0; };
std::mt19937_64 rng;
int draw(int n) {return std::uniform_int_distribution<int>(0,n-1)(rng);}
void join_edge(State& g,int u,int v) {
    if(u==v) throw std::runtime_error("loop");
    g.a[u] |= bit(v);g.a[v] |= bit(u);
}
void cut(State& g,int u,int v) {g.a[u] &= ~bit(v);g.a[v] &= ~bit(u);}
std::vector<Edge> pairs(const State& g,bool adjacent) {
    std::vector<Edge> out;
    for(int j=1;j<g.n;++j) for(int i=0;i<j;++i)
        if(bool(g.a[i]&bit(j))==adjacent) out.emplace_back(i,j);
    return out;
}
State from_record(const std::string& s) {
    Graph g(s); return State{g.neighbors,g.n};
}
State project(const State& g,const std::vector<int>& label,int n) {
    State out;out.n=n;
    for(auto [u,v]:pairs(g,true))
        if(label[u]>=0 && label[v]>=0) join_edge(out,label[u],label[v]);
    return out;
}
State shuffle_labels(const State& g) {
    std::vector<int> labels(g.n);std::iota(labels.begin(),labels.end(),0);
    std::shuffle(labels.begin(),labels.end(),rng);
    return project(g,labels,g.n);
}
State identify(const State& g,int u,int v) {
    if(g.a[u]&bit(v)) throw std::runtime_error("adjacent fold");
    if(u>v) std::swap(u,v);
    std::vector<int> labels(g.n);
    for(int i=0;i<g.n;++i) labels[i]=i==v?u:i-(i>v);
    return project(g,labels,g.n-1);
}
State criticalize(State g, std::vector<Edge> order) {
#ifdef HAJOS_INCREMENTAL_COLORS
    CaDiCaL::Solver solver;
    auto value=[](int v,int c){return 5*v+c+1;};
    for(int v=0;v<g.n;++v) {
        for(int c=0;c<5;++c) solver.add(value(v,c));
        solver.add(0);
        for(int a=0;a<5;++a) for(int b=0;b<a;++b) {
            solver.add(-value(v,a));solver.add(-value(v,b));solver.add(0);
        }
    }
    solver.add(value(0,0));solver.add(0);
    std::vector<bool> present(order.size(),true);
    auto selector=[&](size_t i){return 5*g.n+1+int(i);};
    for(size_t i=0;i<order.size();++i) {
        auto [u,v]=order[i];
        for(int c=0;c<5;++c) {
            solver.add(-selector(i));solver.add(-value(u,c));solver.add(-value(v,c));solver.add(0);
        }
    }
    for(size_t proposed=0;proposed<order.size();++proposed) if(present[proposed]) {
        for(size_t i=0;i<order.size();++i) if(i!=proposed && present[i]) solver.assume(selector(i));
        int result=solver.solve();
        if(result==10) continue;
        if(result!=20) throw std::runtime_error("critical coloring search interrupted");
        // Only the assumptions in this unsatisfiable core are needed to
        // keep six colors necessary. Discard the other edges together.
        for(size_t i=0;i<order.size();++i) if(present[i] && (i==proposed || !solver.failed(selector(i)))) {
            present[i]=false;cut(g,order[i].first,order[i].second);
        }
    }
#else
    for(auto [u,v]:order) {
        cut(g,u,v);
        if(SmallColoring(g.a,g.n).find()) join_edge(g,u,v);
    }
#endif
    int size=0;std::vector<int> label(g.n,-1);
    for(int i=0;i<g.n;++i) if(g.a[i]) label[i]=size++;
    return project(g,label,size);
}
State compose(const State& a,const State& b,bool ore) {
    auto ae=pairs(a,true),be=pairs(b,true);
    auto aedge=ae[draw(ae.size())],bedge=be[draw(be.size())];
    int u=aedge.first,v=aedge.second,h=bedge.first,j=bedge.second;
    if(draw(2)) std::swap(h,j);
    if(draw(2)) std::swap(u,v);
    State out=a;out.n=a.n+b.n-1;cut(out,u,v);
    auto mapb=[&](int s){return s==h?u:a.n+s-(s>h);};
    if(!ore) {
        for(auto [p,q]:be) if(!(p==h && q==j) && !(p==j && q==h)) join_edge(out,mapb(p),mapb(q));
        join_edge(out,v,mapb(j));
    } else {
        Mask support=b.a[h],side=0;
        do {side=Mask(rng())&support;} while(!side || side==support);
        for(auto [p,q]:be) {
            if(p==h || q==h) {
                int s=(p==h?q:p);
                join_edge(out,(side&bit(s))?u:v,mapb(s));
            } else join_edge(out,mapb(p),mapb(q));
        }
    }
    return out;
}
struct Model {
    std::string proof;
    std::vector<std::vector<int>> routes;
    std::vector<Edge> used;
    Mask vertices=0;
    int interiors=0;
};
Model decode_model(const State& g,int k,const std::string& proof) {
    Model m;m.proof=proof;
    if(m.proof=="?") return m;
    size_t pos=k;
    for(int i=0;i<k;++i) for(int j=i+1;j<k;++j) {
        int u=m.proof[i]-'A',v=m.proof[j]-'A';
        std::vector<int> path{u};
        if(!(g.a[u]&bit(v))) {
            while(m.proof.at(pos)!='.') {path.push_back(m.proof[pos++]-'A');++m.interiors;}
            ++pos;
        }
        path.push_back(v);
        for(int p:path) m.vertices |= bit(p);
        for(size_t l=1;l<path.size();++l) m.used.emplace_back(std::min(path[l-1],path[l]),std::max(path[l-1],path[l]));
        m.routes.push_back(std::move(path));
    }
    if(pos!=m.proof.size()) throw std::runtime_error("bad certificate");
    return m;
}
Model read_model(const State& g,bool exhaustive) {
    return decode_model(g,6,checked_proof(g.a,g.n,6,exhaustive));
}
