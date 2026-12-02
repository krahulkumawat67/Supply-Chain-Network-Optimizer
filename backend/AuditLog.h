#ifndef AUDITLOG_H
#define AUDITLOG_H
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <ctime>
#include <algorithm>
using namespace std;
struct AuditEntry{string time,user,action,detail;};
class AuditLog{
 vector<AuditEntry>entries;string path;
 static string clean(string s){replace(s.begin(),s.end(),'|','/');replace(s.begin(),s.end(),'\n',' ');return s;}
public:
 void open(const string&f){path=f;ifstream in(path);string line;while(getline(in,line)){stringstream ss(line);string p[4];if(getline(ss,p[0],'|')&&getline(ss,p[1],'|')&&getline(ss,p[2],'|')&&getline(ss,p[3]))entries.push_back({p[0],p[1],p[2],p[3]});}}
 void add(const string&u,const string&a,const string&d){char b[32];time_t now=time(nullptr);strftime(b,sizeof(b),"%Y-%m-%d %H:%M:%S",localtime(&now));AuditEntry e{b,clean(u),clean(a),clean(d)};entries.push_back(e);ofstream o(path,ios::app);o<<e.time<<"|"<<e.user<<"|"<<e.action<<"|"<<e.detail<<"\n";}
 const vector<AuditEntry>&all()const{return entries;}
};
#endif
