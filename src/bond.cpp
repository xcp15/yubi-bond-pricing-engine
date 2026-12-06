
#include "bond_engine/bond.hpp"

#include <cmath>
#include <cstdio>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace bond_engine {

Date parse_date(const std::string& date_string) {
    int year_value;
    int month_value;
    int day_value;

    char separator1;
    char separator2;

    std::istringstream input(date_string);

    if (
        !(input >> year_value >> separator1
               >> month_value >> separator2
               >> day_value) ||
        separator1 != '-' ||
        separator2 != '-' ||
        (input >> std::ws, !input.eof())
    ) {
        throw std::invalid_argument(
            "Date must be YYYY-MM-DD: " + date_string
        );
    }

    Date date{
        std::chrono::year{year_value},
        std::chrono::month{
            static_cast<unsigned>(month_value)
        },
        std::chrono::day{
            static_cast<unsigned>(day_value)
        }
    };

    if (!date.ok()) {
        throw std::invalid_argument(
            "Invalid calendar date: " + date_string
        );
    }

    return date;
}


std::string format_date(Date date) {
    char buffer[16];

    std::snprintf(
        buffer,
        sizeof(buffer),
        "%04d-%02u-%02u",
        static_cast<int>(date.year()),
        static_cast<unsigned>(date.month()),
        static_cast<unsigned>(date.day())
    );

    return buffer;
}


void validate_bond(const Bond& bond) {

    if (!(bond.face_value > 0.0)) {
        throw std::invalid_argument(
            "Face value must be positive"
        );
    }

    if (
        !std::isfinite(bond.face_value) ||
        !std::isfinite(bond.coupon_rate) ||
        bond.coupon_rate < 0.0
    ) {
        throw std::invalid_argument(
            "Invalid face value or coupon rate"
        );
    }

    if (
        bond.payments_per_year <= 0 ||
        12 % bond.payments_per_year != 0
    ) {
        throw std::invalid_argument(
            "Payment frequency must be a positive divisor of 12"
        );
    }

    if (
        !bond.issue_date.ok() ||
        !bond.maturity_date.ok()
    ) {
        throw std::invalid_argument(
            "Invalid issue or maturity date"
        );
    }

    if (
        std::chrono::sys_days{bond.maturity_date} <=
        std::chrono::sys_days{bond.issue_date}
    ) {
        throw std::invalid_argument(
            "Maturity date must be after issue date"
        );
    }
}

} // namespace bond_engine
