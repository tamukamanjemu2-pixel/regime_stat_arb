#pragma once

#include <cstddef>

#include "rsa/core/types.hpp"

namespace rsa::math {

double mean(const Series& values);
double variance(const Series& values);
double standard_deviation(const Series& values);
double covariance(const Series& lhs, const Series& rhs);
double max_drawdown(const Series& nav);
Series percentage_returns(const Series& values);
Series slice(const Series& values, std::size_t begin, std::size_t end);
double annualized_volatility(const Series& daily_returns, double periods_per_year = 252.0);
double sharpe_ratio(const Series& daily_returns, double periods_per_year = 252.0);

}  // namespace rsa::math
