// Canonical vertex labels for graphs with at most 30 vertices.
#include <stdint.h>
#include "nauty.h"

void hajos_marked_labels(const uint32_t *adj,int n,int u,int v,int *lab) {
    graph src[30],dst[30];
    int ptn[30],orbits[30];
    statsblk stats;
    DEFAULTOPTIONS_GRAPH(options);
    if(n<1 || n>30 || SETWORDSNEEDED(n)!=1) abort();
    EMPTYGRAPH(src,1,n);
    for(int v=1;v<n;++v) for(int u=0;u<v;++u)
        if(adj[v]&((uint32_t)1<<u)) ADDONEEDGE(src,u,v,1);
    options.getcanon=TRUE;
    if(u>=0) {
        if(u>=n || v<0 || v>=n || v==u) abort();
        options.defaultptn=FALSE;
        lab[0]=u;lab[1]=v;int next=2;
        for(int j=0;j<n;++j) if(j!=u && j!=v) lab[next++]=j;
        for(int j=0;j<n;++j) ptn[j]=(j>=2 && j+1<n);
    }
    densenauty(src,lab,ptn,orbits,&options,&stats,1,n,dst);
    if(u>=0 && (lab[0]!=u || lab[1]!=v)) abort();
}

void hajos_canonical_labels(const uint32_t *adj,int n,int *lab) {
    hajos_marked_labels(adj,n,-1,-1,lab);
}
