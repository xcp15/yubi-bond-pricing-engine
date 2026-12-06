# Problem 1 — High-Precision Bond Pricing Engine

**Candidate Name:** Jeevesh Sure  
**Institution & Roll Identifier:** Vellore Institute of Technology – AP | 23BCB7095  
**GitHub Repository:** https://github.com/xcp15/yubi-bond-pricing-engine  
**Target Commit Hash:** ff5dfc716413c42773b10888648e5e50ee3d837e

## 1. Problem Definition

Develop a deterministic bond pricing engine that values fixed-rate bonds using contractual terms, settlement dates and market yields. The system makes its supported date conventions and pricing assumptions explicit.

## 2. Solution Approach and Use Case

The engine accepts normalized bond terms and market inputs, validates them, generates coupon cash flows, discounts remaining payments and calculates clean price, dirty price and accrued interest. It recovers yield-to-maturity from an observed dirty price using bisection. It also calculates duration, convexity and optional two-point price-demand elasticity from supplied observations.

A command-line interface supports both a demonstration bond and batch processing of normalized CSV input.

## 3. User Interface

The application provides two modes:

- `bond_pricer --demo`: runs a built-in illustrative bond valuation.
- `bond_pricer --input <file.csv>`: processes multiple normalized bond records and reports pricing and risk metrics.

The project also provides a Windows PowerShell build script and a Docker-based Linux execution path.

## 4. Architecture and Mathematical Approach

The C++20 implementation separates bond validation, day-count calculations, schedule generation, pricing and analytics. Calendar dates use `std::chrono`.

Cash flows are discounted using nominal annual yield compounded at coupon frequency. Accrued interest is calculated using the selected day-count convention. YTM is solved through bounded bisection rather than a derivative-based solver. Risk analytics report Macaulay duration, modified duration and convexity.

Supported day-count conventions are ACT/ACT ISDA, ACT/360, ACT/365 and simplified 30/360 US.

## 5. Invariants, Concurrency and Edge Conditions

Automated tests cover schedule generation, end-of-month dates, leap years, positive pricing, clean-price/dirty-price reconciliation, price-yield direction, YTM round-trip, accrued interest, duration, convexity, day-count calculations and elasticity behavior.

Invalid bond terms, dates and pricing inputs are rejected. The implementation is single-threaded; parallel batch processing is not claimed.

## 6. Empirical Benchmarks and Verification

Verification performed:

- Windows/MSVC build completed successfully.
- Windows CTest suite passed; latest reported total test time was 0.13 seconds.
- PowerShell build script completed successfully, including tests and demo execution.
- Docker Linux build completed successfully using GCC 14.
- Docker demo executed successfully.
- Docker CSV test processed 3 sample bonds with 0 failed rows.

The 0.13-second figure is the observed test-suite runtime, not pricing throughput. No independent high-volume throughput benchmark or market-convention certification is claimed. Results depend on the execution environment and sample inputs.

## 7. Trade-Offs and Scalability Limits

The implementation prioritizes transparent calculations, deterministic behavior and a dependency-light C++20 design. It currently supports regular fixed-rate bullet bonds only. Holiday calendars, business-day adjustments, irregular coupon stubs, floating-rate instruments, amortization, callable features and yield-curve bootstrapping are outside scope.

The CSV reader supports normalized, unquoted comma-separated fields in a fixed column order. It is not a general-purpose CSV parser and does not directly ingest raw exchange files.

At 10x workload, the next steps would be profiling, immutable schedule reuse where safe, a bounded worker pool and serial-versus-parallel numerical equivalence tests.

## 8. AI Assistance Audit Log

AI assistance was used for implementation scaffolding, code review and debugging. Verification exposed issues that were corrected:

- A missing `<cmath>` include caused GCC compilation to fail on `std::isfinite`; the required header was added.
- The initial Docker runtime image had an older `libstdc++` than the GCC 14 build environment. The runtime stage was changed to use the matching GCC 14 environment.
- The initial CSV parser mishandled Windows CRLF line endings in the final field. Trimming surrounding whitespace fixed the issue.

These fixes were verified through subsequent local builds, tests and Docker execution.