#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace rsa {

using Date = std::string;
using Series = std::vector<double>;

struct PricePoint {
  Date date;
  std::string symbol;
  double close{};
};

enum class SignalAction {
  Hold,
  EnterLongSpread,
  EnterShortSpread,
  Exit
};

struct PairSignal {
  Date date;
  double alpha{};
  double beta{};
  double spread{};
  double z_score{};
  SignalAction action{SignalAction::Hold};
};

struct BacktestConfig {
  double initial_capital{1'000'000.0};
  double target_gross_leverage{1.0};
  double transaction_cost_bps{2.0};
  double fixed_cost_per_order{0.0};
};

struct PortfolioSnapshot {
  Date date;
  double nav{};
  double daily_pnl{};
  double gross_exposure{};
  double net_exposure{};
  double y_shares{};
  double x_shares{};
};

struct BacktestResult {
  std::vector<PortfolioSnapshot> snapshots;
  double total_return{};
  double annualized_volatility{};
  double sharpe{};
  double max_drawdown{};
};

}  // namespace rsa
