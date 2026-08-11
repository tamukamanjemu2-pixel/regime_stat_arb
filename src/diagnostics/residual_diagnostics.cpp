#include "rsa/diagnostics/residual_diagnostics.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "rsa/math/statistics.hpp"

namespace rsa::diagnostics {
namespace {

double safe_standard_deviation(const Series& values) {
  return values.size() < 2 ? 0.0 : math::standard_deviation(values);
}

double lag1_autocorrelation(const Series& values) {
  if (values.size() < 3) {
    return 0.0;
  }

  Series current;
  Series lagged;
  current.reserve(values.size() - 1);
  lagged.reserve(values.size() - 1);

  for (std::size_t i = 1; i < values.size(); ++i) {
    current.push_back(values[i]);
    lagged.push_back(values[i - 1]);
  }

  const auto current_sd = safe_standard_deviation(current);
  const auto lagged_sd = safe_standard_deviation(lagged);
  if (current_sd < 1e-12 || lagged_sd < 1e-12) {
    return 0.0;
  }

  return math::covariance(current, lagged) / (current_sd * lagged_sd);
}

double zero_crossing_rate(const Series& values) {
  if (values.size() < 2) {
    return 0.0;
  }

  const auto center = math::mean(values);
  std::size_t crossings = 0;
  std::size_t comparable_pairs = 0;

  for (std::size_t i = 1; i < values.size(); ++i) {
    const auto previous = values[i - 1] - center;
    const auto current = values[i] - center;
    if (std::abs(previous) < 1e-12 || std::abs(current) < 1e-12) {
      continue;
    }
    ++comparable_pairs;
    if ((previous < 0.0 && current > 0.0) || (previous > 0.0 && current < 0.0)) {
      ++crossings;
    }
  }

  if (comparable_pairs == 0) {
    return 0.0;
  }
  return static_cast<double>(crossings) / static_cast<double>(comparable_pairs);
}

double finite_or_zero(double value) {
  return std::isfinite(value) ? value : 0.0;
}

}  // namespace

ResidualDiagnostics analyze_residuals(const Series& residuals) {
  if (residuals.size() < 3) {
    throw std::invalid_argument("Residual diagnostics require at least three observations");
  }

  Series lagged;
  Series current;
  Series delta;
  lagged.reserve(residuals.size() - 1);
  current.reserve(residuals.size() - 1);
  delta.reserve(residuals.size() - 1);

  for (std::size_t i = 1; i < residuals.size(); ++i) {
    lagged.push_back(residuals[i - 1]);
    current.push_back(residuals[i]);
    delta.push_back(residuals[i] - residuals[i - 1]);
  }

  double ar1_phi = 0.0;
  double speed = 0.0;
  if (safe_standard_deviation(lagged) >= 1e-12) {
    const auto lagged_variance = math::variance(lagged);
    ar1_phi = math::covariance(current, lagged) / lagged_variance;
    speed = math::covariance(delta, lagged) / lagged_variance;
  }

  const auto half_life =
      speed < -1e-12 ? -std::log(2.0) / speed : std::numeric_limits<double>::infinity();

  return ResidualDiagnostics{residuals.size(),
                             math::mean(residuals),
                             safe_standard_deviation(residuals),
                             finite_or_zero(lag1_autocorrelation(residuals)),
                             ar1_phi,
                             speed,
                             half_life,
                             zero_crossing_rate(residuals)};
}

std::vector<DatedResidualDiagnostics> rolling_residual_diagnostics(const std::vector<Date>& dates,
                                                                   const Series& residuals,
                                                                   std::size_t lookback) {
  if (dates.size() != residuals.size()) {
    throw std::invalid_argument("Diagnostic dates and residuals must have matching lengths");
  }
  if (lookback < 3) {
    throw std::invalid_argument("Rolling residual diagnostics require lookback >= 3");
  }
  if (residuals.size() < lookback) {
    return {};
  }

  std::vector<DatedResidualDiagnostics> diagnostics;
  diagnostics.reserve(residuals.size() - lookback + 1);

  for (std::size_t end = lookback; end <= residuals.size(); ++end) {
    const auto window = math::slice(residuals, end - lookback, end);
    diagnostics.push_back(DatedResidualDiagnostics{dates[end - 1], analyze_residuals(window)});
  }

  return diagnostics;
}

HedgeRatioStability analyze_hedge_ratio_stability(const Series& betas, double z_threshold) {
  if (betas.empty()) {
    return {};
  }
  if (z_threshold <= 0.0) {
    throw std::invalid_argument("Hedge ratio z threshold must be positive");
  }

  const auto avg = math::mean(betas);
  const auto vol = safe_standard_deviation(betas);
  double max_abs_change = 0.0;
  for (std::size_t i = 1; i < betas.size(); ++i) {
    max_abs_change = std::max(max_abs_change, std::abs(betas[i] - betas[i - 1]));
  }

  const auto latest = betas.back();
  const auto latest_abs_z = vol > 1e-12 ? std::abs((latest - avg) / vol) : 0.0;
  return HedgeRatioStability{betas.size(),
                             avg,
                             vol,
                             latest,
                             max_abs_change,
                             latest_abs_z,
                             latest_abs_z >= z_threshold};
}

}  // namespace rsa::diagnostics
