#include "rsa/backtest/backtester.hpp"

#include <cmath>
#include <stdexcept>
#include <unordered_map>

#include "rsa/math/statistics.hpp"

namespace rsa::backtest {
namespace {

bool almost_zero(double value) {
  return std::abs(value) < 1e-9;
}

double traded_notional_cost(double delta_shares,
                            double price,
                            double transaction_cost_bps,
                            double fixed_cost_per_order) {
  if (almost_zero(delta_shares)) {
    return 0.0;
  }
  return std::abs(delta_shares * price) * transaction_cost_bps / 10'000.0 + fixed_cost_per_order;
}

}  // namespace

PairBacktester::PairBacktester(BacktestConfig config) : config_(config) {
  if (config_.initial_capital <= 0.0) {
    throw std::invalid_argument("Initial capital must be positive");
  }
  if (config_.target_gross_leverage < 0.0) {
    throw std::invalid_argument("Target gross leverage cannot be negative");
  }
  if (config_.transaction_cost_bps < 0.0 || config_.fixed_cost_per_order < 0.0) {
    throw std::invalid_argument("Transaction costs cannot be negative");
  }
}

BacktestResult PairBacktester::run(const std::vector<Date>& dates,
                                   const Series& y_prices,
                                   const Series& x_prices,
                                   const std::vector<PairSignal>& signals) const {
  if (dates.size() != y_prices.size() || y_prices.size() != x_prices.size()) {
    throw std::invalid_argument("Backtest dates and prices must have matching lengths");
  }
  if (dates.empty()) {
    return {};
  }

  std::unordered_map<Date, PairSignal> signal_by_date;
  for (const auto& signal : signals) {
    signal_by_date.emplace(signal.date, signal);
  }

  double nav = config_.initial_capital;
  double y_shares = 0.0;
  double x_shares = 0.0;

  BacktestResult result;
  result.snapshots.reserve(dates.size());

  for (std::size_t i = 0; i < dates.size(); ++i) {
    double daily_pnl = 0.0;
    if (i > 0) {
      daily_pnl += y_shares * (y_prices[i] - y_prices[i - 1]);
      daily_pnl += x_shares * (x_prices[i] - x_prices[i - 1]);
      nav += daily_pnl;
    }

    const auto found_signal = signal_by_date.find(dates[i]);
    if (found_signal != signal_by_date.end()) {
      const auto& signal = found_signal->second;
      double target_y_shares = y_shares;
      double target_x_shares = x_shares;

      if (signal.action == SignalAction::Exit) {
        target_y_shares = 0.0;
        target_x_shares = 0.0;
      } else if (signal.action == SignalAction::EnterLongSpread ||
                 signal.action == SignalAction::EnterShortSpread) {
        const auto direction = signal.action == SignalAction::EnterLongSpread ? 1.0 : -1.0;
        const auto denominator = 1.0 + std::abs(signal.beta);
        const auto target_gross = nav * config_.target_gross_leverage;
        const auto y_notional = direction * target_gross / denominator;
        const auto x_notional = direction * -signal.beta * target_gross / denominator;
        target_y_shares = y_notional / y_prices[i];
        target_x_shares = x_notional / x_prices[i];
      }

      const auto y_delta = target_y_shares - y_shares;
      const auto x_delta = target_x_shares - x_shares;
      const auto costs =
          traded_notional_cost(y_delta,
                               y_prices[i],
                               config_.transaction_cost_bps,
                               config_.fixed_cost_per_order) +
          traded_notional_cost(x_delta,
                               x_prices[i],
                               config_.transaction_cost_bps,
                               config_.fixed_cost_per_order);
      nav -= costs;
      daily_pnl -= costs;
      y_shares = target_y_shares;
      x_shares = target_x_shares;
    }

    const auto y_exposure = y_shares * y_prices[i];
    const auto x_exposure = x_shares * x_prices[i];
    result.snapshots.push_back(PortfolioSnapshot{dates[i],
                                                 nav,
                                                 daily_pnl,
                                                 std::abs(y_exposure) + std::abs(x_exposure),
                                                 y_exposure + x_exposure,
                                                 y_shares,
                                                 x_shares});
  }

  Series nav_series;
  nav_series.reserve(result.snapshots.size());
  for (const auto& snapshot : result.snapshots) {
    nav_series.push_back(snapshot.nav);
  }

  const auto returns = math::percentage_returns(nav_series);
  result.total_return = (nav / config_.initial_capital) - 1.0;
  result.annualized_volatility = math::annualized_volatility(returns);
  result.sharpe = math::sharpe_ratio(returns);
  result.max_drawdown = math::max_drawdown(nav_series);

  return result;
}

}  // namespace rsa::backtest
