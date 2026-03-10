/**
 * @file string.cpp
 * @brief String utility implementations
 */

#include "mini_http/core/string.hpp"

namespace mini_http {
namespace string {

std::vector<std::string_view> split(
    std::string_view sv,
    std::string_view delimiter
) {
    std::vector<std::string_view> result;

    if (delimiter.empty()) {
        // If delimiter is empty, return the whole string
        if (!sv.empty()) {
            result.push_back(sv);
        }
        return result;
    }

    while (!sv.empty()) {
        const auto pos = sv.find(delimiter);
        if (pos == std::string_view::npos) {
            result.push_back(sv);
            break;
        }
        result.push_back(sv.substr(0, pos));
        sv.remove_prefix(pos + delimiter.size());
    }

    return result;
}

} // namespace string
} // namespace mini_http
