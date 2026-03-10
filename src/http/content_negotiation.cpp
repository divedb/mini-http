/**
 * @file content_negotiation.cpp
 * @brief HTTP Content Negotiation implementation
 */

#include "mini_http/http/content_negotiation.hpp"
#include "mini_http/core/string.hpp"

#include <algorithm>
#include <cctype>

namespace mini_http {
namespace http {

// ============================================================================
// qvalue Implementation
// ============================================================================

qvalue::qvalue(int q) {
    if (q < 0) q = 0;
    if (q > 1) q = 1;
    value_ = q * 1000;
}

qvalue::qvalue(float q) {
    if (q < 0.0f) q = 0.0f;
    if (q > 1.0f) q = 1.0f;
    value_ = static_cast<int>(q * 1000.0f + 0.5f);
    if (value_ > 1000) value_ = 1000;
}

Result<qvalue> qvalue::parse(std::string_view str) {
    auto result = try_parse(str);
    if (result) {
        return std::move(*result);
    }
    return fail<qvalue>(error::code::bad_header_value);
}

std::optional<qvalue> qvalue::try_parse(std::string_view str) noexcept {
    str = string::trim(str);
    if (str.empty()) {
        return qvalue::max();
    }

    // Parse as float
    try {
        std::size_t idx;
        float q = std::stof(std::string(str), &idx);

        // Check for extra characters
        while (idx < str.size() && std::isspace(static_cast<unsigned char>(str[idx]))) {
            ++idx;
        }
        if (idx != str.size()) {
            return std::nullopt;
        }

        if (q < 0.0f || q > 1.0f) {
            return std::nullopt;
        }

        return qvalue(q);
    } catch (...) {
        return std::nullopt;
    }
}

std::string qvalue::to_string() const {
    if (value_ == 1000) {
        return "1";
    } else if (value_ == 0) {
        return "0";
    } else if (value_ % 100 == 0) {
        // 0.1, 0.2, etc.
        return std::to_string(value_ / 1000) + "." + std::to_string((value_ / 100) % 10);
    } else if (value_ % 10 == 0) {
        // 0.12, 0.34, etc.
        return std::to_string(value_ / 1000) + "." +
               std::to_string((value_ / 100) % 10) +
               std::to_string((value_ / 10) % 10);
    } else {
        // Full precision
        return std::to_string(value_ / 1000) + "." +
               std::to_string((value_ / 100) % 10) +
               std::to_string((value_ / 10) % 10) +
               std::to_string(value_ % 10);
    }
}

// ============================================================================
// media_range Implementation
// ============================================================================

media_range::media_range(std::string type, std::string subtype)
    : type_(std::move(type))
    , subtype_(std::move(subtype))
    , q_(qvalue::max()) {
    type_ = string::to_lower(type_);
    subtype_ = string::to_lower(subtype_);
}

Result<media_range> media_range::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<media_range>(error::code::bad_header_value);
}

std::optional<media_range> media_range::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return std::nullopt;
    }

    // Find type/subtype separator
    std::size_t slash = value.find('/');
    if (slash == std::string_view::npos) {
        return std::nullopt;
    }

    std::string type = string::to_lower(std::string(string::trim(value.substr(0, slash))));

    // Find parameter start
    std::size_t param_start = value.find(';', slash);
    std::string subtype;

    if (param_start == std::string_view::npos) {
        subtype = string::to_lower(std::string(string::trim(value.substr(slash + 1))));
    } else {
        subtype = string::to_lower(std::string(string::trim(value.substr(slash + 1, param_start - slash - 1))));
    }

    if (type.empty() || subtype.empty()) {
        return std::nullopt;
    }

    media_range mr(std::move(type), std::move(subtype));

    // Parse parameters
    while (param_start != std::string_view::npos) {
        ++param_start;
        std::size_t next_param = value.find(';', param_start);

        std::string_view param_str;
        if (next_param == std::string_view::npos) {
            param_str = value.substr(param_start);
        } else {
            param_str = value.substr(param_start, next_param - param_start);
        }

        param_str = string::trim(param_str);
        if (!param_str.empty()) {
            std::size_t eq = param_str.find('=');
            if (eq != std::string_view::npos && eq > 0) {
                std::string param_name = string::to_lower(std::string(string::trim(param_str.substr(0, eq))));
                std::string_view param_value = string::trim(param_str.substr(eq + 1));

                // Remove quotes if present
                std::string value_str;
                if (param_value.size() >= 2 && param_value.front() == '"' && param_value.back() == '"') {
                    value_str = param_value.substr(1, param_value.size() - 2);
                } else {
                    value_str = std::string(param_value);
                }

                if (param_name == "q") {
                    auto q = qvalue::try_parse(value_str);
                    if (!q) {
                        return std::nullopt;
                    }
                    mr.q_ = *q;
                } else {
                    mr.params_.emplace_back(std::move(param_name), std::move(value_str));
                }
            }
        }

        param_start = next_param;
    }

    return mr;
}

