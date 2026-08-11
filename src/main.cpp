#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>

#include "rsa/backtest/backtester.hpp"
#include "rsa/data/csv_reader.hpp"
#include "rsa/data/price_matrix.hpp"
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

    const rsa::backtest::PairBacktester backtester(
        rsa::BacktestConfig{1'000'000.0, 1.0, 2.0, 0.0});
    const auto result = backtester.run(matrix.dates(), y, x, signals);

    std::cout << std::fixed << std::setprecision(4);
    std::cout << "rows=" << matrix.rows() << " signals=" << signals.size() << '\n';
    std::cout << "total_return=" << result.total_return * 100.0 << "%\n";
    std::cout << "annualized_volatility=" << result.annualized_volatility * 100.0 << "%\n";
    std::cout << "sharpe=" << result.sharpe << '\n';
    std::cout << "max_drawdown=" << result.max_drawdown * 100.0 << "%\n";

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
