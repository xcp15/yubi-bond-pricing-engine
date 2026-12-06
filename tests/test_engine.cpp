#include "bond_engine/analytics.hpp"
#include "bond_engine/day_count.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace bond_engine;
void check(bool ok,const char* msg){if(!ok) throw std::runtime_error(msg);}
int main(){ try { Bond b; auto settle=parse_date("2026-01-01"); auto flows=generate_cashflows(b); check(flows.size()==10,"semiannual schedule should have 10 flows"); auto p=price_bond(b,settle,.07); check(p.dirty_price>0,"price positive"); check(std::abs(p.dirty_price-p.clean_price-p.accrued_interest)<1e-9,"clean + accrued = dirty"); check(price_bond(b,settle,.08).dirty_price<price_bond(b,settle,.07).dirty_price,"price falls as yield rises"); check(std::abs(yield_to_maturity(b,settle,p.dirty_price)-.07)<1e-8,"YTM round trip"); auto r=risk_metrics(b,settle,.07); check(r.modified_duration>0 && r.convexity>0,"positive risk metrics"); check(std::abs(year_fraction(parse_date("2025-01-01"),parse_date("2026-01-01"),DayCount::ACT_365)-1.0)<1e-8,"ACT/365"); check(demand_price_elasticity(100,50,110,45)<0,"downward demand elasticity"); std::cout<<"All bond engine tests passed.\n"; return 0; } catch(const std::exception& e){std::cerr<<"TEST FAILURE: "<<e.what()<<"\n";return 1;} }
