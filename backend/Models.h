#ifndef MODELS_H
#define MODELS_H
#include <iostream>
#include <string>
using namespace std;

class Location {
protected: int id; string name;
public:
    Location(int i,string n):id(i),name(n){}
    virtual void display() const=0;
    virtual string typeName() const=0;
    int getId() const{return id;}
    string getName() const{return name;}
    void setName(const string& n){name=n;}
    virtual ~Location()=default;
};
class Factory:public Location{
    int productionCapacity;
public:
    Factory(int i,string n,int c):Location(i,n),productionCapacity(c){}
    int getCapacity()const{return productionCapacity;}
    void setCapacity(int c){productionCapacity=c;}
    string typeName()const override{return "Factory";}
    void display()const override{cout<<"Factory "<<id<<" | "<<name<<" | Capacity "<<productionCapacity<<endl;}
};
class Warehouse:public Location{
    int storageCapacity,currentStock,handlingCost;
public:
    Warehouse(int i,string n,int c,int s=0,int h=0):Location(i,n),storageCapacity(c),currentStock(s),handlingCost(h){}
    int getCapacity()const{return storageCapacity;} int getStock()const{return currentStock;} int getHandlingCost()const{return handlingCost;}
    void setCapacity(int c){storageCapacity=c;} void setStock(int s){currentStock=s;} void setHandlingCost(int h){handlingCost=h;}
    string typeName()const override{return "Warehouse";}
    void display()const override{cout<<"Warehouse "<<id<<" | "<<name<<" | Capacity "<<storageCapacity<<" | Stock "<<currentStock<<" | Handling "<<handlingCost<<endl;}
};
class RetailStore:public Location{
    int demand;
public:
    RetailStore(int i,string n,int d):Location(i,n),demand(d){}
    int getDemand()const{return demand;} void setDemand(int d){demand=d;}
    string typeName()const override{return "Retail Store";}
    void display()const override{cout<<"Store "<<id<<" | "<<name<<" | Demand "<<demand<<endl;}
};
#endif
