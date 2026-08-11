#include "rsa/data/csv_reader.hpp"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace rsa::data {
namespace {

std::string trim(std::string value) {
  const auto begin = value.find_first_not_of(" \t\r\n");
  if (begin == std::string::npos) {
    return {};
  }
  const auto end = value.find_last_not_of(" \t\r\n");
  return value.substr(begin, end - begin + 1);
}

std::vector<std::string> split_csv_line(const std::string& line) {
  std::vector<std::string> fields;
  std::string current;
  bool in_quotes = false;

  for (char ch : line) {
    if (ch == '"') {
      in_quotes = !in_quotes;
      continue;
    }
    if (ch == ',' && !in_quotes) {
      fields.push_back(trim(current));
      current.clear();
      continue;
    }
    current.push_back(ch);
  }

  fields.push_back(trim(current));
  return fields;
}

std::unordered_map<std::string, std::size_t> header_index(const std::vector<std::string>& header) {
  std::unordered_map<std::string, std::size_t> index;
  for (std::size_t i = 0; i < header.size(); ++i) {
    index.emplace(header[i], i);
  }
  return index;
}

std::size_t required_column(const std::unordered_map<std::string, std::size_t>& header,
                            const std::string& name) {
  const auto found = header.find(name);
  if (found == header.end()) {
    throw std::runtime_error("CSV is missing required column: " + name);
  }
  return found->second;
}

}  // namespace

std::vector<PricePoint> load_price_points(const std::filesystem::path& path) {
  std::ifstream input(path);
  if (!input) {
    throw std::runtime_error("Could not open CSV file: " + path.string());
  }

  std::string line;
  if (!std::getline(input, line)) {
    throw std::runtime_error("CSV file is empty: " + path.string());
  }

  const auto header = header_index(split_csv_line(line));
  const auto date_col = required_column(header, "date");
  const auto symbol_col = required_column(header, "symbol");
  const auto close_col = required_column(header, "close");

  std::vector<PricePoint> points;
  std::size_t line_number = 1;

  while (std::getline(input, line)) {
    ++line_number;
    if (trim(line).empty() || trim(line).starts_with("#")) {
      continue;
    }

    const auto fields = split_csv_line(line);
    const auto max_col = std::max({date_col, symbol_col, close_col});
    if (fields.size() <= max_col) {
      throw std::runtime_error("Malformed CSV row at line " + std::to_string(line_number));
    }

    PricePoint point;
    point.date = fields[date_col];
    point.symbol = fields[symbol_col];

    try {
      point.close = std::stod(fields[close_col]);
    } catch (const std::exception&) {
      throw std::runtime_error("Invalid close value at line " + std::to_string(line_number));
    }

    points.push_back(std::move(point));
  }

  return points;
}

}  // namespace rsa::data
