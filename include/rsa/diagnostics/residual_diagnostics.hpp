#pragma once

#include <cstddef>
#include <vector>

#include "rsa/core/types.hpp"

namespace rsa::diagnostics {

struct ResidualDiagnostics {
  std::size_t observations{};
  double mean{};
  double volatility{};
  double lag1_autocorrelation{};
  double ar1_phi{};
  double mean_reversion_speed{};
  double half_life{};
  double zero_crossing_rate{};
};

struct DatedResidualDiagnostics {
  Date date;
  ResidualDiagnostics diagnostics;
};

struct HedgeRatioStability {
  std::size_t observations{};
  double mean_beta{};
  double beta_volatility{};
  double latest_beta{};
  double max_abs_beta_change{};
  double latest_abs_z{};
  bool unstable{};
};

[[nodiscard]] ResidualDiagnostics analyze_residuals(const Series& residuals);

[[nodiscard]] std::vector<DatedResidualDiagnostics> rolling_residual_diagnostics(
    const std::vector<Date>& dates,
    const Series& residuals,
    std::size_t lookback);

[[nodiscard]] HedgeRatioStability analyze_hedge_ratio_stability(const Series& betas,
                                                                double z_threshold = 2.5);

}  // namespace rsa::diagnostics
