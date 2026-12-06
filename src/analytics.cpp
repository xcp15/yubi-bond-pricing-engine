
#include "bond_engine/analytics.hpp"
#include "bond_engine/day_count.hpp"

#include <cmath>
#include <stdexcept>

namespace bond_engine {

RiskMetrics risk_metrics(
    const Bond& bond,
    Date settlement,
    double yield
) {
    if (yield <= -static_cast<double>(bond.payments_per_year)) {
        throw std::invalid_argument(
            "Yield must be greater than negative compounding frequency"
        );
    }

    const auto pricing = price_bond(bond, settlement, yield);

    if (pricing.dirty_price <= 0.0) {
        throw std::runtime_error(
            "Dirty price must be positive to calculate risk metrics"
        );
    }

    double weighted_pv = 0.0;
    double convexity_sum = 0.0;

    const double frequency =
        static_cast<double>(bond.payments_per_year);

    const double discount_base = 1.0 + yield / frequency;

    const auto cashflows = generate_cashflows(bond);

    for (const auto& cashflow : cashflows) {

        // Ignore cash flows on or before settlement.
        if (
            std::chrono::sys_days{cashflow.date} <=
            std::chrono::sys_days{settlement}
        ) {
            continue;
        }

        const double time = year_fraction(
            settlement,
            cashflow.date,
            bond.day_count
        );

        const double periods = time * frequency;

        const double discount_factor =
            std::pow(discount_base, periods);

        const double present_value =
            cashflow.amount / discount_factor;

        // Macaulay duration numerator.
        weighted_pv += time * present_value;

        // Convexity numerator.
        convexity_sum +=
            present_value * periods * (periods + 1.0) /
            (discount_base * discount_base *
             frequency * frequency);
    }

    const double macaulay_duration =
        weighted_pv / pricing.dirty_price;

    const double modified_duration =
        macaulay_duration / discount_base;

    const double convexity =
        convexity_sum / pricing.dirty_price;

    return {
        macaulay_duration,
        modified_duration,
        convexity
    };
}


double demand_price_elasticity(
    double price1,
    double quantity1,
    double price2,
    double quantity2
) {
    if (
        price1 <= 0.0 ||
        price2 <= 0.0 ||
        quantity1 <= 0.0 ||
        quantity2 <= 0.0
    ) {
        throw std::invalid_argument(
            "Prices and quantities must be positive"
        );
    }

    if (price1 == price2) {
        throw std::invalid_argument(
            "Prices must be different"
        );
    }

    // Midpoint (arc) elasticity calculation.
    const double average_price =
        (price1 + price2) / 2.0;

    const double average_quantity =
        (quantity1 + quantity2) / 2.0;

    const double percentage_price_change =
        (price2 - price1) / average_price;

    const double percentage_quantity_change =
        (quantity2 - quantity1) / average_quantity;

    return percentage_quantity_change /
           percentage_price_change;
}

} // namespace bond_engine
