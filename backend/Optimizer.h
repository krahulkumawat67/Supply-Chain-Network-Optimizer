#ifndef OPTIMIZER_H
#define OPTIMIZER_H
#include "Network.h"
#include <queue>
#include <unordered_map>
#include <climits>
#include <cmath>
struct Scenario{double demandMultiplier=1.0,supplyMultiplier=1.0;vector<int>closedRoutes,closedLocations;};
struct RouteFlow{int routeId,source,destination,cost,capacity,allocated;};
struct Bottleneck{string kind;int id,used,limit;};
struct OptimizationResult{
 bool valid=false;int totalDemand=0,totalFlow=0,totalCost=0,transportCost=0,handlingCost=0;
 vector<RouteFlow>flows;unordered_map<int,int>inflow,outflow;vector<Bottleneck>bottlenecks;
 int unfulfilled()const{return totalDemand-totalFlow;}
};
class MinCostFlowOptimizer{
 enum Kind{ROUTE_EDGE,SUPPLY_EDGE,STOCK_EDGE,THROUGHPUT_EDGE,DEMAND_EDGE,REVERSE_EDGE};
 struct Edge{int to,rev,cap,orig,cost;Kind kind;int ref;};
 using Graph=vector<vector<Edge>>;
 static void addEdge(Graph&g,int u,int v,int cap,int cost,Kind k,int ref){int a=g[u].size(),b=g[v].size();g[u].push_back({v,b,cap,cap,cost,k,ref});g[v].push_back({u,a,0,0,-cost,REVERSE_EDGE,ref});}
 static bool has(const vector<int>&v,int x){return find(v.begin(),v.end(),x)!=v.end();}
 OptimizationResult last;
public:
 OptimizationResult solve(const SupplyChainNetwork&net,const Scenario&sc=Scenario())const{
  OptimizationResult r;unordered_map<int,int>in,out;int n=1;
  for(auto&l:net.getLocations()){in[l->getId()]=n++;out[l->getId()]=dynamic_cast<Warehouse*>(l.get())?n++:in[l->getId()];}
  int src=0,sink=n++;Graph g(n);
  auto scale=[](int v,double m){return max(0,(int)llround(v*m));};
  for(auto&l:net.getLocations()){int id=l->getId();if(has(sc.closedLocations,id))continue;
   if(auto*f=dynamic_cast<Factory*>(l.get()))addEdge(g,src,in[id],scale(f->getCapacity(),sc.supplyMultiplier),0,SUPPLY_EDGE,id);
   else if(auto*w=dynamic_cast<Warehouse*>(l.get())){if(w->getStock()>0)addEdge(g,src,in[id],w->getStock(),0,STOCK_EDGE,id);addEdge(g,in[id],out[id],w->getCapacity(),w->getHandlingCost(),THROUGHPUT_EDGE,id);}
   else if(auto*s=dynamic_cast<RetailStore*>(l.get())){int d=scale(s->getDemand(),sc.demandMultiplier);r.totalDemand+=d;addEdge(g,in[id],sink,d,0,DEMAND_EDGE,id);}
  }
  for(auto&x:net.getRoutes())if(x.isActive()&&!has(sc.closedRoutes,x.getId())&&!has(sc.closedLocations,x.getSource())&&!has(sc.closedLocations,x.getDestination()))addEdge(g,out[x.getSource()],in[x.getDestination()],x.getCapacity(),x.getCost(),ROUTE_EDGE,x.getId());
  while(true){
   vector<int>d(n,INT_MAX),pn(n,-1),pe(n,-1);vector<char>qed(n,0);queue<int>q;d[src]=0;q.push(src);
   while(!q.empty()){int u=q.front();q.pop();qed[u]=0;for(int j=0;j<(int)g[u].size();j++){auto&e=g[u][j];if(e.cap>0&&d[u]!=INT_MAX&&d[u]+e.cost<d[e.to]){d[e.to]=d[u]+e.cost;pn[e.to]=u;pe[e.to]=j;if(!qed[e.to])q.push(e.to),qed[e.to]=1;}}}
   if(d[sink]==INT_MAX)break;int f=INT_MAX;for(int v=sink;v!=src;v=pn[v])f=min(f,g[pn[v]][pe[v]].cap);
   for(int v=sink;v!=src;v=pn[v]){auto&e=g[pn[v]][pe[v]];e.cap-=f;g[v][e.rev].cap+=f;}r.totalFlow+=f;r.totalCost+=f*d[sink];
  }
  unordered_map<int,int>used;for(auto&es:g)for(auto&e:es)if(e.kind==ROUTE_EDGE)used[e.ref]=e.orig-e.cap;
  for(auto&x:net.getRoutes()){int a=used[x.getId()];r.flows.push_back({x.getId(),x.getSource(),x.getDestination(),x.getCost(),x.getCapacity(),a});r.outflow[x.getSource()]+=a;r.inflow[x.getDestination()]+=a;r.transportCost+=a*x.getCost();}
  r.handlingCost=r.totalCost-r.transportCost;
  if(r.unfulfilled()>0){vector<char>reach(n,0);queue<int>q;reach[src]=1;q.push(src);while(!q.empty()){int u=q.front();q.pop();for(auto&e:g[u])if(e.cap>0&&!reach[e.to])reach[e.to]=1,q.push(e.to);}
   for(int u=0;u<n;u++)if(reach[u])for(auto&e:g[u])if(!reach[e.to]&&e.orig>0&&e.kind!=DEMAND_EDGE){string k=e.kind==ROUTE_EDGE?"route":e.kind==SUPPLY_EDGE?"factory":e.kind==STOCK_EDGE?"stock":"warehouse";r.bottlenecks.push_back({k,e.ref,e.orig-e.cap,e.orig});}}
  r.valid=true;return r;
 }
 void optimize(const SupplyChainNetwork&n,bool verbose=true){last=solve(n);if(verbose)cout<<"Delivered "<<last.totalFlow<<"/"<<last.totalDemand<<" | Total cost Rs."<<last.totalCost<<endl;}
 bool hasResults()const{return last.valid;}const OptimizationResult&result()const{return last;}
};
#endif
