#include "rsa/regime/rule_based_regime_model.hpp"

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <stdexcept>
#include <vector>

#include "rsa/diagnostics/residual_diagnostics.hpp"

namespace rsa::regime {
namespace {

double median(std::vector<double> values) {
  if (values.empty()) {
    return 0.0;
  }

  const auto mid = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
  std::nth_element(values.begin(), mid, values.end());
  auto result = *mid;

  if (values.size() % 2 == 0) {
    const auto lower_mid = values.begin() + static_cast<std::ptrdiff_t>((values.size() / 2) - 1);
    std::nth_element(values.begin(), lower_mid, values.end());
    result = (*lower_mid + result) / 2.0;
  }

  return result;
}

RegimeState classify(const Date& date,
                     const diagnostics::ResidualDiagnostics& diagnostics,
                     double baseline_volatility,
                     const RuleBasedRegimeConfig& config) {
  if (!std::isfinite(diagnostics.half_life) || diagnostics.mean_reversion_speed >= 0.0) {
    return RegimeState{date, RegimeLabel::BrokenRelationship, 0.85};
  }

  const auto high_volatility =
      baseline_volatility > 1e-12 &&
      diagnostics.volatility >= config.high_volatility_multiplier * baseline_volatility;
  if (high_volatility) {
    return RegimeState{date, RegimeLabel::HighVolatility, 0.75};
  }

  const auto trending = diagnostics.lag1_autocorrelation >= config.trending_autocorrelation &&
                        diagnostics.zero_crossing_rate < config.min_zero_crossing_rate;
  if (trending) {
    return RegimeState{date, RegimeLabel::Trending, 0.70};
  }

  const auto mean_reverting =
      diagnostics.half_life <= config.max_mean_reverting_half_life &&
      diagnostics.zero_crossing_rate >= config.min_zero_crossing_rate;
  if (mean_reverting) {
    const auto speed_score =
        std::clamp(1.0 - diagnostics.half_life / config.max_mean_reverting_half_life, 0.0, 1.0);
    const auto crossing_score = std::clamp(diagnostics.zero_crossing_rate, 0.0, 1.0);
    return RegimeState{date, RegimeLabel::MeanReverting, 0.50 + 0.40 * speed_score +
                                                       0.10 * crossing_score};
  }

  return RegimeState{date, RegimeLabel::BrokenRelationship, 0.60};
}

}  // namespace

RuleBasedResidualRegimeModel::RuleBasedResidualRegimeModel(RuleBasedRegimeConfig config)
    : config_(config) {
  if (config_.lookback < 5) {
    throw std::invalid_argument("Rule-based regime lookback must be at least five observations");
  }
  if (config_.max_mean_reverting_half_life <= 0.0) {
    throw std::invalid_argument("Maximum mean-reverting half-life must be positive");
  }
  if (config_.high_volatility_multiplier <= 1.0) {
    throw std::invalid_argument("High-volatility multiplier must be greater than one");
  }
  if (config_.min_zero_crossing_rate < 0.0 || config_.min_zero_crossing_rate > 1.0) {
    throw std::invalid_argument("Minimum zero-crossing rate must be in [0, 1]");
  }
  if (config_.trending_autocorrelation < -1.0 || config_.trending_autocorrelation > 1.0) {
    throw std::invalid_argument("Trending autocorrelation threshold must be in [-1, 1]");
  }
}

std::vector<RegimeState> RuleBasedResidualRegimeModel::infer(
    const Series& residuals,
    const std::vector<Date>& dates) const {
  const auto rolling =
      diagnostics::rolling_residual_diagnostics(dates, residuals, config_.lookback);

  std::vector<RegimeState> states;
  states.reserve(rolling.size());

  std::vector<double> volatility_history;
  volatility_history.reserve(rolling.size());

  for (const auto& point : rolling) {
    volatility_history.push_back(point.diagnostics.volatility);
    const auto enough_history =
        volatility_history.size() >= config_.min_volatility_baseline_windows;
    const auto baseline_volatility =
        enough_history ? median(volatility_history) : point.diagnostics.volatility;
    states.push_back(classify(point.date, point.diagnostics, baseline_volatility, config_));
  }

  return states;
}

const char* to_string(RegimeLabel label) noexcept {
  switch (label) {
    case RegimeLabel::Unknown:
      return "unknown";
    case RegimeLabel::MeanReverting:
      return "mean_reverting";
    case RegimeLabel::Trending:
      return "trending";
    case RegimeLabel::HighVolatility:
      return "high_volatility";
    case RegimeLabel::BrokenRelationship:
      return "broken_relationship";
  }
  return "unknown";
}

}  // namespace rsa::regime
