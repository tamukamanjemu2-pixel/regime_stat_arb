#include "rsa/data/price_matrix.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <stdexcept>
#include <unordered_map>

namespace rsa::data {

PriceMatrix PriceMatrix::from_points(const std::vector<PricePoint>& points) {
  if (points.empty()) {
    throw std::invalid_argument("Cannot build a PriceMatrix from no price points");
  }

  std::map<Date, std::unordered_map<std::string, double>> by_date;
  std::vector<std::string> symbols;

  for (const auto& point : points) {
    if (point.date.empty() || point.symbol.empty()) {
      throw std::invalid_argument("Price points must have non-empty date and symbol values");
    }
    if (!std::isfinite(point.close) || point.close <= 0.0) {
      throw std::invalid_argument("Close prices must be positive finite values");
    }

    by_date[point.date][point.symbol] = point.close;
    symbols.push_back(point.symbol);
  }

  std::sort(symbols.begin(), symbols.end());
  symbols.erase(std::unique(symbols.begin(), symbols.end()), symbols.end());

  PriceMatrix matrix;
  matrix.symbols_ = symbols;
  for (std::size_t i = 0; i < matrix.symbols_.size(); ++i) {
    matrix.column_by_symbol_.emplace(matrix.symbols_[i], i);
  }

  for (const auto& [date, prices_for_date] : by_date) {
    if (prices_for_date.size() != matrix.symbols_.size()) {
      continue;
    }

    std::vector<double> row(matrix.symbols_.size());
    bool complete = true;
    for (std::size_t col = 0; col < matrix.symbols_.size(); ++col) {
      const auto found = prices_for_date.find(matrix.symbols_[col]);
      if (found == prices_for_date.end()) {
        complete = false;
        break;
      }
      row[col] = found->second;
    }

    if (complete) {
      matrix.dates_.push_back(date);
      matrix.prices_.push_back(std::move(row));
    }
  }

  if (matrix.prices_.empty()) {
    throw std::runtime_error("No complete dates remained after aligning symbols");
  }

  return matrix;
}

const std::vector<Date>& PriceMatrix::dates() const noexcept {
  return dates_;
}

const std::vector<std::string>& PriceMatrix::symbols() const noexcept {
  return symbols_;
}

std::size_t PriceMatrix::rows() const noexcept {
  return prices_.size();
}

std::size_t PriceMatrix::columns() const noexcept {
  return symbols_.size();
}

bool PriceMatrix::contains(const std::string& symbol) const {
  return column_by_symbol_.contains(symbol);
}

Series PriceMatrix::series(const std::string& symbol) const {
  const auto found = column_by_symbol_.find(symbol);
  if (found == column_by_symbol_.end()) {
    throw std::out_of_range("Unknown symbol: " + symbol);
  }

  Series values;
  values.reserve(prices_.size());
  for (const auto& row : prices_) {
    values.push_back(row[found->second]);
  }
  return values;
}

Series PriceMatrix::log_returns(const std::string& symbol) const {
  const auto prices = series(symbol);
  if (prices.size() < 2) {
    return {};
  }

  Series returns;
  returns.reserve(prices.size() - 1);
  for (std::size_t i = 1; i < prices.size(); ++i) {
    returns.push_back(std::log(prices[i] / prices[i - 1]));
  }
  return returns;
}

}  // namespace rsa::data
