#ifndef NETWORK_H
#define NETWORK_H
#include <fstream>
#include <iomanip>
#include <vector>
#include <memory>
#include <algorithm>
#include "Models.h"
#include "Route.h"
class SupplyChainNetwork{
    vector<unique_ptr<Location>> locations; vector<Route> routes;
    int nextId=1,nextRouteId=1; bool verbose=true;
    void say(const string&s)const{if(verbose)cout<<s<<endl;}
    bool nameOk(const string&n)const{if(n.empty()||n.size()>40)return false;for(auto&l:locations)if(l->getName()==n)return false;return true;}
    int put(unique_ptr<Location> p){int id=p->getId();nextId=max(nextId,id+1);locations.push_back(std::move(p));return id;}
public:
    void setVerbose(bool v){verbose=v;}
    Location* find(int id)const{for(auto&l:locations)if(l->getId()==id)return l.get();return nullptr;}
    Route* findRoute(int id){for(auto&r:routes)if(r.getId()==id)return &r;return nullptr;}
    int addFactory(string n,int c){if(c<=0||!nameOk(n))return 0;return put(make_unique<Factory>(nextId,n,c));}
    int addWarehouse(string n,int c,int stock=0,int handling=0){if(c<=0||stock<0||stock>c||handling<0||!nameOk(n))return 0;return put(make_unique<Warehouse>(nextId,n,c,stock,handling));}
    int addRetailStore(string n,int d){if(d<=0||!nameOk(n))return 0;return put(make_unique<RetailStore>(nextId,n,d));}
    bool rename(int id,const string&n){auto*l=find(id);if(!l||n.empty()||n.size()>40)return false;for(auto&x:locations)if(x->getId()!=id&&x->getName()==n)return false;l->setName(n);return true;}
    bool removeLocation(int id){auto it=find_if(locations.begin(),locations.end(),[&](auto&l){return l->getId()==id;});if(it==locations.end())return false;locations.erase(it);routes.erase(remove_if(routes.begin(),routes.end(),[&](const Route&r){return r.getSource()==id||r.getDestination()==id;}),routes.end());return true;}
    int addRoute(int s,int d,int c,int cap,bool active=true){
        auto*from=find(s);auto*to=find(d);if(!from||!to||s==d||c<0||cap<=0)return 0;
        bool valid=(dynamic_cast<Factory*>(from)&&dynamic_cast<Warehouse*>(to))||(dynamic_cast<Warehouse*>(from)&&dynamic_cast<RetailStore*>(to));
        if(!valid)return 0;for(auto&r:routes)if(r.getSource()==s&&r.getDestination()==d)return 0;
        Route r(s,d,c,cap);r.setId(nextRouteId++);r.setActive(active);routes.push_back(r);return r.getId();
    }
    bool removeRoute(int id){auto it=find_if(routes.begin(),routes.end(),[&](const Route&r){return r.getId()==id;});if(it==routes.end())return false;routes.erase(it);return true;}
    void displayNetwork()const{for(auto&l:locations)l->display();}
    void displayRoutes()const{for(auto&r:routes)r.display();}
    void displayAdjacencyList()const{for(auto&l:locations){cout<<l->getName()<<": ";for(auto&r:routes)if(r.getSource()==l->getId()){auto*d=find(r.getDestination());if(d)cout<<d->getName()<<", ";}cout<<endl;}}
    void displaySummary()const{int f=0,w=0,s=0,cap=0,dem=0;for(auto&l:locations){if(auto*x=dynamic_cast<Factory*>(l.get())){f++;cap+=x->getCapacity();}else if(dynamic_cast<Warehouse*>(l.get()))w++;else if(auto*x=dynamic_cast<RetailStore*>(l.get())){s++;dem+=x->getDemand();}}cout<<"Factories "<<f<<" Warehouses "<<w<<" Stores "<<s<<" Routes "<<routes.size()<<" Production "<<cap<<" Demand "<<dem<<endl;}
    const vector<unique_ptr<Location>>&getLocations()const{return locations;} const vector<Route>&getRoutes()const{return routes;}
    bool saveToFile(string path)const{ofstream f(path);if(!f)return false;for(auto&l:locations){if(auto*x=dynamic_cast<Factory*>(l.get()))f<<"F "<<x->getId()<<" "<<quoted(x->getName())<<" "<<x->getCapacity()<<"\n";else if(auto*x=dynamic_cast<Warehouse*>(l.get()))f<<"W "<<x->getId()<<" "<<quoted(x->getName())<<" "<<x->getCapacity()<<" "<<x->getStock()<<" "<<x->getHandlingCost()<<"\n";else if(auto*x=dynamic_cast<RetailStore*>(l.get()))f<<"S "<<x->getId()<<" "<<quoted(x->getName())<<" "<<x->getDemand()<<"\n";}for(auto&r:routes)f<<"R "<<r.getSource()<<" "<<r.getDestination()<<" "<<r.getCost()<<" "<<r.getCapacity()<<" "<<r.isActive()<<"\n";return true;}
    bool loadFromFile(string path){ifstream f(path);if(!f)return false;locations.clear();routes.clear();nextId=nextRouteId=1;char t;while(f>>t){int id,a,b,c,d;string n;if(t=='F'){if(!(f>>id>>quoted(n)>>a))return false;put(make_unique<Factory>(id,n,a));}else if(t=='W'){if(!(f>>id>>quoted(n)>>a>>b>>c))return false;put(make_unique<Warehouse>(id,n,a,b,c));}else if(t=='S'){if(!(f>>id>>quoted(n)>>a))return false;put(make_unique<RetailStore>(id,n,a));}else if(t=='R'){if(!(f>>a>>b>>c>>d>>id))return false;addRoute(a,b,c,d,id!=0);}else return false;}return true;}
};
#endif
