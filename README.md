# Regime-Aware Statistical Arbitrage

This project builds a C++ research pipeline for adaptive pairs and small-basket statistical arbitrage.

The first slice is intentionally conservative: it implements a static pair-trading baseline with clean interfaces for market data, hedge-ratio estimation, signal generation, and transaction-cost-aware backtesting. Regime detection and adaptive basket construction will plug into this spine next.

## Build

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

Run the sample:

```bash
./build/regime_stat_arb data/sample_prices.csv AAA BBB
```

CSV input is long-form:

```csv
date,symbol,close
2024-01-02,AAA,100.00
2024-01-02,BBB,50.00
```

## Roadmap

1. Foundation: data ingestion, aligned price matrix, OLS hedge ratio, rolling spread z-score, pair backtest.
2. Residual diagnostics: ADF-style stationarity checks, half-life estimation, hedge-ratio stability tests.
3. Adaptive universe selection: within-sector pair and basket candidate generation.
4. Basket construction: PCA and sparse regression synthetic pairs.
5. Regime detection: residual-dynamics clustering, change-point detection, and HMM regimes.
6. Regime-aware trading: state-specific thresholds, position sizing, stop logic, and cost filters.
7. Research validation: walk-forward optimization, out-of-sample robustness, and performance attribution by regime.

## Current Assumptions

- Orders are filled at the current close after a signal is observed, so PnL starts from the next bar.
- The baseline pair spread is `y - alpha - beta * x`.
- A long-spread position buys `y` and sells `beta * x`; a short-spread position does the reverse.
- Transaction costs are modeled as basis points on traded notional plus an optional fixed per-symbol order charge.
