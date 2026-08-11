#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "rsa/core/types.hpp"

namespace rsa::data {

class PriceMatrix {
 public:
  static PriceMatrix from_points(const std::vector<PricePoint>& points);

  [[nodiscard]] const std::vector<Date>& dates() const noexcept;
  [[nodiscard]] const std::vector<std::string>& symbols() const noexcept;
  [[nodiscard]] std::size_t rows() const noexcept;
  [[nodiscard]] std::size_t columns() const noexcept;
  [[nodiscard]] bool contains(const std::string& symbol) const;
  [[nodiscard]] Series series(const std::string& symbol) const;
  [[nodiscard]] Series log_returns(const std::string& symbol) const;

 private:
  std::vector<Date> dates_;
  std::vector<std::string> symbols_;
  std::unordered_map<std::string, std::size_t> column_by_symbol_;
  std::vector<std::vector<double>> prices_;
};

}  // namespace rsa::data