std::optional<std::string> media_range::param(std::string_view name) const noexcept {
    std::string lower_name = string::to_lower(std::string(name));
    for (const auto& [key, value] : params_) {
        if (string::iequals(key, lower_name)) {
            return value;
        }
    }
    return std::nullopt;
}

bool media_range::is_wildcard() const noexcept {
    return type_ == "*" && subtype_ == "*";
}

bool media_range::is_type_wildcard() const noexcept {
    return type_ == "*" && subtype_ != "*";
}

bool media_range::is_subtype_wildcard() const noexcept {
    return type_ != "*" && subtype_ == "*";
}

int media_range::specificity() const noexcept {
    // Higher specificity = more specific match
    // */* = 0
    // type/* or */subtype = 1
    // type/subtype = 2
    // type/subtype with params = 3
    if (is_wildcard()) return 0;
    if (is_type_wildcard() || is_subtype_wildcard()) return 1;
    if (!params_.empty()) return 3;
    return 2;
}

bool media_range::matches(std::string_view type, std::string_view subtype) const noexcept {
    if (is_wildcard()) return true;
    if (type_ == "*") {
        return string::iequals(subtype_, subtype);
    }
    if (subtype_ == "*") {
        return string::iequals(type_, type);
    }
    return string::iequals(type_, type) && string::iequals(subtype_, subtype);
}

bool media_range::matches(std::string_view content_type) const noexcept {
    // Extract type/subtype from content type
    std::size_t semicolon = content_type.find(';');
    if (semicolon != std::string_view::npos) {
        content_type = content_type.substr(0, semicolon);
    }
    content_type = string::trim(content_type);

    std::size_t slash = content_type.find('/');
    if (slash == std::string_view::npos) {
        return false;
    }

    auto type = string::trim(content_type.substr(0, slash));
    auto subtype = string::trim(content_type.substr(slash + 1));

    return matches(type, subtype);
}

std::string media_range::to_string() const {
    std::string result = type_ + "/" + subtype_;

    // Add quality if not default
    if (q_.value() != 1000) {
        result += ";q=" + q_.to_string();
    }

    // Add other parameters
    for (const auto& [name, value] : params_) {
        result += ";";
        result += name;
        result += "=\"";
        result += value;
        result += "\"";
    }

    return result;
}

bool media_range::operator==(const media_range& other) const noexcept {
    return string::iequals(type_, other.type_) &&
           string::iequals(subtype_, other.subtype_) &&
           q_ == other.q_;
}

bool media_range::operator<(const media_range& other) const noexcept {
    // Sort by quality first (higher is better)
    if (q_ != other.q_) {
        return q_ > other.q_;
    }
    // Then by specificity (higher is better)
    return specificity() > other.specificity();
}

// ============================================================================
// accept_header Implementation
// ============================================================================

Result<accept_header> accept_header::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<accept_header>(error::code::bad_header_value);
}

