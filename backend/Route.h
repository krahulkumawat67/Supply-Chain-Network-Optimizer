#ifndef ROUTE_H
#define ROUTE_H
#include <iostream>
using namespace std;
class Route{
    int id=0,sourceId,destinationId,cost,capacity; bool active=true;
public:
    Route(int s,int d,int c,int cap):sourceId(s),destinationId(d),cost(c),capacity(cap){}
    int getId()const{return id;} void setId(int x){id=x;}
    int getSource()const{return sourceId;} int getDestination()const{return destinationId;}
    int getCost()const{return cost;} int getCapacity()const{return capacity;} bool isActive()const{return active;}
    void setCost(int c){cost=c;} void setCapacity(int c){capacity=c;} void setActive(bool a){active=a;}
    void display()const{cout<<sourceId<<" -> "<<destinationId<<" | Cost "<<cost<<" | Capacity "<<capacity<<(active?"":" | CLOSED")<<endl;}
};
#endif
