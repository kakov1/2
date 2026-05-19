#pragma once

#include <cstdint>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <vector>

namespace app {

namespace fs = std::filesystem;

using Json = nlohmann::json;

} // namespace app