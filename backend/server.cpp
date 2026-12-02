#include <iostream>
#include <fstream>
#include <string>
#include <fstream>
#include <mutex>
#include <sstream>
#include "httplib.h"
#include "json.hpp"
#include "Network.h"
#include "Optimizer.h"
#include "User.h"
#include "AuditLog.h"
#include "Report.h"

using namespace std;
using json = nlohmann::json;

static SupplyChainNetwork network;
static MinCostFlowOptimizer optimizer;
static AuthManager auth;
static AuditLog auditLog;
static mutex appMutex;
static const string DATA_FILE = "../data/network.txt";
static const string USERS_FILE = "../data/users.txt";
static const string AUDIT_FILE = "../data/audit.log";

static void jsonOut(httplib::Response& res, const json& j, int status=200) {
    res.status=status; res.set_content(j.dump(2), "application/json");
}
static string tokenOf(const httplib::Request& req) {
    if (!req.has_header("Authorization")) return "";
    string h=req.get_header_value("Authorization");
    const string p="Bearer ";
    return h.rfind(p,0)==0 ? h.substr(p.size()) : "";
}
static User* currentUser(const httplib::Request& req) { return auth.fromToken(tokenOf(req)); }
static bool requireUser(const httplib::Request& req, httplib::Response& res, User*& u) {
    u=currentUser(req);
    if(!u){jsonOut(res,{{"error","Authentication required. Please sign in."}},401);return false;}
    return true;
}
static json locationJson(const Location* loc) {
    json x={{"id",loc->getId()},{"name",loc->getName()},{"type",loc->typeName()}};
    if(auto f=dynamic_cast<const Factory*>(loc)) x["capacity"]=f->getCapacity();
    if(auto w=dynamic_cast<const Warehouse*>(loc)){x["capacity"]=w->getCapacity();x["stock"]=w->getStock();x["handlingCost"]=w->getHandlingCost();}
    if(auto s=dynamic_cast<const RetailStore*>(loc)) x["demand"]=s->getDemand();
    return x;
}
static json locationsJson() {
    json a=json::array(); for(const auto& l:network.getLocations()) a.push_back(locationJson(l.get())); return a;
}
static json routesJson(const OptimizationResult* result=nullptr) {
    json a=json::array();
    for(const auto& r:network.getRoutes()){
        int allocated=0;
        if(result) for(const auto& f:result->flows) if(f.routeId==r.getId()){allocated=f.allocated;break;}
        const Location* s=network.find(r.getSource()); const Location* d=network.find(r.getDestination());
        a.push_back({{"id",r.getId()},{"source",r.getSource()},{"destination",r.getDestination()},
          {"sourceName",s?s->getName():"Unknown"},{"destinationName",d?d->getName():"Unknown"},
          {"cost",r.getCost()},{"capacity",r.getCapacity()},{"active",r.isActive()},{"allocated",allocated}});
    } return a;
}
static json summaryJson() {
    int factories=0,warehouses=0,stores=0,production=0,demand=0,stock=0;
    for(const auto& l:network.getLocations()){
        if(auto f=dynamic_cast<Factory*>(l.get())){factories++;production+=f->getCapacity();}
        else if(auto w=dynamic_cast<Warehouse*>(l.get())){warehouses++;stock+=w->getStock();}
        else if(auto s=dynamic_cast<RetailStore*>(l.get())){stores++;demand+=s->getDemand();}
    }
    json j={{"totalLocations",network.getLocations().size()},{"totalRoutes",network.getRoutes().size()},
      {"factories",factories},{"warehouses",warehouses},{"stores",stores},
      {"productionCapacity",production},{"totalDemand",demand},{"warehouseStock",stock}};
    if(optimizer.hasResults()){const auto&r=optimizer.result();j["totalCost"]=r.totalCost;j["totalDelivered"]=r.totalFlow;j["unfulfilledDemand"]=r.unfulfilled();j["serviceLevel"]=r.totalDemand?100.0*r.totalFlow/r.totalDemand:0.0;}
    else {j["totalCost"]=0;j["totalDelivered"]=0;j["unfulfilledDemand"]=demand;j["serviceLevel"]=0.0;}
    return j;
}
static json resultJson(const OptimizationResult& r) {
    json flows=json::array(),bottlenecks=json::array();
    for(const auto& f:r.flows) if(f.allocated>0){
        const Location*s=network.find(f.source);const Location*d=network.find(f.destination);
        flows.push_back({{"routeId",f.routeId},{"source",f.source},{"destination",f.destination},
          {"sourceName",s?s->getName():"Unknown"},{"destinationName",d?d->getName():"Unknown"},
          {"cost",f.cost},{"capacity",f.capacity},{"allocated",f.allocated},{"total",f.cost*f.allocated}});
    }
    for(const auto& b:r.bottlenecks){
        const Location*l=network.find(b.id);
        string label=l?l->getName():"Route "+to_string(b.id);
        if(b.kind=="route") for(const auto& route:network.getRoutes()) if(route.getId()==b.id) {
            const Location* from=network.find(route.getSource()); const Location* to=network.find(route.getDestination());
            label=string("Route ")+(from?from->getName():"?")+" → "+(to?to->getName():"?"); break;
        }
        bottlenecks.push_back({{"kind",b.kind},{"id",b.id},{"name",label},{"used",b.used},{"limit",b.limit}});
    }
    return {{"valid",r.valid},{"totalDemand",r.totalDemand},{"totalDelivered",r.totalFlow},
      {"unfulfilledDemand",r.unfulfilled()},{"totalCost",r.totalCost},{"transportCost",r.transportCost},
      {"handlingCost",r.handlingCost},{"serviceLevel",r.totalDemand?100.0*r.totalFlow/r.totalDemand:0.0},
      {"routes",flows},{"bottlenecks",bottlenecks}};
}
static bool saveAll(){return network.saveToFile(DATA_FILE)&&auth.save(USERS_FILE);}
static void seedUsers(){
    if(!auth.empty()) return;
    auth.addUser("Admin","admin","System Administrator","admin123",0);
    auth.addUser("Analyst","analyst","Network Analyst","analyst123",0);
    int fid=0,wid=0,sid=0;
    for(const auto& l:network.getLocations()){
        if(dynamic_cast<Factory*>(l.get())&&!fid)fid=l->getId();
        if(dynamic_cast<Warehouse*>(l.get())&&!wid)wid=l->getId();
        if(dynamic_cast<RetailStore*>(l.get())&&!sid)sid=l->getId();
    }
    if(fid)auth.addUser("Factory Manager","factory","Factory Operations","factory123",fid);
    if(wid)auth.addUser("Warehouse Manager","warehouse","Warehouse Operations","warehouse123",wid);
    if(sid)auth.addUser("Store Manager","store","Retail Operations","store123",sid);
}
int main(){
    network.setVerbose(false);
    ifstream existingData(DATA_FILE);
    if(existingData.good()) network.loadFromFile(DATA_FILE);
    existingData.close();
    auth.load(USERS_FILE); seedUsers(); auth.save(USERS_FILE); auditLog.open(AUDIT_FILE);
    httplib::Server server;
    server.set_payload_max_length(1024*1024);

    server.Get("/api/health",[](const auto&,auto&res){jsonOut(res,{{"status","ok"},{"app","Supply Chain Network Optimizer"},{"version","2.0"}});});
    server.Post("/api/login",[](const auto&req,auto&res){
        try{auto d=json::parse(req.body);string u=d.at("username"),p=d.at("password");string t=auth.login(u,p);
        if(t.empty()){jsonOut(res,{{"error","Invalid username or password"}},401);return;}
        User*x=auth.fromToken(t);jsonOut(res,{{"token",t},{"user",{{"username",x->getUsername()},{"fullName",x->getFullName()},{"role",x->getRole()},{"locationId",x->getLocationId()}}}});
        }catch(...){jsonOut(res,{{"error","Invalid login request"}},400);}
    });
    server.Get("/api/me",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;
        jsonOut(res,{{"username",u->getUsername()},{"fullName",u->getFullName()},{"role",u->getRole()},{"locationId",u->getLocationId()}});});
    server.Post("/api/logout",[](const auto&req,auto&res){auth.logout(tokenOf(req));jsonOut(res,{{"message","Signed out"}});});

    server.Get("/api/summary",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;
        if(u->isManager()){
            const Location*l=network.find(u->getLocationId());
            if(!l){jsonOut(res,{{"error","Assigned facility not found"}},404);return;}
            json j={{"totalLocations",1},{"totalRoutes",0},{"totalCost",0},{"totalDelivered",0},{"unfulfilledDemand",0},{"serviceLevel",0}};
            if(auto*f=dynamic_cast<const Factory*>(l)){j["factories"]=1;j["warehouses"]=0;j["stores"]=0;j["productionCapacity"]=f->getCapacity();j["totalDemand"]=0;j["warehouseStock"]=0;}
            else if(auto*w=dynamic_cast<const Warehouse*>(l)){j["factories"]=0;j["warehouses"]=1;j["stores"]=0;j["productionCapacity"]=0;j["totalDemand"]=0;j["warehouseStock"]=w->getStock();}
            else if(auto*s=dynamic_cast<const RetailStore*>(l)){j["factories"]=0;j["warehouses"]=0;j["stores"]=1;j["productionCapacity"]=0;j["totalDemand"]=s->getDemand();j["warehouseStock"]=0;}
            jsonOut(res,j);return;
        }
        if(!u->canViewNetwork()){jsonOut(res,{{"error","Not permitted"}},403);return;}
        jsonOut(res,summaryJson());});
    server.Get("/api/locations",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;
        json a=locationsJson();if(u->isManager()){json filtered=json::array();for(auto&x:a)if(x["id"]==u->getLocationId())filtered.push_back(x);a=filtered;}jsonOut(res,a);});
    server.Get("/api/routes",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;if(!u->canViewNetwork()){jsonOut(res,{{"error","Not permitted"}},403);return;}jsonOut(res,routesJson(optimizer.hasResults()?&optimizer.result():nullptr));});

    auto addLocation=[&](const httplib::Request&req,httplib::Response&res,const string&type){
        User*u;if(!requireUser(req,res,u))return;if(!u->canManageNetwork()){jsonOut(res,{{"error","Admin permission required"}},403);return;}
        try{auto d=json::parse(req.body);string name=d.at("name");int id=0;
            if(type=="Factory")id=network.addFactory(name,d.at("capacity"));
            else if(type=="Warehouse")id=network.addWarehouse(name,d.at("capacity"),d.value("stock",0),d.value("handlingCost",0));
            else id=network.addRetailStore(name,d.at("demand"));
            if(!id){jsonOut(res,{{"error","Invalid or duplicate location details"}},400);return;}
            saveAll();optimizer=MinCostFlowOptimizer();auditLog.add(u->getUsername(),"LOCATION_CREATED",type+": "+name);
            jsonOut(res,{{"message",type+" created"},{"id",id}});
        }catch(...){jsonOut(res,{{"error","Invalid location payload"}},400);}
    };
    server.Post("/api/factories",[&](const auto&r,auto&s){addLocation(r,s,"Factory");});
    server.Post("/api/warehouses",[&](const auto&r,auto&s){addLocation(r,s,"Warehouse");});
    server.Post("/api/stores",[&](const auto&r,auto&s){addLocation(r,s,"Retail Store");});

    server.Post("/api/routes",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;if(!u->canManageNetwork()){jsonOut(res,{{"error","Admin permission required"}},403);return;}
        try{auto d=json::parse(req.body);int id=network.addRoute(d.at("source"),d.at("destination"),d.at("cost"),d.at("capacity"),d.value("active",true));
            if(!id){jsonOut(res,{{"error","Invalid route or connection type"}},400);return;}
            saveAll();optimizer=MinCostFlowOptimizer();auditLog.add(u->getUsername(),"ROUTE_CREATED","Route #"+to_string(id));jsonOut(res,{{"message","Route created"},{"id",id}});
        }catch(...){jsonOut(res,{{"error","Invalid route payload"}},400);}
    });
    server.Post("/api/optimize",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;if(!u->canSimulate()){jsonOut(res,{{"error","Analyst or Admin permission required"}},403);return;}
        lock_guard<mutex> lock(appMutex);optimizer.optimize(network,false);if(!optimizer.hasResults()){jsonOut(res,{{"error","Optimization failed"}},400);return;}
        auditLog.add(u->getUsername(),"NETWORK_OPTIMIZED","Minimum-cost maximum-flow run");jsonOut(res,resultJson(optimizer.result()));});
    server.Post("/api/scenario",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;if(!u->canSimulate()){jsonOut(res,{{"error","Analyst or Admin permission required"}},403);return;}
        try{auto d=json::parse(req.body);Scenario sc;sc.demandMultiplier=d.value("demandMultiplier",1.0);sc.supplyMultiplier=d.value("supplyMultiplier",1.0);
            sc.closedRoutes=d.value("closedRoutes",vector<int>{});sc.closedLocations=d.value("closedLocations",vector<int>{});
            if(sc.demandMultiplier<0||sc.demandMultiplier>5||sc.supplyMultiplier<0||sc.supplyMultiplier>5)throw runtime_error("Multiplier out of range");
            auto r=MinCostFlowOptimizer().solve(network,sc);jsonOut(res,resultJson(r));
        }catch(...){jsonOut(res,{{"error","Invalid scenario parameters"}},400);}
    });
    server.Get("/api/audit",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;if(!u->canManageUsers()){jsonOut(res,{{"error","Admin permission required"}},403);return;}
        json a=json::array();for(auto it=auditLog.all().rbegin();it!=auditLog.all().rend()&&a.size()<100;++it)a.push_back({{"time",it->time},{"user",it->user},{"action",it->action},{"detail",it->detail}});jsonOut(res,a);});
    server.Get("/api/users",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;if(!u->canManageUsers()){jsonOut(res,{{"error","Admin permission required"}},403);return;}
        json a=json::array();for(auto&p:auth.all())a.push_back({{"username",p.second->getUsername()},{"fullName",p.second->getFullName()},{"role",p.second->getRole()},{"locationId",p.second->getLocationId()}});jsonOut(res,a);});
    server.Post("/api/users",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;if(!u->canManageUsers()){jsonOut(res,{{"error","Admin permission required"}},403);return;}
        try{auto d=json::parse(req.body);string role=d.at("role"),username=d.at("username"),name=d.at("fullName"),password=d.at("password");int loc=d.value("locationId",0);
            bool assignmentValid = (role=="Admin" || role=="Analyst") ? loc==0 :
                (network.find(loc)!=nullptr &&
                 ((role=="Factory Manager" && dynamic_cast<Factory*>(network.find(loc))) ||
                  (role=="Warehouse Manager" && dynamic_cast<Warehouse*>(network.find(loc))) ||
                  (role=="Store Manager" && dynamic_cast<RetailStore*>(network.find(loc)))));
            if(!assignmentValid || !auth.addUser(role,username,name,password,loc)){jsonOut(res,{{"error","Could not create user. Check role, username and matching location assignment."}},400);return;}
            auth.save(USERS_FILE);auditLog.add(u->getUsername(),"USER_CREATED",username+" ("+role+")");jsonOut(res,{{"message","User created"}});
        }catch(...){jsonOut(res,{{"error","Invalid user payload"}},400);}
    });
    server.Get("/api/report",[](const auto&req,auto&res){User*u;if(!requireUser(req,res,u))return;if(!u->canViewNetwork()){jsonOut(res,{{"error","Not permitted"}},403);return;}
        if(!optimizer.hasResults()){jsonOut(res,{{"error","Run optimization first"}},400);return;}jsonOut(res,resultJson(optimizer.result()));});

    server.set_mount_point("/", "../frontend");
    cout<<"Supply Chain Network Optimizer v2.0 running at http://localhost:8080\n";
    if(!server.listen("127.0.0.1",8080)){cerr<<"Could not start server on port 8080\n";return 1;}return 0;
}
