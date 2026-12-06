#pragma once
#include "bond.hpp"
namespace bond_engine {
std::vector<Date> coupon_dates(const Bond& bond);
std::vector<CashFlow> generate_cashflows(const Bond& bond);
}
