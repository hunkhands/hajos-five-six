#pragma once
#include "certified_graph.hpp"

class SmallColoring {
    const Matrix& adj;
    const int n, limit;
    std::array<Mask,5> classes{};
    bool assign(Mask left, int used) {
        if (!left) return true;
        int best=-1, best_score=-1;
        Mask choices=0;
        for (Mask pending=left; pending; pending &= pending-1) {
            int v=first(pending);
            Mask allowed=0;
            for (int c=0; c<std::min(limit,used+1); ++c) if (!(adj[v] & classes[c])) allowed |= bit(c);
            if (!allowed) return false;
            int score=32*(5-count(allowed))+count(adj[v]&left);
            if (score>best_score) { best_score=score; best=v; choices=allowed; }
        }
        for (; choices; choices &= choices-1) {
            int c=first(choices);
            classes[c] |= bit(best);
            if (assign(left ^ bit(best),std::max(used,c+1))) return true;
            classes[c] ^= bit(best);
        }
        return false;
    }
    bool complete(Mask fixed,int used) {
        Mask all=bit(n)-1;
        Mask live=all;
        std::vector<int> restore;
        for(bool changed=true;changed;) {
            changed=false;
            for(Mask s=live&~fixed;s;s&=s-1) {
                int v=first(s);
                if(count(adj[v]&live)>=limit) continue;
                live^=bit(v);restore.push_back(v);changed=true;
            }
        }
        // Components can be solved independently once the precolored
        // vertices are removed. An earlier component never needs recoloring.
        Mask left=live&~fixed;
        while(left) {
            Mask component=left&-left,frontier=component;
            while(frontier) {
                Mask neighbors=0;
                for(Mask s=frontier;s;s&=s-1) neighbors|=adj[first(s)];
                frontier=neighbors&left&~component;component|=frontier;
            }
            if(!assign(component,used)) return false;
            while(used<limit && classes[used]) ++used;
            left&=~component;
        }
        for(auto i=restore.rbegin();i!=restore.rend();++i) {
            int c=0;
            while(c<limit && (adj[*i]&classes[c])) ++c;
            if(c==limit) throw std::runtime_error("low-degree coloring extension failed");
            classes[c]|=bit(*i);
        }
        Mask seen=0;
        for (Mask block:classes) {
            if (block & seen) throw std::runtime_error("repeated colored vertex");
            seen |= block;
            for (Mask m=block; m; m &= m-1)
                if (adj[first(m)] & block) throw std::runtime_error("improper coloring");
        }
        if (seen!=all) throw std::runtime_error("incomplete coloring");
        return true;
    }
public:
    SmallColoring(const Matrix& matrix, int n, int limit=5) : adj(matrix), n(n), limit(limit) {
        if(limit<1 || limit>5) throw std::runtime_error("unsupported color count");
    }
    bool find() {return complete(0,0);}
    bool precolored(const std::array<int,4>& labels) {
        if(n<4) throw std::runtime_error("four boundary vertices required");
        int used=0;
        for(int i=0;i<4;++i) {
            int c=labels[i];
            if(c<0 || c>used || c>=limit) throw std::runtime_error("invalid color partition");
            if(classes[c]&adj[i]) return false;
            classes[c]|=bit(i);used=std::max(used,c+1);
        }
        return complete(15,used);
    }
    Mask class_of(int vertex) const {
        for (Mask block : classes) if (block & bit(vertex)) return block;
        throw std::runtime_error("vertex has no assigned color");
    }
};
