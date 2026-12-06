
#include "bond_engine/schedule.hpp"

#include <algorithm>
#include <chrono>
#include <vector>

namespace bond_engine {

std::vector<Date> coupon_dates(const Bond& bond) {
    validate_bond(bond);

    const int months_per_period =
        12 / bond.payments_per_year;

    const auto issue_date =
        std::chrono::sys_days{bond.issue_date};

    const auto maturity_year_month =
        bond.maturity_date.year() / bond.maturity_date.month();

    const unsigned maturity_day =
        static_cast<unsigned>(bond.maturity_date.day());

    // Check whether maturity falls on the last calendar day
    // of its month.
    const auto maturity_month_end =
        std::chrono::year_month_day{
            maturity_year_month / std::chrono::last
        };

    const bool end_of_month =
        maturity_day ==
        static_cast<unsigned>(maturity_month_end.day());

    std::vector<Date> reversed_dates;

    int period_index = 0;

    while (true) {
        // Calculate each coupon date relative to maturity.
        // This prevents month-end drift.
        const auto months_back =
            std::chrono::months{
                period_index * months_per_period
            };

        const auto target_month =
            maturity_year_month - months_back;

        Date candidate;

        if (end_of_month) {
            // Preserve month-end dates throughout the schedule.
            candidate = std::chrono::year_month_day{
                target_month / std::chrono::last
            };
        } else {
            // Preserve the maturity day where possible.
            candidate = target_month / std::chrono::day{
                maturity_day
            };

            // Clamp invalid dates to the end of the month.
            if (!candidate.ok()) {
                candidate = std::chrono::year_month_day{
                    target_month / std::chrono::last
                };
            }
        }

        const auto candidate_date =
            std::chrono::sys_days{candidate};

        // Do not include the issue date or earlier dates.
        if (candidate_date <= issue_date) {
            break;
        }

        reversed_dates.push_back(candidate);

        ++period_index;
    }

    // Convert maturity-to-issue order into chronological order.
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