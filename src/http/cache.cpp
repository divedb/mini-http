/**
 * @file cache.cpp
 * @brief HTTP Caching headers implementation
 */

#include "mini_http/http/cache.hpp"
#include "mini_http/core/string.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <sys/stat.h>

namespace mini_http {
namespace http {

// ============================================================================
// Helper for hash-based ETag generation
// ============================================================================

namespace {

// Simple hash function for ETag generation (not cryptographic, but sufficient for ETags)
std::string simple_hash(std::string_view data) {
    std::uint64_t hash = 5381;
    for (char c : data) {
        hash = ((hash << 5) + hash) + static_cast<unsigned char>(c);
    }

    // Convert to hex
    std::ostringstream oss;
    oss << std::hex << std::setfill('0') << std::setw(16) << hash;
    return oss.str();
}

} // anonymous namespace

// ============================================================================
// etag Implementation
// ============================================================================

etag::etag(std::string value)
    : value_(std::move(value))
    , weakness_(weakness::strong) {}

etag::etag(std::string value, weakness w)
    : value_(std::move(value))
    , weakness_(w) {}

Result<etag> etag::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<etag>(error::code::bad_header_value);
}

etag etag::parse_throw(std::string_view value) {
    auto result = parse(value);
    if (!result) {
        throw std::runtime_error("ETag parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<etag> etag::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return std::nullopt;
    }

    weakness w = weakness::strong;
    std::string_view etag_value = value;

    // Check for weak indicator
    if (value.size() >= 2 && value[0] == 'W' && value[1] == '/') {
        w = weakness::weak;
        etag_value = value.substr(2);
    }

    // Must be quoted
    if (etag_value.size() < 2 || etag_value.front() != '"' || etag_value.back() != '"') {
        return std::nullopt;
    }

    // Extract value (without quotes)
    std::string v(etag_value.substr(1, etag_value.size() - 2));

    // Validate: no unescaped quotes inside
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (v[i] == '"' && (i == 0 || v[i-1] != '\\')) {
            return std::nullopt;
        }
    }

    return etag(std::move(v), w);
}

etag etag::strong(std::string value) {
    return etag(std::move(value), weakness::strong);
}

etag etag::weak(std::string value) {
    return etag(std::move(value), weakness::weak);
}

etag etag::from_content(std::string_view content) {
    return etag::strong(simple_hash(content));
}

etag etag::from_file_info(std::uint64_t size, std::int64_t mtime) {
    std::ostringstream oss;
    oss << std::hex << size << "-" << mtime;
    return etag::weak(oss.str());
}

bool etag::strong_equals(const etag& other) const noexcept {
    if (is_weak() || other.is_weak()) {
        return false;
    }
    return value_ == other.value_;
}

bool etag::weak_equals(const etag& other) const noexcept {
    return value_ == other.value_;
}

std::string etag::to_string() const {
    std::string result;
    if (is_weak()) {
        result = "W/";
    }
    result += '"';
    for (char c : value_) {
        if (c == '"' || c == '\\') {
            result += '\\';
        }
        result += c;
    }
    result += '"';
    return result;
}

bool etag::operator==(const etag& other) const noexcept {
    return weakness_ == other.weakness_ && value_ == other.value_;
}

// ============================================================================
// etag_list Implementation
// ============================================================================

Result<etag_list> etag_list::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<etag_list>(error::code::bad_header_value);
}

