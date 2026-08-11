#pragma once

#include <filesystem>
#include <vector>

#include "rsa/core/types.hpp"

namespace rsa::data {

std::vector<PricePoint> load_price_points(const std::filesystem::path& path);

}  // namespace rsa::data
