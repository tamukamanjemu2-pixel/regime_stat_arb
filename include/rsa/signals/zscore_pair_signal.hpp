#pragma once

#include <cstddef>
#include <vector>

#include "rsa/core/types.hpp"

namespace rsa::signals {

struct ZScorePairSignalConfig {
  std::size_t lookback{60};
  double entry_z{2.0};
  double exit_z{0.5};
};

class ZScorePairSignal {
 public:
  explicit ZScorePairSignal(ZScorePairSignalConfig config);

  [[nodiscard]] std::vector<PairSignal> generate(const std::vector<Date>& dates,
                                                 const Series& y,
                                                 const Series& x) const;

 private:
  ZScorePairSignalConfig config_;
};

}  // namespace rsa::signals