etag_list etag_list::parse_throw(std::string_view value) {
    auto result = parse(value);
    if (!result) {
        throw std::runtime_error("ETag list parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<etag_list> etag_list::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return std::nullopt;
    }

    // Check for wildcard
    if (value == "*") {
        return etag_list::wildcard();
    }

    etag_list list;

    // Parse comma-separated ETags
    std::size_t pos = 0;
    while (pos < value.size()) {
        // Skip whitespace
        while (pos < value.size() && std::isspace(static_cast<unsigned char>(value[pos]))) {
            ++pos;
        }

        if (pos >= value.size()) {
            break;
        }

        // Find the end of this ETag (handles quoted strings)
        std::size_t start = pos;

        // Check for weak indicator
        if (pos + 1 < value.size() && value[pos] == 'W' && value[pos + 1] == '/') {
            pos += 2;
        }

        if (pos >= value.size() || value[pos] != '"') {
            return std::nullopt;
        }

        // Find matching quote
        ++pos; // skip opening quote
        while (pos < value.size() && value[pos] != '"') {
            if (value[pos] == '\\' && pos + 1 < value.size()) {
                pos += 2; // skip escaped character
            } else {
                ++pos;
            }
        }

        if (pos >= value.size()) {
            return std::nullopt; // No closing quote
        }
        ++pos; // skip closing quote

        // Parse this ETag
        auto et = etag::try_parse(value.substr(start, pos - start));
        if (!et) {
            return std::nullopt;
        }
        list.add(std::move(*et));

        // Skip comma and whitespace
        while (pos < value.size() && std::isspace(static_cast<unsigned char>(value[pos]))) {
            ++pos;
        }
        if (pos < value.size() && value[pos] == ',') {
            ++pos;
        }
    }

    if (list.empty()) {
        return std::nullopt;
    }

    return list;
}

etag_list etag_list::wildcard() {
    etag_list list;
    list.wildcard_ = true;
    return list;
}

void etag_list::add(etag e) {
    if (!wildcard_) {
        etags_.push_back(std::move(e));
    }
}

bool etag_list::remove(const etag& e) {
    auto it = std::find(etags_.begin(), etags_.end(), e);
    if (it != etags_.end()) {
        etags_.erase(it);
        return true;
    }
    return false;
}

bool etag_list::empty() const noexcept {
    return etags_.empty() && !wildcard_;
}

std::size_t etag_list::size() const noexcept {
    return etags_.size();
}

bool etag_list::matches_weak(const etag& e) const noexcept {
    if (wildcard_) {
        return true;
    }
    for (const auto& et : etags_) {
        if (et.weak_equals(e)) {
            return true;
        }
    }
    return false;
}

bool etag_list::matches_strong(const etag& e) const noexcept {
    if (wildcard_) {
        return true;
    }
    if (e.is_weak()) {
        return false;
    }
    for (const auto& et : etags_) {
        if (!et.is_weak() && et.value() == e.value()) {
            return true;
        }
    }
    return false;
}

std::string etag_list::to_string() const {
    if (wildcard_) {
        return "*";
    }
    std::string result;
    for (std::size_t i = 0; i < etags_.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += etags_[i].to_string();
    }
    return result;
}

// ============================================================================
// last_modified Implementation
// ============================================================================

last_modified::last_modified(time_point time)
    : time_(time) {}

last_modified::last_modified(std::time_t time)
    : time_(std::chrono::system_clock::from_time_t(time)) {}

Result<last_modified> last_modified::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<last_modified>(error::code::bad_header_value);
}