accept_header accept_header::parse_throw(std::string_view value) {
    auto result = parse(value);
    if (!result) {
        throw std::runtime_error("Accept header parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<accept_header> accept_header::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return accept_header::any();
    }

    accept_header header;

    // Parse comma-separated media ranges
    std::size_t pos = 0;
    while (pos < value.size()) {
        // Skip whitespace
        while (pos < value.size() && std::isspace(static_cast<unsigned char>(value[pos]))) {
            ++pos;
        }

        if (pos >= value.size()) {
            break;
        }

        // Find the end of this media range
        // Need to handle quoted strings and parameters
        std::size_t start = pos;
        int depth = 0;
        bool in_quotes = false;

        while (pos < value.size()) {
            char c = value[pos];

            if (c == '"' && (pos == start || value[pos - 1] != '\\')) {
                in_quotes = !in_quotes;
            } else if (!in_quotes && c == ',' && depth == 0) {
                break;
            }
            ++pos;
        }

        std::string_view range_str = value.substr(start, pos - start);
        range_str = string::trim(range_str);

        if (!range_str.empty()) {
            auto range = media_range::try_parse(range_str);
            if (!range) {
                return std::nullopt;
            }
            header.ranges_.push_back(std::move(*range));
        }

        // Skip comma
        if (pos < value.size() && value[pos] == ',') {
            ++pos;
        }
    }

    // Sort by quality and specificity
    std::sort(header.ranges_.begin(), header.ranges_.end());

    return header;
}

accept_header accept_header::any() {
    accept_header header;
    media_range mr("*", "*");
    header.ranges_.push_back(std::move(mr));
    return header;
}

std::string accept_header::best_match(const std::vector<std::string>& available) const {
    std::string best;
    qvalue best_q(0);

    for (const auto& avail : available) {
        qvalue q = quality(avail);
        if (q > best_q && q.acceptable()) {
            best_q = q;
            best = avail;
        }
    }

    return best;
}

bool accept_header::accepts(std::string_view content_type) const noexcept {
    return quality(content_type).acceptable();
}

qvalue accept_header::quality(std::string_view content_type) const noexcept {
    qvalue best_q(0);

    for (const auto& range : ranges_) {
        if (range.matches(content_type) && range.q() > best_q) {
            best_q = range.q();
        }
    }

    return best_q;
}

std::string accept_header::to_string() const {
    std::string result;
    for (std::size_t i = 0; i < ranges_.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += ranges_[i].to_string();
    }
    return result;
}

// ============================================================================
// encoding_range Implementation
// ============================================================================

encoding_range::encoding_range(std::string encoding)
    : encoding_(string::to_lower(encoding))
    , q_(qvalue::max()) {
}

Result<encoding_range> encoding_range::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<encoding_range>(error::code::bad_header_value);
}

std::optional<encoding_range> encoding_range::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return std::nullopt;
    }

    // Find parameter start
    std::size_t param_start = value.find(';');
    std::string encoding;

    if (param_start == std::string_view::npos) {
        encoding = string::to_lower(std::string(value));
    } else {
        encoding = string::to_lower(std::string(string::trim(value.substr(0, param_start))));
    }

    if (encoding.empty()) {
        return std::nullopt;
    }

    encoding_range er(std::move(encoding));

    // Parse parameters (only q is relevant)
    while (param_start != std::string_view::npos) {
        ++param_start;
        std::size_t next_param = value.find(';', param_start);

        std::string_view param_str;
        if (next_param == std::string_view::npos) {
            param_str = value.substr(param_start);
        } else {
            param_str = value.substr(param_start, next_param - param_start);
        }

        param_str = string::trim(param_str);
        if (!param_str.empty()) {
            std::size_t eq = param_str.find('=');
            if (eq != std::string_view::npos && eq > 0) {
                std::string param_name = string::to_lower(std::string(string::trim(param_str.substr(0, eq))));
                std::string param_value(string::trim(param_str.substr(eq + 1)));

                if (param_name == "q") {
                    auto q = qvalue::try_parse(param_value);
                    if (!q) {
                        return std::nullopt;
                    }
                    er.q_ = *q;
                }
            }
        }

        param_start = next_param;
    }

    return er;
}

