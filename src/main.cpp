#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>

#include "rsa/backtest/backtester.hpp"
#include "rsa/data/csv_reader.hpp"
#include "rsa/data/price_matrix.hpp"
#include "rsa/diagnostics/residual_diagnostics.hpp"
#include "rsa/math/statistics.hpp"
#include "rsa/regime/rule_based_regime_model.hpp"
#include "rsa/signals/zscore_pair_signal.hpp"

namespace {

std::string action_name(rsa::SignalAction action) {
  switch (action) {
    case rsa::SignalAction::Hold:
      return "hold";
    case rsa::SignalAction::EnterLongSpread:
      return "enter_long_spread";
    case rsa::SignalAction::EnterShortSpread:
      return "enter_short_spread";
    case rsa::SignalAction::Exit:
      return "exit";
  }
  return "unknown";
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 4) {
    std::cerr << "Usage: " << argv[0] << " <prices.csv> <y_symbol> <x_symbol>\n";
    return 2;
  }

  try {
    const std::filesystem::path csv_path = argv[1];
    const std::string y_symbol = argv[2];
    const std::string x_symbol = argv[3];

    const auto points = rsa::data::load_price_points(csv_path);
    const auto matrix = rsa::data::PriceMatrix::from_points(points);

    if (!matrix.contains(y_symbol) || !matrix.contains(x_symbol)) {
      std::cerr << "CSV does not contain both requested symbols\n";
      return 2;
    }

    const auto y = matrix.series(y_symbol);
    const auto x = matrix.series(x_symbol);

    const rsa::signals::ZScorePairSignal signal_model(
        rsa::signals::ZScorePairSignalConfig{20, 1.5, 0.25});
    const auto signals = signal_model.generate(matrix.dates(), y, x);

    rsa::Series residuals;
    rsa::Series betas;
    std::vector<rsa::Date> signal_dates;
    residuals.reserve(signals.size());
    betas.reserve(signals.size());
    signal_dates.reserve(signals.size());
    for (const auto& signal : signals) {
      residuals.push_back(signal.spread);
      betas.push_back(signal.beta);
      signal_dates.push_back(signal.date);
    }

    const rsa::regime::RuleBasedResidualRegimeModel regime_model(
        rsa::regime::RuleBasedRegimeConfig{10, 7.5, 2.0, 0.10, 0.80, 5});
    const auto regimes = regime_model.infer(residuals, signal_dates);
    const auto hedge_stability = rsa::diagnostics::analyze_hedge_ratio_stability(betas);

    const rsa::backtest::PairBacktester backtester(
        rsa::BacktestConfig{1'000'000.0, 1.0, 2.0, 0.0});
    const auto result = backtester.run(matrix.dates(), y, x, signals);

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "rows=" << matrix.rows() << " signals=" << signals.size() << '\n';
    std::cout << "total_return=" << result.total_return * 100.0 << "%\n";
    std::cout << "annualized_volatility=" << result.annualized_volatility * 100.0 << "%\n";
    std::cout << "sharpe=" << result.sharpe << '\n';
    std::cout << "max_drawdown=" << result.max_drawdown * 100.0 << "%\n";

    std::map<std::string, std::size_t> regime_counts;
    for (const auto& regime : regimes) {
      ++regime_counts[rsa::regime::to_string(regime.label)];
    }

    std::cout << "\nregime_counts:\n";
    for (const auto& [label, count] : regime_counts) {
      std::cout << label << '=' << count << '\n';
    }

    if (!regimes.empty()) {
      const auto& latest_regime = regimes.back();
      std::cout << "\nlatest_regime=" << rsa::regime::to_string(latest_regime.label)
                << " confidence=" << latest_regime.confidence << '\n';
    }

    if (residuals.size() >= 10) {
      const auto latest_residual_diagnostics = rsa::diagnostics::analyze_residuals(
          rsa::math::slice(residuals, residuals.size() - 10, residuals.size()));
      std::cout << "latest_half_life=" << latest_residual_diagnostics.half_life << " bars\n";
      std::cout << "latest_ar1_phi=" << latest_residual_diagnostics.ar1_phi << '\n';
      std::cout << "latest_zero_crossing_rate="
                << latest_residual_diagnostics.zero_crossing_rate << '\n';
    }
    std::cout << "hedge_beta_mean=" << hedge_stability.mean_beta
              << " beta_vol=" << hedge_stability.beta_volatility
              << " latest_beta_z=" << hedge_stability.latest_abs_z
              << " unstable=" << std::boolalpha << hedge_stability.unstable << std::noboolalpha
              << '\n';

    std::cout << "\nnon_hold_signals:\n";
    for (const auto& signal : signals) {
      if (signal.action == rsa::SignalAction::Hold) {
        continue;
      }
      std::cout << signal.date << " action=" << action_name(signal.action)
                << " beta=" << signal.beta << " z=" << signal.z_score << '\n';
    }
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << '\n';
    return 1;
  }

  return 0;
}
