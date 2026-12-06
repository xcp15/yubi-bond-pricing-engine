
#include "bond_engine/analytics.hpp"
#include "bond_engine/bond.hpp"
#include "bond_engine/pricing.hpp"
#include "bond_engine/schedule.hpp"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace bond_engine;

namespace {

// Remove spaces, tabs and Windows/Linux line endings.
std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");

    if (first == std::string::npos) {
        return "";
    }

    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

// Split a simple comma-separated CSV row.
std::vector<std::string> split_csv(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;

    while (std::getline(stream, field, ',')) {
        fields.push_back(trim(field));
    }

    // Preserve a final empty column.
    if (!line.empty() && line.back() == ',') {
        fields.emplace_back();
    }

    return fields;
}

// Parse and validate a floating-point number.
double number(const std::string& value, const std::string& name) {
    const std::string cleaned = trim(value);

    if (cleaned.empty()) {
        throw std::invalid_argument("Missing value: " + name);
    }

    std::size_t used = 0;
    double result = std::stod(cleaned, &used);

    if (used != cleaned.size() || !std::isfinite(result)) {
        throw std::invalid_argument("Invalid number: " + name);
    }

    return result;
}

// Parse an integer frequency.
int integer(const std::string& value, const std::string& name) {
    const double parsed = number(value, name);

    if (std::floor(parsed) != parsed ||
        parsed < 1 || parsed > 12) {
        throw std::invalid_argument("Invalid integer: " + name);
    }

    return static_cast<int>(parsed);
}

// Convert CSV convention names into DayCount values.
DayCount parse_day_count(const std::string& value) {
    if (value == "ACT_ACT") return DayCount::ACT_ACT;
    if (value == "ACT_360") return DayCount::ACT_360;
    if (value == "ACT_365") return DayCount::ACT_365;
    if (value == "THIRTY_360_US") return DayCount::THIRTY_360_US;

    throw std::invalid_argument(
        "Unknown day-count convention: " + value
    );
}

// Process all bonds from a normalized CSV file.
void process_csv(const std::string& path) {
    std::ifstream file(path);

    if (!file) {
        throw std::runtime_error("Cannot open CSV file: " + path);
    }

    std::string line;

    if (!std::getline(file, line)) {
        throw std::runtime_error("CSV file is empty.");
    }

    const auto header = split_csv(line);

    const std::vector<std::string> required = {
        "bond_id",
        "face_value",
        "coupon_rate",
        "issue_date",
        "maturity_date",
        "payments_per_year",
        "day_count",
        "settlement_date",
        "market_yield"
    };

    if (header.size() < required.size()) {
        throw std::runtime_error("CSV header has too few columns.");
    }

    for (std::size_t i = 0; i < required.size(); ++i) {
        if (header[i] != required[i]) {
            throw std::runtime_error(
                "Unexpected CSV column " +
                std::to_string(i + 1) +
                ": expected " + required[i]
            );
        }
    }

    std::cout << std::fixed << std::setprecision(6);

    std::cout
        << "BOND PRICING RESULTS\n"
        << "============================================================\n";

    std::size_t processed = 0;
    std::size_t failed = 0;
    std::size_t row_number = 1;

    while (std::getline(file, line)) {
        ++row_number;

        if (trim(line).empty()) {
            continue;
        }

        try {
            const auto fields = split_csv(line);

            if (fields.size() < 9) {
                throw std::invalid_argument(
                    "Expected at least 9 columns."
                );
            }

            Bond bond;

            bond.id = fields[0];
            bond.face_value = number(fields[1], "face_value");
            bond.coupon_rate = number(fields[2], "coupon_rate");
            bond.issue_date = parse_date(fields[3]);
            bond.maturity_date = parse_date(fields[4]);

            bond.payments_per_year =
                integer(fields[5], "payments_per_year");

            bond.day_count = parse_day_count(fields[6]);

            const Date settlement = parse_date(fields[7]);

            const double market_yield =
                number(fields[8], "market_yield");

            validate_bond(bond);

            const auto price =
                price_bond(bond, settlement, market_yield);

            const auto risk =
                risk_metrics(bond, settlement, market_yield);

            const double ytm =
                yield_to_maturity(
                    bond,
                    settlement,
                    price.dirty_price
                );

            std::cout
                << "\nBond: " << bond.id
                << "\nDirty Price: " << price.dirty_price
                << "\nClean Price: " << price.clean_price
                << "\nAccrued Interest: " << price.accrued_interest
                << "\nImplied YTM: " << ytm * 100.0 << "%"
                << "\nMacaulay Duration: "
                << risk.macaulay_duration
                << "\nModified Duration: "
                << risk.modified_duration
                << "\nConvexity: " << risk.convexity;

            // Optional elasticity observations.
            if (fields.size() >= 13 &&
                !fields[9].empty() &&
                !fields[10].empty() &&
                !fields[11].empty() &&
                !fields[12].empty()) {

                const double elasticity =
                    demand_price_elasticity(
                        number(fields[9], "p1"),
                        number(fields[10], "q1"),
                        number(fields[11], "p2"),
                        number(fields[12], "q2")
                    );

                std::cout
                    << "\nObserved Price-Demand Elasticity: "
                    << elasticity;
            }

            std::cout << '\n';

            ++processed;
        }
        catch (const std::exception& error) {
            ++failed;

            std::cerr
                << "\nSkipping CSV row "
                << row_number << ": "
                << error.what() << '\n';
        }
    }

    std::cout
        << "\n============================================================"
        << "\nProcessed: " << processed
        << "\nFailed: " << failed
        << '\n';

    if (processed == 0) {
        throw std::runtime_error(
            "No valid bond rows were processed."
        );
    }
}

// Run the built-in demonstration.
void run_demo() {
    Bond bond;

    const Date settlement = parse_date("2026-01-01");
    const double market_yield = 0.07;

    const auto price =
        price_bond(bond, settlement, market_yield);

    const auto risk =
        risk_metrics(bond, settlement, market_yield);

    const double ytm =
        yield_to_maturity(
            bond,
            settlement,
            price.dirty_price
        );

    std::cout << std::fixed << std::setprecision(6);

    std::cout
        << "YUBI BOND PRICING ENGINE\n"
        << "Bond: " << bond.id
        << "\nDirty Price: " << price.dirty_price
        << "\nClean Price: " << price.clean_price
        << "\nAccrued Interest: " << price.accrued_interest
        << "\nImplied YTM: " << ytm * 100.0 << "%"
        << "\nMacaulay Duration: " << risk.macaulay_duration
        << "\nModified Duration: " << risk.modified_duration
        << "\nConvexity: " << risk.convexity
        << '\n';
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--demo") {
            run_demo();
            return 0;
        }

        if (argc == 3 && std::string(argv[1]) == "--input") {
            process_csv(argv[2]);
            return 0;
        }

        std::cerr
            << "Usage:\n"
            << "  bond_pricer --demo\n"
            << "  bond_pricer --input <file.csv>\n";

        return 2;
    }
    catch (const std::exception& error) {
        std::cerr
            << "ERROR: " << error.what() << '\n';

        return 1;
    }
}
