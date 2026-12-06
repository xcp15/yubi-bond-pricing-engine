# Yubi Engineering Campus Challenge — Problem 1

A deterministic C++20 fixed-income bond pricing engine for fixed-rate bullet bonds. The engine validates bond terms, generates coupon cash flows, applies selectable day-count conventions, calculates clean and dirty prices and accrued interest, solves yield-to-maturity (YTM) using bisection, and reports duration and convexity.

It also provides a separate point price-demand elasticity calculation from two observed price/quantity pairs.

## Features

- Bond input validation and calendar-date handling using `std::chrono`
- Backward-generated coupon schedules with end-of-month adjustment
- ACT/ACT ISDA, ACT/360, ACT/365 and simplified 30/360 US day-count conventions
- Dirty price, clean price and accrued interest
- YTM calculation using bounded bisection
- Macaulay duration, modified duration and convexity
- Batch processing of normalized bond data from CSV
- Optional two-observation price-demand elasticity
- Automated correctness and invariant tests
- Docker-based Linux build and execution

## Build and run on Windows

Requirements:
- CMake 3.20 or newer
- A C++20 compiler (MSVC or GCC)

From the repository root, run:

```powershell
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

This configures the project, builds the library and executables, runs CTest, and executes the demo.

To run the demo separately:

```cmd
build\bond_pricer.exe --demo
```

To run the test suite separately:

```cmd
ctest --test-dir build --output-on-failure
```

## Docker build and execution

Build the image:

```cmd
docker build -t yubi-bond-engine .
```

Run the demo:

```cmd
docker run --rm yubi-bond-engine
```

Process the sample CSV:

```cmd
docker run --rm -v "%cd%/data:/data" yubi-bond-engine --input /data/sample_bonds.csv
```

The Docker build compiles the project and runs the test suite in its build stage. The runtime stage uses the GCC 14 environment to provide a compatible C++ standard library.

## CSV input format

The CSV reader expects the following columns in this exact order:

```csv
bond_id,face_value,coupon_rate,issue_date,maturity_date,payments_per_year,day_count,settlement_date,market_yield,p1,q1,p2,q2
```

Required fields:
- `bond_id`: bond identifier
- `face_value`: principal amount
- `coupon_rate`: annual coupon rate as a decimal (for example, `0.08` for 8%)
- `issue_date`, `maturity_date`, `settlement_date`: dates in `YYYY-MM-DD` format
- `payments_per_year`: coupon frequency (1, 2, 4 or 12 are supported by the intended instrument conventions)
- `day_count`: `ACT_ACT`, `ACT_360`, `ACT_365` or `THIRTY_360_US`
- `market_yield`: annual yield as a decimal

Optional elasticity fields:
- `p1`, `q1`, `p2`, `q2`: two observed price/quantity pairs. Supply all four or leave all four empty.

The parser handles ordinary unquoted comma-separated fields and trims surrounding whitespace, including Windows line endings. Quoted CSV fields, embedded commas, and escaped quotes are not supported. The sample file is normalized demonstration data, not raw NSE market data.

## Architecture

- `Bond`: instrument terms, date parsing and validation
- `day_count`: year-fraction calculations
- `schedule`: coupon date and cash-flow generation
- `pricing`: discounting, accrued interest, clean/dirty price and YTM
- `analytics`: duration, convexity and point elasticity
- `main`: command-line demo and CSV processing
- `tests`: automated correctness and invariant checks

## Assumptions and limitations

The implementation supports fixed-rate bullet bonds with regular coupon frequencies. It does not implement holiday calendars, business-day adjustments, ex-coupon rules, floating-rate resets, amortization, callable features, market-curve bootstrapping, or irregular first/last coupon stubs.

The 30/360 US implementation is simplified and should be validated against the exact market convention required for production use. Pricing uses nominal annual yield compounded at coupon frequency. The engine is single-threaded.

The elasticity helper calculates a two-point estimate from supplied observations. It does not infer a full market demand curve, and traded volume should not automatically be interpreted as quantity demanded.

The sample bond data is illustrative, not a market quote or investment recommendation.