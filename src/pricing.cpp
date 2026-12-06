
#include "bond_engine/pricing.hpp"
#include "bond_engine/day_count.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

namespace bond_engine {

namespace {

struct Accrual {
    double amount{};
    Date previous;
    Date next;
};

Accrual accrued(const Bond& bond, Date settlement) {
    const auto dates = coupon_dates(bond);

    Date previous = bond.issue_date;
    Date next = bond.maturity_date;

    for (const auto& date : dates) {
        if (std::chrono::sys_days{date} <=
            std::chrono::sys_days{settlement}) {
            previous = date;
        } else {
            next = date;
            break;
        }
    }

    if (std::chrono::sys_days{settlement} >=
        std::chrono::sys_days{bond.maturity_date}) {
        return {0.0, previous, next};
    }

    const double full_period =
        year_fraction(previous, next, bond.day_count);

    const double elapsed_period =
        year_fraction(previous, settlement, bond.day_count);

    const double fraction =
        full_period > 0.0 ? elapsed_period / full_period : 0.0;

    const double coupon =
        bond.face_value * bond.coupon_rate /
        bond.payments_per_year;

    return {
        coupon * fraction,
        previous,
        next
    };
}

} // namespace

PriceResult price_bond(
    const Bond& bond,
    Date settlement,
    double yield
) {
    validate_bond(bond);

    if (!settlement.ok() ||
        std::chrono::sys_days{settlement} <
            std::chrono::sys_days{bond.issue_date} ||
        std::chrono::sys_days{settlement} >=
            std::chrono::sys_days{bond.maturity_date}) {
        throw std::invalid_argument(
            "Settlement must be on/after issue and before maturity"
        );
    }

    if (!std::isfinite(yield) ||
        yield <= -static_cast<double>(bond.payments_per_year)) {
        throw std::invalid_argument(
            "Yield makes discount base non-positive"
        );
    }

    double dirty_price = 0.0;

    const auto cashflows = generate_cashflows(bond);

    for (const auto& cashflow : cashflows) {
        if (std::chrono::sys_days{cashflow.date} <=
            std::chrono::sys_days{settlement}) {
            continue;
        }

        const double time = year_fraction(
            settlement,
            cashflow.date,
            bond.day_count
        );

        const double periods =
            time * bond.payments_per_year;

        const double discount_factor = std::pow(
            1.0 + yield / bond.payments_per_year,
            periods
        );

        dirty_price += cashflow.amount / discount_factor;
    }

    const double accrued_interest = accrued(
        bond,
        settlement
    ).amount;

    const double clean_price =
        dirty_price - accrued_interest;

    return {
        dirty_price,
        accrued_interest,
        clean_price
    };
}

double yield_to_maturity(
    const Bond& bond,
    Date settlement,
    double target_dirty_price
) {
    if (!std::isfinite(target_dirty_price) ||
        target_dirty_price <= 0.0) {
        throw std::invalid_argument(
            "Observed dirty price must be positive and finite"
        );
    }

    validate_bond(bond);

    // Initial yield search interval.
    double low = -0.95 * bond.payments_per_year;
    double high = 5.0;

    // Check that the target price is bracketed.
    const double low_price =
        price_bond(bond, settlement, low).dirty_price;

    const double high_price =
        price_bond(bond, settlement, high).dirty_price;

    if (target_dirty_price > low_price ||
        target_dirty_price < high_price) {
        throw std::invalid_argument(
            "Target price is outside the supported yield search range"
        );
    }

    constexpr int MAX_ITERATIONS = 200;
    constexpr double PRICE_TOLERANCE = 1e-10;

    for (int i = 0; i < MAX_ITERATIONS; ++i) {
        const double mid = (low + high) / 2.0;

        const double calculated_price =
            price_bond(bond, settlement, mid).dirty_price;

        if (std::abs(calculated_price - target_dirty_price) <
            PRICE_TOLERANCE) {
            return mid;
        }

        // Bond price decreases as yield increases.
        if (calculated_price > target_dirty_price) {
            low = mid;
        } else {
            high = mid;
        }
    }

    return (low + high) / 2.0;
}

} // namespace bond_engine
