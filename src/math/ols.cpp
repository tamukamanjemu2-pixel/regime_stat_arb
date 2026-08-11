#include "rsa/math/ols.hpp"

#include <cmath>
#include <stdexcept>

#include "rsa/math/statistics.hpp"

namespace rsa::math {

OlsFit fit_ols(const Series& y, const Series& x) {
  if (y.size() != x.size()) {
    throw std::invalid_argument("OLS inputs must have matching lengths");
  }
  if (y.size() < 3) {
    throw std::invalid_argument("OLS requires at least three observations");
  }

  const auto x_var = variance(x);
  if (std::abs(x_var) < 1e-12) {
    throw std::invalid_argument("OLS independent variable has near-zero variance");
  }

  const auto beta = covariance(y, x) / x_var;
  const auto alpha = mean(y) - beta * mean(x);

  Series residuals;
  residuals.reserve(y.size());
  for (std::size_t i = 0; i < y.size(); ++i) {
    residuals.push_back(y[i] - alpha - beta * x[i]);
  }

  const auto y_mean = mean(y);
  double ss_res = 0.0;
  double ss_tot = 0.0;
  for (std::size_t i = 0; i < y.size(); ++i) {
    ss_res += residuals[i] * residuals[i];
    const auto centered = y[i] - y_mean;
    ss_tot += centered * centered;
  }

  const auto r_squared = ss_tot > 0.0 ? 1.0 - (ss_res / ss_tot) : 0.0;
  return OlsFit{alpha, beta, r_squared, std::move(residuals)};
}

}  // namespace rsa::math
