
#include "bond_engine/schedule.hpp"

#include <algorithm>
#include <stdexcept>
#include <vector>

namespace bond_engine {

std::vector<Date> coupon_dates(const Bond& bond) {
    validate_bond(bond);

    const int months_per_period =
        12 / bond.payments_per_year;

    std::vector<Date> reversed_dates;

    auto current =
        std::chrono::sys_days{bond.maturity_date};

    const auto issue =
        std::chrono::sys_days{bond.issue_date};

    const auto maturity =
        std::chrono::sys_days{bond.maturity_date};

    while (current > issue) {
        const auto current_date =
            std::chrono::year_month_day{current};

        reversed_dates.push_back(current_date);

        const auto previous_month =
            current_date.year() / current_date.month() -
            std::chrono::months{months_per_period};

        auto candidate =
            std::chrono::year_month_day{
                previous_month / current_date.day()
            };

        // If the day does not exist in the target month,
        // use that month's final calendar day.
        if (!candidate.ok()) {
            candidate =
                std::chrono::year_month_day{
                    previous_month / std::chrono::last
                };
        }

        current = std::chrono::sys_days{candidate};
    }

    std::reverse(
        reversed_dates.begin(),
        reversed_dates.end()
    );

    return reversed_dates;
}

std::vector<CashFlow> generate_cashflows(const Bond& bond) {
    const auto dates = coupon_dates(bond);

    std::vector<CashFlow> cashflows;
    cashflows.reserve(dates.size());

    const double coupon_amount =
        bond.face_value * bond.coupon_rate /
        bond.payments_per_year;

    for (const auto& date : dates) {
        const bool is_maturity =
            date == bond.maturity_date;

        const double amount =
            coupon_amount +
            (is_maturity ? bond.face_value : 0.0);

        cashflows.push_back({
            date,
            amount,
            is_maturity
        });
    }

    return cashflows;
}

} // namespace bond_engine
