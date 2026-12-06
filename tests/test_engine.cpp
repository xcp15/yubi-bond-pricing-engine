
#include "bond_engine/analytics.hpp"
#include "bond_engine/bond.hpp"
#include "bond_engine/day_count.hpp"
#include "bond_engine/pricing.hpp"
#include "bond_engine/schedule.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace bond_engine;

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Function>
void check_throws(Function function, const std::string& message) {
    bool threw = false;

    try {
        function();
    } catch (const std::exception&) {
        threw = true;
    }

    check(threw, message);
}

void test_cashflow_schedule() {
    Bond bond;

    const auto flows = generate_cashflows(bond);

    check(flows.size() == 10,
          "Semiannual schedule should contain 10 cash flows");

    int principal_count = 0;

    for (std::size_t i = 0; i < flows.size(); ++i) {
        check(flows[i].amount > 0.0,
              "Cash flow amount must be positive");

        if (i > 0) {
            check(
                std::chrono::sys_days{flows[i].date} >
                std::chrono::sys_days{flows[i - 1].date},
                "Cash flow dates must be strictly increasing"
            );
        }

        if (flows[i].principal) {
            ++principal_count;

            check(
                flows[i].date == bond.maturity_date,
                "Principal must only be repaid at maturity"
            );
        }
    }

    check(principal_count == 1,
          "Principal must be repaid exactly once");

    check(
        std::abs(
            flows.back().amount -
            (bond.face_value +
             bond.face_value * bond.coupon_rate /
             bond.payments_per_year)
        ) < 1e-9,
        "Final cash flow must include coupon and principal"
    );
}

void test_bond_pricing() {
    Bond bond;

    const Date settlement = parse_date("2026-01-01");

    const auto price_7 = price_bond(bond, settlement, 0.07);
    const auto price_8 = price_bond(bond, settlement, 0.08);

    check(price_7.dirty_price > 0.0,
          "Dirty price must be positive");

    check(price_7.clean_price > 0.0,
          "Clean price must be positive");

    check(
        std::abs(
            price_7.clean_price +
            price_7.accrued_interest -
            price_7.dirty_price
        ) < 1e-9,
        "Clean price plus accrued interest must equal dirty price"
    );

    check(
        price_8.dirty_price < price_7.dirty_price,
        "Bond price must decrease when yield increases"
    );

    const double recovered_yield =
        yield_to_maturity(
            bond,
            settlement,
            price_7.dirty_price
        );

    check(
        std::abs(recovered_yield - 0.07) < 1e-8,
        "YTM round trip must recover the original yield"
    );
}

void test_accrued_interest() {
    Bond bond;

    const Date settlement = parse_date("2026-04-01");

    const auto price = price_bond(bond, settlement, 0.07);

    check(
        price.accrued_interest > 0.0,
        "Accrued interest should be positive between coupon dates"
    );

    check(
        std::abs(
            price.clean_price +
            price.accrued_interest -
            price.dirty_price
        ) < 1e-9,
        "Clean and dirty price relationship must hold"
    );
}

void test_risk_metrics() {
    Bond bond;

    const Date settlement = parse_date("2026-01-01");

    constexpr double yield = 0.07;
    constexpr double h = 0.0001;

    const double price = price_bond(
        bond, settlement, yield
    ).dirty_price;

    const double price_up = price_bond(
        bond, settlement, yield + h
    ).dirty_price;

    const double price_down = price_bond(
        bond, settlement, yield - h
    ).dirty_price;

    const auto risk = risk_metrics(
        bond, settlement, yield
    );

    check(risk.macaulay_duration > 0.0,
          "Macaulay duration must be positive");

    check(risk.modified_duration > 0.0,
          "Modified duration must be positive");

    check(risk.convexity > 0.0,
          "Convexity must be positive");

    const double numerical_duration =
        -(price_up - price_down) /
        (2.0 * h * price);

    check(
        std::abs(
            risk.modified_duration - numerical_duration
        ) < 1e-5,
        "Modified duration must agree with numerical repricing"
    );

    const double numerical_convexity =
        (price_up - 2.0 * price + price_down) /
        (h * h * price);

    check(
        std::abs(
            risk.convexity - numerical_convexity
        ) < 1e-3,
        "Convexity must agree with numerical repricing"
    );
}

void test_day_count() {
    const Date start = parse_date("2025-01-01");
    const Date end = parse_date("2026-01-01");

    const double actual_365 = year_fraction(
        start, end, DayCount::ACT_365
    );

    check(
        std::abs(actual_365 - 1.0) < 1e-9,
        "ACT/365 calculation failed"
    );

    const Date leap_start = parse_date("2024-01-01");
    const Date leap_end = parse_date("2025-01-01");

    const double actual_actual = year_fraction(
        leap_start, leap_end, DayCount::ACT_ACT
    );

    check(
        std::abs(actual_actual - 1.0) < 1e-9,
        "ACT/ACT leap-year calculation failed"
    );
}

void test_elasticity() {
    const double elasticity = demand_price_elasticity(
        100.0, 50.0,
        110.0, 45.0
    );

    check(
        elasticity < 0.0,
        "Demand elasticity should be negative for this observation"
    );

    check_throws(
        [] {
            demand_price_elasticity(100.0, 50.0, 100.0, 45.0);
        },
        "Elasticity must reject identical prices"
    );
}

void test_invalid_inputs() {
    Bond bond;

    check_throws(
        [&] {
            price_bond(
                bond,
                parse_date("2026-01-01"),
                -2.1
            );
        },
        "Yield below the supported boundary must be rejected"
    );

    check_throws(
        [&] {
            price_bond(
                bond,
                bond.maturity_date,
                0.07
            );
        },
        "Settlement at maturity must be rejected"
    );

    check_throws(
        [] {
            parse_date("2025-02-30");
        },
        "Invalid calendar date must be rejected"
    );

    Bond invalid_bond = bond;
    invalid_bond.face_value = -1000.0;

    check_throws(
        [&] {
            validate_bond(invalid_bond);
        },
        "Negative face value must be rejected"
    );
}

} // namespace

int main() {
    try {
        test_cashflow_schedule();
        test_bond_pricing();
        test_accrued_interest();
        test_risk_metrics();
        test_day_count();
        test_elasticity();
        test_invalid_inputs();

        std::cout
            << "All bond engine tests passed successfully.\n";

        return 0;
    } catch (const std::exception& error) {
        std::cerr
            << "TEST FAILURE: "
            << error.what()
            << '\n';

        return 1;
    }
}