last_modified last_modified::parse_throw(std::string_view value) {
    auto result = parse(value);
    if (!result) {
        throw std::runtime_error("Last-Modified parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<last_modified> last_modified::try_parse(std::string_view value) noexcept {
    // Parse RFC 1123 date format
    value = string::trim(value);
    if (value.empty()) {
        return std::nullopt;
    }

    // Expected format: "Wed, 21 Oct 2015 07:28:00 GMT"
    if (value.size() < 29) {
        return std::nullopt;
    }

    std::tm tm = {};
    std::string date_str(value);

    // Try RFC 1123 format first
    {
        std::istringstream iss(date_str);
        iss >> std::get_time(&tm, "%a, %d %b %Y %H:%M:%S GMT");

        if (!iss.fail()) {
            tm.tm_isdst = 0; // Not daylight saving
            std::time_t time = std::mktime(&tm);
            if (time != -1) {
                // mktime interprets tm as local time, but input is GMT
                // We need to adjust for timezone
                time -= ::timezone;
                return last_modified(time);
            }
        }
    }

    // Try RFC 850 format: "Wednesday, 21-Oct-15 07:28:00 GMT"
    {
        std::istringstream iss(date_str);
        iss >> std::get_time(&tm, "%A, %d-%b-%y %H:%M:%S GMT");

        if (!iss.fail()) {
            tm.tm_isdst = 0;
            std::time_t time = std::mktime(&tm);
            if (time != -1) {
                time -= ::timezone;
                return last_modified(time);
            }
        }
    }

    // Try ANSI C asctime format: "Wed Oct 21 07:28:00 2015"
    {
        std::istringstream iss(date_str);
        iss >> std::get_time(&tm, "%a %b %d %H:%M:%S %Y");

        if (!iss.fail()) {
            tm.tm_isdst = 0;
            std::time_t time = std::mktime(&tm);
            if (time != -1) {
                time -= ::timezone;
                return last_modified(time);
            }
        }
    }

    return std::nullopt;
}

last_modified last_modified::now() {
    return last_modified(std::chrono::system_clock::now());
}

std::optional<last_modified> last_modified::from_file(std::string_view path) noexcept {
    struct stat st;
    if (stat(std::string(path).c_str(), &st) != 0) {
        return std::nullopt;
    }
    return last_modified(st.st_mtime);
}

std::time_t last_modified::time_t() const noexcept {
    return std::chrono::system_clock::to_time_t(time_);
}

std::string last_modified::to_string() const {
    std::time_t t = time_t();
    std::tm* tm = std::gmtime(&t);
    if (!tm) {
        return {};
    }

    std::ostringstream oss;
    oss << std::put_time(tm, "%a, %d %b %Y %H:%M:%S GMT");
    return oss.str();
}

bool last_modified::operator==(const last_modified& other) const noexcept {
    return time_ == other.time_;
}

bool last_modified::operator<(const last_modified& other) const noexcept {
    return time_ < other.time_;
}

bool last_modified::operator<=(const last_modified& other) const noexcept {
    return time_ <= other.time_;
}

bool last_modified::operator>(const last_modified& other) const noexcept {
    return time_ > other.time_;
}

bool last_modified::operator>=(const last_modified& other) const noexcept {
    return time_ >= other.time_;
}

// ============================================================================
// if_modified_since Implementation
// ============================================================================

if_modified_since::if_modified_since(time_point time)
    : time_(time)
    , has_value_(true) {}

if_modified_since::if_modified_since(const last_modified& lm)
    : time_(lm.time())
    , has_value_(true) {}

Result<if_modified_since> if_modified_since::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<if_modified_since>(error::code::bad_header_value);
}

if_modified_since if_modified_since::parse_throw(std::string_view value) {
    auto result = parse(value);
    if (!result) {
        throw std::runtime_error("If-Modified-Since parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<if_modified_since> if_modified_since::try_parse(std::string_view value) noexcept {
    auto lm = last_modified::try_parse(value);
    if (!lm) {
        return std::nullopt;
    }
    return if_modified_since(*lm);
}

void if_modified_since::set_time(time_point time) {
    time_ = time;
    has_value_ = true;
}

void if_modified_since::set(const last_modified& lm) {
    time_ = lm.time();
    has_value_ = true;
}

void if_modified_since::clear() noexcept {
    time_ = {};
    has_value_ = false;
}

bool if_modified_since::is_modified(time_point resource_time) const noexcept {
    if (!has_value_) {
        return true; // No condition, always modified
    }
    // Resource is modified if its time is later than the condition time
    return resource_time > time_;
}

bool if_modified_since::is_modified(const last_modified& lm) const noexcept {
    return is_modified(lm.time());
}

std::string if_modified_since::to_string() const {
    if (!has_value_) {
        return {};
    }
    last_modified lm(time_);
    return lm.to_string();
}

// ============================================================================
// cache_control Implementation
// ============================================================================

Result<cache_control> cache_control::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<cache_control>(error::code::bad_header_value);
}

cache_control cache_control::parse_throw(std::string_view value) {
    auto result = parse(value);
    if (!result) {
        throw std::runtime_error("Cache-Control parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<cache_control> cache_control::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return cache_control();
    }

    cache_control cc;

    // Parse comma-separated directives
    std::size_t pos = 0;
    while (pos < value.size()) {
        // Skip whitespace
        while (pos < value.size() && std::isspace(static_cast<unsigned char>(value[pos]))) {
            ++pos;
        }

        if (pos >= value.size()) {
            break;
        }

        // Find end of directive
        std::size_t end = pos;
        while (end < value.size() && value[end] != ',' && value[end] != '=') {
            ++end;
        }

        std::string directive = string::to_lower(std::string(string::trim(value.substr(pos, end - pos))));

        std::optional<std::uint64_t> arg;
        if (end < value.size() && value[end] == '=') {
            ++end; // skip '='
            std::size_t arg_start = end;
            while (end < value.size() && value[end] != ',') {
                ++end;
            }
            std::string arg_str(string::trim(value.substr(arg_start, end - arg_start)));

            // Parse as integer
            try {
                std::size_t idx;
                arg = std::stoull(arg_str, &idx);
                if (idx != arg_str.size()) {
                    return std::nullopt; // Extra characters
                }
            } catch (...) {
                return std::nullopt;
            }
        }

        // Apply directive
        if (directive == "no-cache") {
            cc.no_cache_ = true;
        } else if (directive == "no-store") {
            cc.no_store_ = true;
        } else if (directive == "no-transform") {
            cc.no_transform_ = true;
        } else if (directive == "only-if-cached") {
            // Client-only directive, we can ignore for server
        } else if (directive == "must-revalidate") {
            cc.must_revalidate_ = true;
        } else if (directive == "public") {
            cc.is_public_ = true;
        } else if (directive == "private") {
            cc.is_private_ = true;
        } else if (directive == "max-age") {
            if (arg) {
                cc.max_age_ = arg;
            }
        } else if (directive == "max-stale") {
            // Client-only directive
        } else if (directive == "min-fresh") {
            // Client-only directive
        } else if (directive == "stale-while-revalidate") {
            if (arg) {
                cc.stale_while_revalidate_ = arg;
            }
        } else if (directive == "stale-if-error") {
            if (arg) {
                cc.stale_if_error_ = arg;
            }
        } else if (directive == "immutable") {
            cc.immutable_ = true;
        }
        // Unknown directives are ignored

        // Skip comma
        pos = end;
        while (pos < value.size() && value[pos] != ',') {
            ++pos;
        }
        if (pos < value.size()) {
            ++pos;
        }
    }

    return cc;
}

cache_control cache_control::no_cache() {
    cache_control cc;
    cc.no_cache_ = true;
    return cc;
}

cache_control cache_control::no_store() {
    cache_control cc;
    cc.no_store_ = true;
    return cc;
}

cache_control cache_control::max_age(std::uint64_t seconds) {
    cache_control cc;
    cc.max_age_ = seconds;
    return cc;
}

cache_control cache_control::private_() {
    cache_control cc;
    cc.is_private_ = true;
    return cc;
}

cache_control cache_control::public_() {
    cache_control cc;
    cc.is_public_ = true;
    return cc;
}

std::optional<std::uint64_t> cache_control::max_age() const noexcept {
    return max_age_;
}

std::optional<std::uint64_t> cache_control::stale_while_revalidate() const noexcept {
    return stale_while_revalidate_;
}

std::optional<std::uint64_t> cache_control::stale_if_error() const noexcept {
    return stale_if_error_;
}

void cache_control::set_max_age(std::uint64_t seconds) {
    max_age_ = seconds;
}

void cache_control::set_stale_while_revalidate(std::uint64_t seconds) {
    stale_while_revalidate_ = seconds;
}

void cache_control::set_stale_if_error(std::uint64_t seconds) {
    stale_if_error_ = seconds;
}

std::string cache_control::to_string() const {
    std::vector<std::string> parts;

    if (no_cache_) parts.push_back("no-cache");
    if (no_store_) parts.push_back("no-store");
    if (no_transform_) parts.push_back("no-transform");
    if (must_revalidate_) parts.push_back("must-revalidate");
    if (is_public_) parts.push_back("public");
    if (is_private_) parts.push_back("private");
    if (immutable_) parts.push_back("immutable");
    if (max_age_) parts.push_back("max-age=" + std::to_string(*max_age_));
    if (stale_while_revalidate_) {
        parts.push_back("stale-while-revalidate=" + std::to_string(*stale_while_revalidate_));
    }
    if (stale_if_error_) {
        parts.push_back("stale-if-error=" + std::to_string(*stale_if_error_));
    }

    std::string result;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += parts[i];
    }
    return result;
}

bool cache_control::operator==(const cache_control& other) const noexcept {
    return no_cache_ == other.no_cache_ &&
           no_store_ == other.no_store_ &&
           must_revalidate_ == other.must_revalidate_ &&
           is_public_ == other.is_public_ &&
           is_private_ == other.is_private_ &&
           immutable_ == other.immutable_ &&
           no_transform_ == other.no_transform_ &&
           max_age_ == other.max_age_ &&
           stale_while_revalidate_ == other.stale_while_revalidate_ &&
           stale_if_error_ == other.stale_if_error_;
}

// ============================================================================
// Conditional Request Utilities
// ============================================================================

condition_result evaluate_if_match(
    const std::optional<etag_list>& if_match,
    const etag& resource_etag
) noexcept {
    if (!if_match.has_value()) {
        return condition_result::match; // No condition
    }

    if (if_match->matches_strong(resource_etag)) {
        return condition_result::match;
    }

    return condition_result::no_match;
}

condition_result evaluate_if_none_match(
    const std::optional<etag_list>& if_none_match,
    const etag& resource_etag
) noexcept {
    if (!if_none_match.has_value()) {
        return condition_result::match; // No condition
    }

    if (if_none_match->matches_weak(resource_etag)) {
        return condition_result::not_modified;
    }

    return condition_result::match;
}

condition_result evaluate_if_modified_since(
    const std::optional<if_modified_since>& ims,
    const last_modified& resource_lm
) noexcept {
    if (!ims.has_value() || !ims->has_value()) {
        return condition_result::match; // No condition
    }

    if (ims->is_modified(resource_lm)) {
        return condition_result::match;
    }

    return condition_result::not_modified;
}

condition_result evaluate_if_unmodified_since(
    const std::optional<last_modified>& if_unmodified_since,
    const last_modified& resource_lm
) noexcept {
    if (!if_unmodified_since.has_value()) {
        return condition_result::match; // No condition
    }

    if (resource_lm <= *if_unmodified_since) {
        return condition_result::match;
    }

    return condition_result::no_match;
}

etag generate_etag(std::string_view content) {
    return etag::from_content(content);
}

etag generate_weak_etag(std::uint64_t size, std::int64_t mtime) {
    return etag::from_file_info(size, mtime);
}

} // namespace http
} // namespace mini_http