bool encoding_range::is_identity() const noexcept {
    return encoding_ == "identity";
}

bool encoding_range::is_wildcard() const noexcept {
    return encoding_ == "*";
}

std::string encoding_range::to_string() const {
    std::string result = encoding_;
    if (q_.value() != 1000) {
        result += ";q=" + q_.to_string();
    }
    return result;
}

bool encoding_range::operator==(const encoding_range& other) const noexcept {
    return string::iequals(encoding_, other.encoding_) && q_ == other.q_;
}

bool encoding_range::operator<(const encoding_range& other) const noexcept {
    return q_ > other.q_;
}

// ============================================================================
// accept_encoding Implementation
// ============================================================================

accept_encoding::accept_encoding()
    : has_wildcard_(false)
    , wildcard_q_(0) {
    // Default: identity is acceptable
    encodings_.push_back(encoding_range("identity"));
}

Result<accept_encoding> accept_encoding::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<accept_encoding>(error::code::bad_header_value);
}

accept_encoding accept_encoding::parse_throw(std::string_view value) {
    auto result = parse(value);
    if (!result) {
        throw std::runtime_error("Accept-Encoding header parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<accept_encoding> accept_encoding::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return accept_encoding();
    }

    accept_encoding ae;
    ae.encodings_.clear();

    // Parse comma-separated encodings
    std::size_t pos = 0;
    while (pos < value.size()) {
        while (pos < value.size() && std::isspace(static_cast<unsigned char>(value[pos]))) {
            ++pos;
        }

        if (pos >= value.size()) {
            break;
        }

        std::size_t start = pos;
        while (pos < value.size() && value[pos] != ',') {
            ++pos;
        }

        std::string_view enc_str = value.substr(start, pos - start);
        enc_str = string::trim(enc_str);

        if (!enc_str.empty()) {
            auto enc = encoding_range::try_parse(enc_str);
            if (!enc) {
                return std::nullopt;
            }

            if (enc->is_wildcard()) {
                ae.has_wildcard_ = true;
                ae.wildcard_q_ = enc->q();
            } else {
                ae.encodings_.push_back(std::move(*enc));
            }
        }

        if (pos < value.size() && value[pos] == ',') {
            ++pos;
        }
    }

    // Sort by quality
    std::sort(ae.encodings_.begin(), ae.encodings_.end());

    return ae;
}

bool accept_encoding::accepts(std::string_view encoding) const noexcept {
    return quality(encoding).acceptable();
}

qvalue accept_encoding::quality(std::string_view encoding) const noexcept {
    std::string enc_lower = string::to_lower(std::string(encoding));

    for (const auto& e : encodings_) {
        if (string::iequals(e.encoding(), enc_lower)) {
            return e.q();
        }
    }

    // Check wildcard
    if (has_wildcard_) {
        return wildcard_q_;
    }

    // identity is acceptable by default
    if (string::iequals(encoding, "identity")) {
        return qvalue::max();
    }

    return qvalue(0);
}

std::string accept_encoding::best_encoding(const std::vector<std::string>& available) const {
    std::string best;
    qvalue best_q(0);

    for (const auto& avail : available) {
        qvalue q = quality(avail);
        if (q > best_q && q.acceptable()) {
            best_q = q;
            best = avail;
        }
    }

    return best;
}

std::string accept_encoding::to_string() const {
    std::string result;
    for (std::size_t i = 0; i < encodings_.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += encodings_[i].to_string();
    }
    if (has_wildcard_) {
        if (!result.empty()) {
            result += ", ";
        }
        result += "*";
        if (wildcard_q_.value() != 1000) {
            result += ";q=" + wildcard_q_.to_string();
        }
    }
    return result;
}

// ============================================================================
// language_range Implementation
// ============================================================================

language_range::language_range(std::string language)
    : language_(string::to_lower(language))
    , q_(qvalue::max()) {
}

Result<language_range> language_range::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<language_range>(error::code::bad_header_value);
}

