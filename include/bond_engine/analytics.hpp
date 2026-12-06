#pragma once
#include "pricing.hpp"
namespace bond_engine {
struct RiskMetrics { double macaulay_duration{}, modified_duration{}, convexity{}; };
RiskMetrics risk_metrics(const Bond&, Date settlement, double annual_yield);
// Point elasticity from two observed (price, quantity-demanded) observations.
double demand_price_elasticity(double p1, double q1, double p2, double q2);
}
