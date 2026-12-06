
#pragma once

#include <chrono>
#include <stdexcept>
#include <string>
#include <vector>

namespace bond_engine {

using Date = std::chrono::year_month_day;

enum class DayCount {
    ACT_ACT,
    ACT_360,
    ACT_365,
    THIRTY_360_US
};

struct Bond {
    std::string id{"DEMO-BOND"};

    double face_value{1000.0};
    double coupon_rate{0.08};

    Date issue_date{
        std::chrono::year{2024} / 1 / 1
    };

    Date maturity_date{
        std::chrono::year{2029} / 1 / 1
    };

    int payments_per_year{2};

    DayCount day_count{DayCount::ACT_ACT};
};

struct CashFlow {
    Date date;
    double amount{};
    bool principal{};
};

struct PriceResult {
    double dirty_price{};
    double accrued_interest{};
    double clean_price{};
};

// Converts a YYYY-MM-DD string into a calendar date.
Date parse_date(const std::string& text);

// Converts a calendar date into YYYY-MM-DD format.
std::string format_date(Date date);

// Validates bond terms and throws std::invalid_argument
// if the bond configuration is invalid.
void validate_bond(const Bond& bond);

} // namespace bond_engine
