#include "rsa/math/statistics.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace rsa::math {

double mean(const Series& values) {
  if (values.empty()) {
    throw std::invalid_argument("Cannot compute mean of an empty series");
  }
  return std::accumulate(values.begin(), values.end(), 0.0) / static_cast<double>(values.size());
}

double variance(const Series& values) {
  if (values.size() < 2) {
    throw std::invalid_argument("Variance requires at least two observations");
  }

  const auto avg = mean(values);
  double total = 0.0;
  for (double value : values) {
    const auto diff = value - avg;
    total += diff * diff;
  }
  return total / static_cast<double>(values.size() - 1);
}

double standard_deviation(const Series& values) {
  return std::sqrt(variance(values));
}

double covariance(const Series& lhs, const Series& rhs) {
  if (lhs.size() != rhs.size()) {
    throw std::invalid_argument("Covariance series must have matching lengths");
  }
  if (lhs.size() < 2) {
    throw std::invalid_argument("Covariance requires at least two observations");
  }

  const auto lhs_mean = mean(lhs);
  const auto rhs_mean = mean(rhs);
  double total = 0.0;
  for (std::size_t i = 0; i < lhs.size(); ++i) {
    total += (lhs[i] - lhs_mean) * (rhs[i] - rhs_mean);
  }
  return total / static_cast<double>(lhs.size() - 1);
}

Series percentage_returns(const Series& values) {
  if (values.size() < 2) {
    return {};
  }

  Series returns;
  returns.reserve(values.size() - 1);
  for (std::size_t i = 1; i < values.size(); ++i) {
    if (values[i - 1] == 0.0) {
      throw std::invalid_argument("Cannot compute return from zero previous value");
    }
    returns.push_back((values[i] / values[i - 1]) - 1.0);
  }
  return returns;
}

Series slice(const Series& values, std::size_t begin, std::size_t end) {
  if (begin > end || end > values.size()) {
    throw std::out_of_range("Invalid series slice bounds");
  }
  return Series(values.begin() + static_cast<std::ptrdiff_t>(begin),
                values.begin() + static_cast<std::ptrdiff_t>(end));
}

double annualized_volatility(const Series& daily_returns, double periods_per_year) {
  if (daily_returns.size() < 2) {
    return 0.0;
  }
  return standard_deviation(daily_returns) * std::sqrt(periods_per_year);
}

double sharpe_ratio(const Series& daily_returns, double periods_per_year) {
  if (daily_returns.size() < 2) {
    return 0.0;
  }
  const auto vol = annualized_volatility(daily_returns, periods_per_year);
  if (vol == 0.0) {
    return 0.0;
  }
  return (mean(daily_returns) * periods_per_year) / vol;
}

double max_drawdown(const Series& nav) {
  if (nav.empty()) {
    return 0.0;
  }

  double peak = nav.front();
  double worst = 0.0;
  for (double value : nav) {
    peak = std::max(peak, value);
    if (peak > 0.0) {
      worst = std::min(worst, (value / peak) - 1.0);
    }
  }
  return worst;
}

}  // namespace rsa::math
