
#include "bond_engine/analytics.hpp"
#include "bond_engine/bond.hpp"
#include "bond_engine/cashflow.hpp"
#include "bond_engine/pricing.hpp"

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

using namespace bond_engine;

int main(int argc, char* argv[]) {

    try {

        // Validate command-line arguments.
        if (
            argc > 2 ||
            (argc == 2 && std::string(argv[1]) != "--demo")
        ) {
            std::cerr
                << "Usage: bond_pricer [--demo]\n";

            return 2;
        }

        std::cout
            << "========================================\n"
            << "       YUBI BOND PRICING ENGINE\n"
            << "========================================\n"
            << "C++20 Fixed-Income Valuation System\n\n";

        // Initialize bond and market parameters.
        Bond bond;

        const Date settlement =
            parse_date("2026-01-01");

        const double market_yield = 0.07;

        // Validate bond inputs.
        validate_bond(bond);

        // Generate future cash flows.
        const auto cashflows =
            generate_cashflows(bond);

        // Calculate bond price.
        const auto pricing =
            price_bond(
                bond,
                settlement,
                market_yield
            );

        // Calculate risk metrics.
        const auto risk =
            risk_metrics(
                bond,
                settlement,
                market_yield
            );

        // Calculate implied yield from dirty price.
        const double implied_yield =
            yield_to_maturity(
                bond,
                settlement,
                pricing.dirty_price
            );

        // Display valuation results.
        std::cout << std::fixed
                  << std::setprecision(6);

        std::cout
            << "BOND INFORMATION\n"
            << "----------------------------------------\n"
            << "Bond ID:              " << bond.id << '\n'
            << "Settlement Date:      "
            << format_date(settlement) << '\n'
            << "Face Value:           "
            << bond.face_value << '\n'
            << "Coupon Rate:          "
            << bond.coupon_rate * 100.0 << "%\n"
            << "Market Yield:         "
            << market_yield * 100.0 << "%\n"
            << "Payment Frequency:    "
            << bond.payments_per_year << '\n';

        std::cout
            << "\nPRICING RESULTS\n"
            << "----------------------------------------\n"
            << "Cash Flow Count:      "
            << cashflows.size() << '\n'
            << "Dirty Price:          "
            << pricing.dirty_price << '\n'
            << "Accrued Interest:     "
            << pricing.accrued_interest << '\n'
            << "Clean Price:          "
            << pricing.clean_price << '\n'
            << "Implied YTM:          "
            << implied_yield * 100.0 << "%\n";

        std::cout
            << "\nRISK ANALYTICS\n"
            << "----------------------------------------\n"
            << "Macaulay Duration:    "
            << risk.macaulay_duration
            << " years\n"
            << "Modified Duration:    "
            << risk.modified_duration
            << " years\n"
            << "Convexity:            "
            << risk.convexity << '\n';

        // Display generated cash-flow schedule.
        std::cout
            << "\nCASH FLOW SCHEDULE\n"
            << "----------------------------------------\n"
            << std::left
            << std::setw(18) << "Payment Date"
            << std::right
            << std::setw(18) << "Cash Flow"
            << '\n';

        std::cout
            << "----------------------------------------\n";

        for (const auto& cashflow : cashflows) {

            std::cout
                << std::left
                << std::setw(18)
                << format_date(cashflow.date)
                << std::right
                << std::setw(18)
                << cashflow.amount
                << '\n';
        }

        std::cout
            << "----------------------------------------\n"
            << "\nPricing completed successfully.\n";

        return 0;

    }
    catch (const std::exception& error) {

        std::cerr
            << "\nERROR: "
            << error.what()
            << '\n';

        return 1;
    }
}
