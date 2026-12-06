
#include "bond_engine/analytics.hpp"
#include "bond_engine/bond.hpp"
#include "bond_engine/day_count.hpp"
#include "bond_engine/pricing.hpp"
#include "bond_engine/schedule.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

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

bool is_month_end(Date date) {
    const auto year_month = date.year() / date.month();

    const auto last_day =
        std::chrono::year_month_day{
            year_month / std::chrono::last
        };

    return date.day() == last_day.day();
}

bool contains_date(
    const std::vector<Date>& dates,
    Date expected
) {
    return std::find(
        dates.begin(),
        dates.end(),
        expected
    ) != dates.end();
}


// --------------------------------------------------
// 1. Standard cash-flow schedule
// --------------------------------------------------

void test_cashflow_schedule() {
    Bond bond;

    const auto flows = generate_cashflows(bond);

    check(
        flows.size() == 10,
        "Semiannual schedule should contain 10 cash flows"
    );

    int principal_count = 0;

    for (std::size_t i = 0; i < flows.size(); ++i) {
        check(
            flows[i].amount > 0.0,
            "Cash flow amount must be positive"
        );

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

    check(
        principal_count == 1,
        "Principal must be repaid exactly once"
    );

    check(
        std::abs(
            flows.back().amount -
            (
                bond.face_value +
                bond.face_value * bond.coupon_rate /
                bond.payments_per_year
            )
        ) < 1e-9,
        "Final cash flow must include coupon and principal"
    );
}


// --------------------------------------------------
// 2. End-of-month schedule
// --------------------------------------------------

void test_end_of_month_schedule() {
    Bond bond;

    bond.issue_date = parse_date("2024-01-01");
    bond.maturity_date = parse_date("2029-08-31");
    bond.payments_per_year = 2;

    const auto dates = coupon_dates(bond);

    check(
        dates.size() == 12,
        "August 31 maturity should generate 12 coupon dates"
    );

    check(
        dates.front() == parse_date("2024-02-29"),
        "First coupon date should be February 29, 2024"
    );

    check(
        dates.back() == parse_date("2029-08-31"),
        "Final coupon date must equal maturity"
    );

    check(
        contains_date(dates, parse_date("2025-02-28")),
        "EOM schedule should contain February 28, 2025"
    );

    check(
        contains_date(dates, parse_date("2025-08-31")),
        "EOM schedule should restore August 31"
    );

    check(
        contains_date(dates, parse_date("2028-02-29")),
        "EOM schedule should preserve February 29 in leap years"
    );

    for (std::size_t i = 0; i < dates.size(); ++i) {
        check(
            is_month_end(dates[i]),
            "Every EOM coupon date must be month-end"
        );

        if (i > 0) {
            check(
                std::chrono::sys_days{dates[i]} >
                std::chrono::sys_days{dates[i - 1]},
                "EOM coupon dates must be strictly increasing"
            );
        }
    }
}


// --------------------------------------------------
// 3. Leap-year maturity schedule
// --------------------------------------------------

void test_leap_year_schedule() {
    Bond bond;

    bond.issue_date = parse_date("2023-01-01");
    bond.maturity_date = parse_date("2028-02-29");
    bond.payments_per_year = 2;

    const auto dates = coupon_dates(bond);

    check(
        !dates.empty(),
        "Leap-year schedule must not be empty"
    );

    check(
        dates.back() == parse_date("2028-02-29"),
        "Leap-year maturity date must be preserved"
    );

    check(
        contains_date(dates, parse_date("2024-02-29")),
        "Schedule must include February 29, 2024"
    );

    check(
        contains_date(dates, parse_date("2028-02-29")),
        "Schedule must include February 29, 2028"
    );

    for (std::size_t i = 0; i < dates.size(); ++i) {
        check(
            is_month_end(dates[i]),
            "Leap-year EOM schedule must preserve month-end dates"
        );

        if (i > 0) {
            check(
                std::chrono::sys_days{dates[i]} >
                std::chrono::sys_days{dates[i - 1]},
                "Leap-year coupon dates must be strictly increasing"
            );
        }
    }
}


// --------------------------------------------------
// 4. Non-EOM maturity schedule
// --------------------------------------------------

void test_non_end_of_month_schedule() {
    Bond bond;

    bond.issue_date = parse_date("2024-01-01");
    bond.maturity_date = parse_date("2029-08-30");
    bond.payments_per_year = 2;

    const auto dates = coupon_dates(bond);

    check(
        !dates.empty(),
        "Non-EOM schedule must not be empty"
    );

    check(
        dates.back() == parse_date("2029-08-30"),
        "Non-EOM maturity date must be preserved"
    );

    check(
        contains_date(dates, parse_date("2025-08-30")),
        "Schedule must restore August 30 after February clamping"
    );

    check(
        !contains_date(dates, parse_date("2025-08-31")),
        "Non-EOM schedule must not shift to August 31"
    );

    for (std::size_t i = 1; i < dates.size(); ++i) {
        check(
            std::chrono::sys_days{dates[i]} >
            std::chrono::sys_days{dates[i - 1]},
            "Non-EOM coupon dates must be strictly increasing"
        );
    }
}


// --------------------------------------------------
// 5. Bond pricing
// --------------------------------------------------

void test_bond_pricing() {
    Bond bond;

    const Date settlement = parse_date("2026-01-01");

    const auto price_7 = price_bond(bond, settlement, 0.07);
    const auto price_8 = price_bond(bond, settlement, 0.08);

    check(
        price_7.dirty_price > 0.0,
        "Dirty price must be positive"
    );

    check(
        price_7.clean_price > 0.0,
        "Clean price must be positive"
    );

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


// --------------------------------------------------
// 6. Accrued interest
// --------------------------------------------------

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


// --------------------------------------------------
// 7. Risk metrics
// --------------------------------------------------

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

    check(
        risk.macaulay_duration > 0.0,
        "Macaulay duration must be positive"
    );

    check(
        risk.modified_duration > 0.0,
        "Modified duration must be positive"
    );

    check(
        risk.convexity > 0.0,
        "Convexity must be positive"
    );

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


// --------------------------------------------------
// 8. Day-count conventions
// --------------------------------------------------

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


// --------------------------------------------------
// 9. Demand price elasticity
// --------------------------------------------------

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
            demand_price_elasticity(
                100.0, 50.0,
                100.0, 45.0
            );
        },
        "Elasticity must reject identical prices"
    );
}


// --------------------------------------------------
// 10. Invalid inputs
// --------------------------------------------------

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


// --------------------------------------------------
// Test runner
// --------------------------------------------------

int main() {
    try {
        test_cashflow_schedule();

        test_end_of_month_schedule();
        test_leap_year_schedule();
        test_non_end_of_month_schedule();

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