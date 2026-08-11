#pragma once

#include <cstddef>

#include "rsa/regime/regime_model.hpp"

namespace rsa::regime {

struct RuleBasedRegimeConfig {
  std::size_t lookback{20};
  double max_mean_reverting_half_life{10.0};
  double high_volatility_multiplier{2.0};
  double min_zero_crossing_rate{0.10};
  double trending_autocorrelation{0.80};
  std::size_t min_volatility_baseline_windows{5};
};

class RuleBasedResidualRegimeModel final : public RegimeModel {
 public:
  explicit RuleBasedResidualRegimeModel(RuleBasedRegimeConfig config);

  [[nodiscard]] std::vector<RegimeState> infer(const Series& residuals,
                                               const std::vector<Date>& dates) const override;

 private:
  RuleBasedRegimeConfig config_;
};

[[nodiscard]] const char* to_string(RegimeLabel label) noexcept;

}  // namespace rsa::regime
