#pragma once
#include "bond.hpp"
#include "schedule.hpp"
namespace bond_engine {
PriceResult price_bond(const Bond&, Date settlement, double annual_yield);
double yield_to_maturity(const Bond&, Date settlement, double observed_dirty_price);
}