std::optional<language_range> language_range::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return std::nullopt;
    }

    // Find parameter start
    std::size_t param_start = value.find(';');
    std::string language;

    if (param_start == std::string_view::npos) {
        language = string::to_lower(std::string(value));
    } else {
        language = string::to_lower(std::string(string::trim(value.substr(0, param_start))));
    }

    if (language.empty()) {
        return std::nullopt;
    }

    language_range lr(std::move(language));

    // Parse parameters
    while (param_start != std::string_view::npos) {
        ++param_start;
        std::size_t next_param = value.find(';', param_start);

        std::string_view param_str;
        if (next_param == std::string_view::npos) {
            param_str = value.substr(param_start);
        } else {
            param_str = value.substr(param_start, next_param - param_start);
        }

        param_str = string::trim(param_str);
        if (!param_str.empty()) {
            std::size_t eq = param_str.find('=');
            if (eq != std::string_view::npos && eq > 0) {
                std::string param_name = string::to_lower(std::string(string::trim(param_str.substr(0, eq))));
                std::string param_value(string::trim(param_str.substr(eq + 1)));

                if (param_name == "q") {
                    auto q = qvalue::try_parse(param_value);
                    if (!q) {
                        return std::nullopt;
                    }
                    lr.q_ = *q;
                }
            }
        }

        param_start = next_param;
    }

    return lr;
}

bool language_range::is_wildcard() const noexcept {
    return language_ == "*";
}

bool language_range::matches(std::string_view language) const noexcept {
    if (is_wildcard()) {
        return true;
    }

    std::string lang_lower = string::to_lower(std::string(language));

    // Exact match
    if (string::iequals(language_, lang_lower)) {
        return true;
    }

    // Prefix match (e.g., "en" matches "en-US")
    if (language_.size() < lang_lower.size() &&
        lang_lower.substr(0, language_.size()) == language_ &&
        lang_lower[language_.size()] == '-') {
        return true;
    }

    return false;
}

int language_range::specificity() const noexcept {
    if (is_wildcard()) return 0;
    // Count the number of subtags (more = more specific)
    int count = 1;
    for (char c : language_) {
        if (c == '-') ++count;
    }
    return count;
}

std::string language_range::to_string() const {
    std::string result = language_;
    if (q_.value() != 1000) {
        result += ";q=" + q_.to_string();
    }
    return result;
}

bool language_range::operator==(const language_range& other) const noexcept {
    return string::iequals(language_, other.language_) && q_ == other.q_;
}

bool language_range::operator<(const language_range& other) const noexcept {
    if (q_ != other.q_) {
        return q_ > other.q_;
    }
    return specificity() > other.specificity();
}

// ============================================================================
// accept_language Implementation
// ============================================================================

Result<accept_language> accept_language::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<accept_language>(error::code::bad_header_value);
}

