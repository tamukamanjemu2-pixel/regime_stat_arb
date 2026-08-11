#include "rsa/signals/zscore_pair_signal.hpp"

#include <cmath>
#include <stdexcept>

#include "rsa/math/ols.hpp"
#include "rsa/math/statistics.hpp"

namespace rsa::signals {
namespace {

enum class SpreadSide {
  Flat,
  Long,
  Short
};

}  // namespace

ZScorePairSignal::ZScorePairSignal(ZScorePairSignalConfig config) : config_(config) {
  if (config_.lookback < 3) {
    throw std::invalid_argument("Signal lookback must be at least three observations");
  }
  if (config_.entry_z <= 0.0 || config_.exit_z < 0.0) {
    throw std::invalid_argument("Signal z-score thresholds must be non-negative");
  }
  if (config_.exit_z >= config_.entry_z) {
    throw std::invalid_argument("Exit z-score must be lower than entry z-score");
  }
}

std::vector<PairSignal> ZScorePairSignal::generate(const std::vector<Date>& dates,
                                                   const Series& y,
                                                   const Series& x) const {
  if (dates.size() != y.size() || y.size() != x.size()) {
    throw std::invalid_argument("Signal dates and prices must have matching lengths");
  }
  if (y.size() <= config_.lookback) {
    return {};
  }

  std::vector<PairSignal> signals;
  signals.reserve(y.size() - config_.lookback);

  SpreadSide side = SpreadSide::Flat;

  for (std::size_t t = config_.lookback; t < y.size(); ++t) {
    const auto y_window = math::slice(y, t - config_.lookback, t);
    const auto x_window = math::slice(x, t - config_.lookback, t);
    const auto fit = math::fit_ols(y_window, x_window);

    const auto residual_mean = math::mean(fit.residuals);
    const auto residual_sd = math::standard_deviation(fit.residuals);
    if (residual_sd < 1e-12) {
      continue;
    }

    const auto spread = y[t] - fit.alpha - fit.beta * x[t];
    const auto z_score = (spread - residual_mean) / residual_sd;
    auto action = SignalAction::Hold;

    if (side == SpreadSide::Flat && z_score <= -config_.entry_z) {
      side = SpreadSide::Long;
      action = SignalAction::EnterLongSpread;
    } else if (side == SpreadSide::Flat && z_score >= config_.entry_z) {
      side = SpreadSide::Short;
      action = SignalAction::EnterShortSpread;
    } else if (side == SpreadSide::Long && std::abs(z_score) <= config_.exit_z) {
      side = SpreadSide::Flat;
      action = SignalAction::Exit;
    } else if (side == SpreadSide::Short && std::abs(z_score) <= config_.exit_z) {
      side = SpreadSide::Flat;
      action = SignalAction::Exit;
    }

    signals.push_back(PairSignal{dates[t], fit.alpha, fit.beta, spread, z_score, action});
  }

  return signals;
}

}  // namespace rsa::signals
