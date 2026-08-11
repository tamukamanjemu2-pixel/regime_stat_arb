#pragma once

#include <vector>

#include "rsa/core/types.hpp"

namespace rsa::regime {

enum class RegimeLabel {
  Unknown,
  MeanReverting,
  Trending,
  HighVolatility,
  BrokenRelationship
};

struct RegimeState {
  Date date;
  RegimeLabel label{RegimeLabel::Unknown};
  double confidence{};
};

class RegimeModel {
 public:
  virtual ~RegimeModel() = default;

  [[nodiscard]] virtual std::vector<RegimeState> infer(const Series& residuals,
                                                       const std::vector<Date>& dates) const = 0;
};

}  // namespace rsa::regime
