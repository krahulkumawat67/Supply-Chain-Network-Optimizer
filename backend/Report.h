#ifndef REPORT_H
#define REPORT_H
#include "Optimizer.h"
#include <iomanip>
class ReportGenerator{
public:
 void generateReport(const SupplyChainNetwork&n,const MinCostFlowOptimizer&o){
  if(!o.hasResults()){cout<<"Run optimization first\n";return;}auto&r=o.result();
  cout<<"Demand "<<r.totalDemand<<" Delivered "<<r.totalFlow<<" Unfulfilled "<<r.unfulfilled()<<" Total cost Rs."<<r.totalCost<<"\n";
 }
};
#endif
