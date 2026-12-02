#ifndef USER_H
#define USER_H
#include <string>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <cstdint>
#include <iterator>
using namespace std;
class User{
protected:string username,fullName,passwordHash;int locationId;
public:
 User(string u,string f,string h,int l=0):username(u),fullName(f),passwordHash(h),locationId(l){}virtual~User()=default;
 virtual string getRole()const=0;virtual bool canManageNetwork()const{return false;}virtual bool canManageUsers()const{return false;}virtual bool canViewNetwork()const{return false;}virtual bool canSimulate()const{return false;}virtual bool canEditLocation(int)const{return false;}
 string getUsername()const{return username;}string getFullName()const{return fullName;}string getHash()const{return passwordHash;}int getLocationId()const{return locationId;}bool isManager()const{return locationId!=0;}
 static string hashPassword(const string&p){uint64_t h=1469598103934665603ULL;for(char c:string("scn::")+p){h^=(unsigned char)c;h*=1099511628211ULL;}ostringstream o;o<<hex<<setw(16)<<setfill('0')<<h;return o.str();}
 bool checkPassword(const string&p)const{return passwordHash==hashPassword(p);}
};
class Admin:public User{public:using User::User;string getRole()const override{return"Admin";}bool canManageNetwork()const override{return true;}bool canManageUsers()const override{return true;}bool canViewNetwork()const override{return true;}bool canSimulate()const override{return true;}bool canEditLocation(int)const override{return true;}};
class Analyst:public User{public:using User::User;string getRole()const override{return"Analyst";}bool canViewNetwork()const override{return true;}bool canSimulate()const override{return true;}};
class FactoryManager:public User{public:using User::User;string getRole()const override{return"Factory Manager";}bool canEditLocation(int id)const override{return id==locationId;}};
class WarehouseManager:public User{public:using User::User;string getRole()const override{return"Warehouse Manager";}bool canEditLocation(int id)const override{return id==locationId;}};
class StoreManager:public User{public:using User::User;string getRole()const override{return"Store Manager";}bool canEditLocation(int id)const override{return id==locationId;}};
inline unique_ptr<User>makeUser(const string&r,const string&u,const string&f,const string&h,int l){if(r=="Admin")return make_unique<Admin>(u,f,h,0);if(r=="Analyst")return make_unique<Analyst>(u,f,h,0);if(r=="Factory Manager")return make_unique<FactoryManager>(u,f,h,l);if(r=="Warehouse Manager")return make_unique<WarehouseManager>(u,f,h,l);if(r=="Store Manager")return make_unique<StoreManager>(u,f,h,l);return nullptr;}
class AuthManager{
 map<string,unique_ptr<User>>users;map<string,string>sessions;
 static string token(){static mt19937_64 rng(random_device{}());ostringstream o;o<<hex<<rng()<<rng();return o.str();}
public:
 bool addUser(const string&r,const string&u,const string&f,const string&p,int l,bool hashed=false){if(users.count(u)||u.empty())return false;auto x=makeUser(r,u,f,hashed?p:User::hashPassword(p),l);if(!x)return false;users[u]=move(x);return true;}
 bool removeUser(const string&u){for(auto i=sessions.begin();i!=sessions.end();)i=i->second==u?sessions.erase(i):next(i);return users.erase(u)>0;}
 User*find(const string&u)const{auto i=users.find(u);return i==users.end()?nullptr:i->second.get();}
 string login(const string&u,const string&p){auto*x=find(u);if(!x||!x->checkPassword(p))return"";string t=token();sessions[t]=u;return t;}
 void logout(const string&t){sessions.erase(t);}User*fromToken(const string&t)const{auto i=sessions.find(t);return i==sessions.end()?nullptr:find(i->second);}
 const map<string,unique_ptr<User>>&all()const{return users;}bool empty()const{return users.empty();}
 bool save(const string&f)const{ofstream o(f);if(!o)return false;for(auto&p:users){auto&u=*p.second;o<<quoted(u.getRole())<<" "<<quoted(u.getUsername())<<" "<<quoted(u.getFullName())<<" "<<u.getHash()<<" "<<u.getLocationId()<<"\n";}return true;}
 bool load(const string&f){ifstream i(f);if(!i)return false;string r,u,n,h;int l;while(i>>quoted(r)>>quoted(u)>>quoted(n)>>h>>l)addUser(r,u,n,h,l,true);return true;}
};
#endif