accept_language accept_language::parse_throw(std::string_view value) {
    auto result = parse(value);
    if (!result) {
        throw std::runtime_error("Accept-Language header parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<accept_language> accept_language::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return accept_language();
    }

    accept_language al;

    // Parse comma-separated languages
    std::size_t pos = 0;
    while (pos < value.size()) {
        while (pos < value.size() && std::isspace(static_cast<unsigned char>(value[pos]))) {
            ++pos;
        }

        if (pos >= value.size()) {
            break;
        }

        std::size_t start = pos;
        while (pos < value.size() && value[pos] != ',') {
            ++pos;
        }

        std::string_view lang_str = value.substr(start, pos - start);
        lang_str = string::trim(lang_str);

        if (!lang_str.empty()) {
            auto lang = language_range::try_parse(lang_str);
            if (!lang) {
                return std::nullopt;
            }
            al.languages_.push_back(std::move(*lang));
        }

        if (pos < value.size() && value[pos] == ',') {
            ++pos;
        }
    }

    // Sort by quality and specificity
    std::sort(al.languages_.begin(), al.languages_.end());

    return al;
}

bool accept_language::accepts(std::string_view language) const noexcept {
    return quality(language).acceptable();
}

qvalue accept_language::quality(std::string_view language) const noexcept {
    qvalue best_q(0);
    int best_specificity = -1;

    for (const auto& lr : languages_) {
        if (lr.matches(language)) {
            // Prefer more specific matches at same quality
            if (lr.q() > best_q || (lr.q() == best_q && lr.specificity() > best_specificity)) {
                best_q = lr.q();
                best_specificity = lr.specificity();
            }
        }
    }

    return best_q;
}

std::string accept_language::best_language(const std::vector<std::string>& available) const {
    std::string best;
    qvalue best_q(0);
    int best_specificity = -1;

    for (const auto& avail : available) {
        qvalue q = quality(avail);
        int spec = 0;

        // Find specificity of match
        for (const auto& lr : languages_) {
            if (lr.matches(avail) && lr.q() == q) {
                spec = std::max(spec, lr.specificity());
            }
        }

        if (q > best_q || (q == best_q && spec > best_specificity)) {
            if (q.acceptable()) {
                best_q = q;
                best_specificity = spec;
                best = avail;
            }
        }
    }

    return best;
}

std::string accept_language::to_string() const {
    std::string result;
    for (std::size_t i = 0; i < languages_.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += languages_[i].to_string();
    }
    return result;
}

// ============================================================================
// charset_range Implementation
// ============================================================================

charset_range::charset_range(std::string charset)
    : charset_(string::to_lower(charset))
    , q_(qvalue::max()) {
}

Result<charset_range> charset_range::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<charset_range>(error::code::bad_header_value);
}

std::optional<charset_range> charset_range::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return std::nullopt;
    }

    // Find parameter start
    std::size_t param_start = value.find(';');
    std::string charset;

    if (param_start == std::string_view::npos) {
        charset = string::to_lower(std::string(value));
    } else {
        charset = string::to_lower(std::string(string::trim(value.substr(0, param_start))));
    }

    if (charset.empty()) {
        return std::nullopt;
    }

    charset_range cr(std::move(charset));

    // Parse parameters
    while (param_start != std::string_view::npos) {
        ++param_start;
        std::size_t next_param = value.find(';', param_start);

        std::string_view param_str;
        if (next_param == std::string_view::npos) {
            param_str = value.substr(param_start);
        } else {
            param_str = value.substr(param_start, next_param - param_start);
        }

        param_str = string::trim(param_str);
        if (!param_str.empty()) {
            std::size_t eq = param_str.find('=');
            if (eq != std::string_view::npos && eq > 0) {
                std::string param_name = string::to_lower(std::string(string::trim(param_str.substr(0, eq))));
                std::string param_value(string::trim(param_str.substr(eq + 1)));

                if (param_name == "q") {
                    auto q = qvalue::try_parse(param_value);
                    if (!q) {
                        return std::nullopt;
                    }
                    cr.q_ = *q;
                }
            }
        }

        param_start = next_param;
    }

    return cr;
}

bool charset_range::is_wildcard() const noexcept {
    return charset_ == "*";
}

std::string charset_range::to_string() const {
    std::string result = charset_;
    if (q_.value() != 1000) {
        result += ";q=" + q_.to_string();
    }
    return result;
}

bool charset_range::operator==(const charset_range& other) const noexcept {
    return string::iequals(charset_, other.charset_) && q_ == other.q_;
}

bool charset_range::operator<(const charset_range& other) const noexcept {
    return q_ > other.q_;
}

// ============================================================================
// accept_charset Implementation
// ============================================================================

accept_charset::accept_charset()
    : has_wildcard_(false)
    , wildcard_q_(0) {
    // Default: UTF-8 is acceptable
    charsets_.push_back(charset_range("utf-8"));
}

Result<accept_charset> accept_charset::parse(std::string_view value) {
    auto result = try_parse(value);
    if (result) {
        return std::move(*result);
    }
    return fail<accept_charset>(error::code::bad_header_value);
}

accept_charset accept_charset::parse_throw(std::string_view value) {
    auto result = parse(value);
    if (!result) {
        throw std::runtime_error("Accept-Charset header parse failed: " + result.error().message());
    }
    return std::move(*result);
}

