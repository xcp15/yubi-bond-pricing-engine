# Yubi Engineering Campus Challenge — Problem 1

A deterministic C++20 fixed-rate bond pricing prototype. It generates coupon cash flows, applies selectable day-count conventions, calculates dirty/clean price and accrued interest, solves yield-to-maturity by bisection, and reports duration/convexity. A point price-demand elasticity helper is included separately because demand data is not implied by bond terms.

## One-command build, test and run (Windows PowerShell)

Requires CMake 3.20+ and a C++20 compiler (Visual Studio 2022 Build Tools or MinGW-w64).

Run this from the repository root:

```powershell
.\build.ps1
```

The script configures, builds, runs tests and executes the demo. Requires CMake 3.20+ and a C++20 compiler (Visual Studio 2022 Build Tools or MinGW-w64).

## Architecture
- `Bond`: instrument terms and validation.
- `day_count`: ACT/ACT ISDA, ACT/360, ACT/365 and simplified 30/360 US.
- `schedule`: backward-generated coupon dates and cash flows.
- `pricing`: discounted cash flows, accrued interest, clean/dirty price and YTM bisection.
- `analytics`: duration, convexity and two-point demand elasticity.
- `tests`: executable invariant and numerical smoke tests.

## Model assumptions and limitations

This first submission supports fixed-rate bullet bonds with regular coupon frequency (annual, semiannual, quarterly, monthly). Coupon dates are generated backward from maturity, with end-of-month adjustment. No holiday calendar, ex-coupon rules, floating-rate resets, amortization, callable features, market curve bootstrapping, or irregular first/last coupon conventions are implemented. 30/360 US is a simplified implementation and should be independently validated against the exact market convention required. Pricing discounts remaining cash flows using nominal annual yield compounded at coupon frequency and the selected year fraction. Settlement is required to be on/after issue and before maturity.

The default demo bond is illustrative, not market data. Do not interpret output as investment advice or a tradable quote.
