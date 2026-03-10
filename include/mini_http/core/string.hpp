/**
 * @file string.hpp
 * @brief String utility functions for mini_http
 *
 * This file provides string manipulation utilities used throughout
 * the library, including case-insensitive comparison, trimming,
 * and splitting functions.
 */

#ifndef MINI_HTTP_CORE_STRING_HPP
#define MINI_HTTP_CORE_STRING_HPP

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>
#include <vector>

namespace mini_http {
namespace string {

/**
 * @brief Case-insensitive character comparison
 *
 * @param a First character
 * @param b Second character
 * @return true if characters are equal (case-insensitive)
 */
[[nodiscard]] inline bool iequal_char(char a, char b) noexcept {
    return std::tolower(static_cast<unsigned char>(a)) ==
           std::tolower(static_cast<unsigned char>(b));
}

/**
 * @brief Case-insensitive string comparison
 *
 * @param lhs First string
 * @param rhs Second string
 * @return true if strings are equal (case-insensitive)
 */
[[nodiscard]] inline bool iequals(std::string_view lhs, std::string_view rhs) noexcept {
    if (lhs.size() != rhs.size()) {
        return false;
    }
    return std::equal(lhs.begin(), lhs.end(), rhs.begin(), iequal_char);
}

/**
 * @brief Case-insensitive less-than comparison
 *
 * @param lhs First string
 * @param rhs Second string
 * @return true if lhs < rhs (case-insensitive)
 */
[[nodiscard]] inline bool iless(std::string_view lhs, std::string_view rhs) noexcept {
    return std::lexicographical_compare(
        lhs.begin(), lhs.end(),
        rhs.begin(), rhs.end(),
        [](char a, char b) {
            return std::tolower(static_cast<unsigned char>(a)) <
                   std::tolower(static_cast<unsigned char>(b));
        }
    );
}

/**
 * @brief Case-insensitive string hash functor
 *
 * For use in unordered containers with case-insensitive keys.
 */
struct ihash {
    [[nodiscard]] std::size_t operator()(std::string_view sv) const noexcept {
        std::size_t h = 0;
        for (char c : sv) {
            h ^= (std::tolower(static_cast<unsigned char>(c)) + 0x9e3779b9 + (h << 6) + (h >> 2));
        }
        return h;
    }
};

/**
 * @brief Case-insensitive string equality functor
 *
 * For use in unordered containers with case-insensitive keys.
 */
struct iequal {
    [[nodiscard]] bool operator()(std::string_view lhs, std::string_view rhs) const noexcept {
        return iequals(lhs, rhs);
    }
};

/**
 * @brief Trim leading whitespace
 *
 * @param sv String view to trim
 * @return String view with leading whitespace removed
 */
[[nodiscard]] inline std::string_view ltrim(std::string_view sv) noexcept {
    const auto it = std::find_if_not(sv.begin(), sv.end(), [](unsigned char c) {
        return std::isspace(c);
    });
    return sv.substr(static_cast<std::size_t>(it - sv.begin()));
}

/**
 * @brief Trim trailing whitespace
 *
 * @param sv String view to trim
 * @return String view with trailing whitespace removed
 */
[[nodiscard]] inline std::string_view rtrim(std::string_view sv) noexcept {
    const auto it = std::find_if_not(sv.rbegin(), sv.rend(), [](unsigned char c) {
        return std::isspace(c);
    });
    return sv.substr(0, static_cast<std::size_t>(sv.rend() - it));
}

/**
 * @brief Trim both leading and trailing whitespace
 *
 * @param sv String view to trim
 * @return String view with leading and trailing whitespace removed
 */
[[nodiscard]] inline std::string_view trim(std::string_view sv) noexcept {
    return rtrim(ltrim(sv));
}

/**
 * @brief Trim in-place leading whitespace from a string
 *
 * @param s String to trim (modified in place)
 */
inline void ltrim_inplace(std::string& s) {
    s.erase(s.begin(), std::find_if_not(s.begin(), s.end(), [](unsigned char c) {
        return std::isspace(c);
    }));
}

/**
 * @brief Trim in-place trailing whitespace from a string
 *
 * @param s String to trim (modified in place)
 */
inline void rtrim_inplace(std::string& s) {
    s.erase(std::find_if_not(s.rbegin(), s.rend(), [](unsigned char c) {
        return std::isspace(c);
    }).base(), s.end());
}

/**
 * @brief Trim in-place both leading and trailing whitespace
 *
 * @param s String to trim (modified in place)
 */
inline void trim_inplace(std::string& s) {
    ltrim_inplace(s);
    rtrim_inplace(s);
}

/**
 * @brief Split a string by a single character delimiter
 *
 * @param sv String view to split
 * @param delimiter Character to split on
 * @return Vector of string views
 */
[[nodiscard]] inline std::vector<std::string_view> split(
    std::string_view sv,
    char delimiter
) {
    std::vector<std::string_view> result;

    // Handle empty input
    if (sv.empty()) {
        return result;
    }

    std::size_t start = 0;
    std::size_t pos = sv.find(delimiter);

    while (pos != std::string_view::npos) {
        result.push_back(sv.substr(start, pos - start));
        start = pos + 1;
        pos = sv.find(delimiter, start);
    }

    // Add the last part (which may be empty if trailing delimiter)
    result.push_back(sv.substr(start));

    return result;
}

/**
 * @brief Split a string by a string delimiter
 *
 * @param sv String view to split
 * @param delimiter String to split on
 * @return Vector of string views
 */
[[nodiscard]] std::vector<std::string_view> split(
    std::string_view sv,
    std::string_view delimiter
);

/**
 * @brief Split a string and trim each part
 *
 * @param sv String view to split
 * @param delimiter Character to split on
 * @return Vector of trimmed string views
 */
[[nodiscard]] inline std::vector<std::string_view> split_and_trim(
    std::string_view sv,
    char delimiter
) {
    auto result = split(sv, delimiter);
    for (auto& part : result) {
        part = trim(part);
    }
    return result;
}

/**
 * @brief Check if a string starts with a prefix
 *
 * @param sv String view to check
 * @param prefix Prefix to look for
 * @return true if sv starts with prefix
 */
[[nodiscard]] inline bool starts_with(
    std::string_view sv,
    std::string_view prefix
) noexcept {
    return sv.size() >= prefix.size() &&
           sv.substr(0, prefix.size()) == prefix;
}

/**
 * @brief Check if a string ends with a suffix
 *
 * @param sv String view to check
 * @param suffix Suffix to look for
 * @return true if sv ends with suffix
 */
[[nodiscard]] inline bool ends_with(
    std::string_view sv,
    std::string_view suffix
) noexcept {
    return sv.size() >= suffix.size() &&
           sv.substr(sv.size() - suffix.size()) == suffix;
}

/**
 * @brief Check if a string starts with a prefix (case-insensitive)
 *
 * @param sv String view to check
 * @param prefix Prefix to look for
 * @return true if sv starts with prefix (case-insensitive)
 */
[[nodiscard]] inline bool istarts_with(
    std::string_view sv,
    std::string_view prefix
) noexcept {
    return sv.size() >= prefix.size() &&
           iequals(sv.substr(0, prefix.size()), prefix);
}

/**
 * @brief Check if a string ends with a suffix (case-insensitive)
 *
 * @param sv String view to check
 * @param suffix Suffix to look for
 * @return true if sv ends with suffix (case-insensitive)
 */
[[nodiscard]] inline bool iends_with(
    std::string_view sv,
    std::string_view suffix
) noexcept {
    return sv.size() >= suffix.size() &&
           iequals(sv.substr(sv.size() - suffix.size()), suffix);
}

/**
 * @brief Convert string to lowercase (ASCII only)
 *
 * @param s String to convert (modified in place)
 */
inline void to_lower_inplace(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
}

/**
 * @brief Convert string to uppercase (ASCII only)
 *
 * @param s String to convert (modified in place)
 */
inline void to_upper_inplace(std::string& s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
}

/**
 * @brief Create a lowercase copy of a string (ASCII only)
 *
 * @param sv String view to convert
 * @return Lowercase string
 */
[[nodiscard]] inline std::string to_lower(std::string_view sv) {
    std::string result(sv);
    to_lower_inplace(result);
    return result;
}

/**
 * @brief Create an uppercase copy of a string (ASCII only)
 *
 * @param sv String view to convert
 * @return Uppercase string
 */
[[nodiscard]] inline std::string to_upper(std::string_view sv) {
    std::string result(sv);
    to_upper_inplace(result);
    return result;
}

/**
 * @brief Check if a character is a valid HTTP token character
 *
 * Token characters are defined in RFC 7230 Section 3.2.6
 *
 * @param c Character to check
 * @return true if c is a token character
 */
[[nodiscard]] inline bool is_token_char(char c) noexcept {
    // token = 1*tchar
    // tchar = "!" / "#" / "$" / "%" / "&" / "'" / "*" / "+" / "-" / "." /
    //         "^" / "_" / "`" / "|" / "~" / DIGIT / ALPHA
    // ASCII: !33 #35 $36 %37 &38 '39 *42 +43 -45 .46
    //        ^94 _95 `96 |124 ~126 0-9(48-57) A-Z(65-90) a-z(97-122)
    static constexpr bool token_chars[] = {
        // 0-15
        false, false, false, false, false, false, false, false,
        false, false, false, false, false, false, false, false,
        // 16-31
        false, false, false, false, false, false, false, false,
        false, false, false, false, false, false, false, false,
        // 32-47: space ! " # $ % & ' ( ) * + , - . /
        false, true,  false, true,  true,  true,  true,  true,
        false, false, true,  true,  false, true,  true,  false,
        // 48-63: 0 1 2 3 4 5 6 7 8 9 : ; < = > ?
        true,  true,  true,  true,  true,  true,  true,  true,
        true,  true,  false, false, false, false, false, false,
        // 64-79: @ A B C D E F G H I J K L M N O
        false, true,  true,  true,  true,  true,  true,  true,
        true,  true,  true,  true,  true,  true,  true,  true,
        // 80-95: P Q R S T U V W X Y Z [ \ ] ^ _
        true,  true,  true,  true,  true,  true,  true,  true,
        true,  true,  true,  false, false, false, true,  true,
        // 96-111: ` a b c d e f g h i j k l m n o
        true,  true,  true,  true,  true,  true,  true,  true,
        true,  true,  true,  true,  true,  true,  true,  true,
        // 112-127: p q r s t u v w x y z { | } ~ DEL
        true,  true,  true,  true,  true,  true,  true,  true,
        true,  true,  true,  false, true,  false, true,  false
    };

    const auto uc = static_cast<unsigned char>(c);
    return uc < 128 && token_chars[uc];
}

/**
 * @brief Check if a string is a valid HTTP token
 *
 * @param sv String view to check
 * @return true if sv is a valid token
 */
[[nodiscard]] inline bool is_token(std::string_view sv) noexcept {
    if (sv.empty()) {
        return false;
    }
    for (char c : sv) {
        if (!is_token_char(c)) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Check if a character is valid in HTTP header field content
 *
 * Field content is either:
 * - A token, or
 * - A quoted string, or
 * - A combination of text, RWS, and delimiters
 *
 * @param c Character to check
 * @return true if c is valid in field content
 */
[[nodiscard]] inline bool is_field_content_char(char c) noexcept {
    // Allow visible ASCII chars, space, and tab
    const auto uc = static_cast<unsigned char>(c);
    return (uc >= 0x20 && uc <= 0x7E) || uc == 0x09;
}

/**
 * @brief Check if a character is a hexadecimal digit
 *
 * @param c Character to check
 * @return true if c is a hex digit (0-9, a-f, A-F)
 */
[[nodiscard]] inline bool is_hex_digit(char c) noexcept {
    const auto uc = static_cast<unsigned char>(c);
    return (uc >= '0' && uc <= '9') ||
           (uc >= 'a' && uc <= 'f') ||
           (uc >= 'A' && uc <= 'F');
}

/**
 * @brief Convert a hex digit to its numeric value
 *
 * @param c Hex digit character
 * @return Numeric value (0-15), or -1 if not a hex digit
 */
[[nodiscard]] inline int hex_digit_value(char c) noexcept {
    const auto uc = static_cast<unsigned char>(c);
    if (uc >= '0' && uc <= '9') {
        return uc - '0';
    }
    if (uc >= 'a' && uc <= 'f') {
        return uc - 'a' + 10;
    }
    if (uc >= 'A' && uc <= 'F') {
        return uc - 'A' + 10;
    }
    return -1;
}

} // namespace string
} // namespace mini_http

#endif // MINI_HTTP_CORE_STRING_HPP
