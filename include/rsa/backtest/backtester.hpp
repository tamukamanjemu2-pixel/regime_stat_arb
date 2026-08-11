#pragma once

#include <vector>

#include "rsa/core/types.hpp"

namespace rsa::backtest {

class PairBacktester {
 public:
  explicit PairBacktester(BacktestConfig config);

  [[nodiscard]] BacktestResult run(const std::vector<Date>& dates,
                                   const Series& y_prices,
                                   const Series& x_prices,
                                   const std::vector<PairSignal>& signals) const;

 private:
  BacktestConfig config_;
};

}  // namespace rsa::backtest
