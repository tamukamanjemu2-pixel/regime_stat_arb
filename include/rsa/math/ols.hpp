#pragma once

#include "rsa/core/types.hpp"

namespace rsa::math {

struct OlsFit {
  double alpha{};
  double beta{};
  double r_squared{};
  Series residuals;
};

OlsFit fit_ols(const Series& y, const Series& x);

}  // namespace rsa::math