std::optional<accept_charset> accept_charset::try_parse(std::string_view value) noexcept {
    value = string::trim(value);
    if (value.empty()) {
        return accept_charset();
    }

    accept_charset ac;
    ac.charsets_.clear();

    // Parse comma-separated charsets
    std::size_t pos = 0;
    while (pos < value.size()) {
        while (pos < value.size() && std::isspace(static_cast<unsigned char>(value[pos]))) {
            ++pos;
        }

        if (pos >= value.size()) {
            break;
        }

        std::size_t start = pos;
        while (pos < value.size() && value[pos] != ',') {
            ++pos;
        }

        std::string_view cs_str = value.substr(start, pos - start);
        cs_str = string::trim(cs_str);

        if (!cs_str.empty()) {
            auto cs = charset_range::try_parse(cs_str);
            if (!cs) {
                return std::nullopt;
            }

            if (cs->is_wildcard()) {
                ac.has_wildcard_ = true;
                ac.wildcard_q_ = cs->q();
            } else {
                ac.charsets_.push_back(std::move(*cs));
            }
        }

        if (pos < value.size() && value[pos] == ',') {
            ++pos;
        }
    }

    // Sort by quality
    std::sort(ac.charsets_.begin(), ac.charsets_.end());

    return ac;
}

bool accept_charset::accepts(std::string_view charset) const noexcept {
    return quality(charset).acceptable();
}

qvalue accept_charset::quality(std::string_view charset) const noexcept {
    std::string cs_lower = string::to_lower(std::string(charset));

    for (const auto& c : charsets_) {
        if (string::iequals(c.charset(), cs_lower)) {
            return c.q();
        }
    }

    // Check wildcard
    if (has_wildcard_) {
        return wildcard_q_;
    }

    // UTF-8 is acceptable by default
    if (string::iequals(charset, "utf-8")) {
        return qvalue::max();
    }

    return qvalue(0);
}

std::string accept_charset::best_charset(const std::vector<std::string>& available) const {
    std::string best;
    qvalue best_q(0);

    for (const auto& avail : available) {
        qvalue q = quality(avail);
        if (q > best_q && q.acceptable()) {
            best_q = q;
            best = avail;
        }
    }

    return best;
}

std::string accept_charset::to_string() const {
    std::string result;
    for (std::size_t i = 0; i < charsets_.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += charsets_[i].to_string();
    }
    if (has_wildcard_) {
        if (!result.empty()) {
            result += ", ";
        }
        result += "*";
        if (wildcard_q_.value() != 1000) {
            result += ";q=" + wildcard_q_.to_string();
        }
    }
    return result;
}

// ============================================================================
// Utility Functions
// ============================================================================

std::string negotiate_content_type(
    std::string_view accept_header,
    const std::vector<std::string>& available
) {
    auto accept = accept_header::try_parse(accept_header);
    if (!accept) {
        // Invalid header, return first available
        return available.empty() ? "" : available[0];
    }
    return accept->best_match(available);
}

std::string negotiate_encoding(
    std::string_view accept_encoding_header,
    const std::vector<std::string>& available
) {
    auto ae = accept_encoding::try_parse(accept_encoding_header);
    if (!ae) {
        // Invalid header, return first available
        return available.empty() ? "" : available[0];
    }
    return ae->best_encoding(available);
}

std::string negotiate_language(
    std::string_view accept_language_header,
    const std::vector<std::string>& available
) {
    auto al = accept_language::try_parse(accept_language_header);
    if (!al) {
        // Invalid header, return first available
        return available.empty() ? "" : available[0];
    }
    return al->best_language(available);
}

std::string negotiate_charset(
    std::string_view accept_charset_header,
    const std::vector<std::string>& available
) {
    auto ac = accept_charset::try_parse(accept_charset_header);
    if (!ac) {
        // Invalid header, return first available
        return available.empty() ? "" : available[0];
    }
    return ac->best_charset(available);
}

} // namespace http
} // namespace mini_http
