
#include "bond_engine/day_count.hpp"

#include <algorithm>
#include <chrono>
#include <stdexcept>

namespace bond_engine {

namespace {

// Check whether a date is the last day of February.
bool is_last_day_of_february(Date date) {
    const auto year = date.year();

    const Date february_end{
        year,
        std::chrono::February,
        std::chrono::day{static_cast<unsigned>(
            year.is_leap() ? 29 : 28
        )}
    };

    return date == february_end;
}

} // namespace


double year_fraction(
    Date start_date,
    Date end_date,
    DayCount convention
) {
    // Validate input dates.
    if (!start_date.ok() || !end_date.ok()) {
        throw std::invalid_argument(
            "Invalid date supplied to year_fraction"
        );
    }

    const auto start =
        std::chrono::sys_days{start_date};

    const auto end =
        std::chrono::sys_days{end_date};

    // Handle reversed date ranges.
    if (end < start) {
        return -year_fraction(
            end_date,
            start_date,
            convention
        );
    }

    if (end == start) {
        return 0.0;
    }

    const auto actual_days = (end - start).count();

    // ACT/360 convention.
    if (convention == DayCount::ACT_360) {
        return static_cast<double>(actual_days) / 360.0;
    }

    // ACT/365 Fixed convention.
    if (convention == DayCount::ACT_365) {
        return static_cast<double>(actual_days) / 365.0;
    }

    // 30/360 US (NASD) convention.
    if (convention == DayCount::THIRTY_360_US) {

        int day1 =
            static_cast<int>(unsigned(start_date.day()));

        int day2 =
            static_cast<int>(unsigned(end_date.day()));

        const int month1 =
            static_cast<int>(unsigned(start_date.month()));

        const int month2 =
            static_cast<int>(unsigned(end_date.month()));

        const int year1 =
            static_cast<int>(start_date.year());

        const int year2 =
            static_cast<int>(end_date.year());

        const bool start_is_feb_end =
            is_last_day_of_february(start_date);

        const bool end_is_feb_end =
            is_last_day_of_february(end_date);

        // Adjust the first date.
        if (start_is_feb_end || day1 == 31) {
            day1 = 30;
        }

        // Adjust the second date.
        if (
            end_is_feb_end &&
            start_is_feb_end
        ) {
            day2 = 30;
        }

        if (day2 == 31 && day1 >= 30) {
            day2 = 30;
        }

        const int days_30_360 =
            360 * (year2 - year1) +
            30 * (month2 - month1) +
            (day2 - day1);

        return static_cast<double>(days_30_360) / 360.0;
    }

    // ACT/ACT ISDA convention.
    // Split the calculation at calendar-year boundaries.
    if (convention == DayCount::ACT_ACT) {

        double total_fraction = 0.0;

        auto current = start;

        while (current < end) {

            const auto current_year =
                std::chrono::year_month_day{current}.year();

            const auto next_year_start =
                std::chrono::sys_days{
                    (current_year + std::chrono::years{1}) /
                    std::chrono::January / 1
                };

            const auto period_end =
                std::min(end, next_year_start);

            const double denominator =
                current_year.is_leap() ? 366.0 : 365.0;

            const auto period_days =
                (period_end - current).count();

            total_fraction +=
                static_cast<double>(period_days) / denominator;

            current = period_end;
        }

        return total_fraction;
    }

    throw std::invalid_argument(
        "Unsupported day-count convention"
    );
}

} // namespace bond_engine
