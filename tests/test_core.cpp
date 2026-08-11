#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>

#include "rsa/backtest/backtester.hpp"
#include "rsa/data/csv_reader.hpp"
#include "rsa/data/price_matrix.hpp"
#include "rsa/math/ols.hpp"
#include "rsa/math/statistics.hpp"
#include "rsa/signals/zscore_pair_signal.hpp"

namespace {

bool near(double actual, double expected, double tolerance = 1e-9) {
  return std::abs(actual - expected) <= tolerance;
}

void test_statistics() {
  const rsa::Series values{1.0, 2.0, 3.0, 4.0};
  assert(near(rsa::math::mean(values), 2.5));
  assert(near(rsa::math::variance(values), 1.6666666666666667));
  assert(near(rsa::math::covariance(values, values), rsa::math::variance(values)));
}

void test_ols() {
  const rsa::Series x{1.0, 2.0, 3.0, 4.0, 5.0};
  const rsa::Series y{3.0, 5.0, 7.0, 9.0, 11.0};
  const auto fit = rsa::math::fit_ols(y, x);
  assert(near(fit.alpha, 1.0));
  assert(near(fit.beta, 2.0));
  assert(near(fit.r_squared, 1.0));
}

void test_price_matrix_and_pipeline() {
  const auto csv_path = std::filesystem::path(RSA_TEST_DATA_DIR) / "sample_prices.csv";
  const auto points = rsa::data::load_price_points(csv_path);
  const auto matrix = rsa::data::PriceMatrix::from_points(points);

  assert(matrix.contains("AAA"));
  assert(matrix.contains("BBB"));
  assert(matrix.rows() >= 30);

  const auto y = matrix.series("AAA");
  const auto x = matrix.series("BBB");

  const rsa::signals::ZScorePairSignal signal_model(
      rsa::signals::ZScorePairSignalConfig{20, 1.25, 0.25});
  const auto signals = signal_model.generate(matrix.dates(), y, x);
  assert(!signals.empty());

  const rsa::backtest::PairBacktester backtester(
      rsa::BacktestConfig{100'000.0, 1.0, 1.0, 0.0});
  const auto result = backtester.run(matrix.dates(), y, x, signals);
  assert(result.snapshots.size() == matrix.rows());
  assert(std::isfinite(result.snapshots.back().nav));
}

}  // namespace

int main() {
  test_statistics();
  test_ols();
  test_price_matrix_and_pipeline();
  std::cout << "all tests passed\n";
  return 0;
}
