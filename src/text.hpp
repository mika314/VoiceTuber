#pragma once
#include <charconv>
#include <optional>
#include <string_view>
#include <vector>

// What scnlib 1 did here: words, fields and a hex colour from a string_view.  scnlib 1 no longer builds with current
// compilers, and its later versions changed this API.
namespace text
{
  // Takes the next whitespace-separated word off the front of `s`; nullopt when only whitespace is left.
  inline auto nextWord(std::string_view &s) -> std::optional<std::string_view>
  {
    constexpr std::string_view ws = " \t\r\n\v\f";
    const auto begin = s.find_first_not_of(ws);
    if (begin == std::string_view::npos)
    {
      s = {};
      return std::nullopt;
    }
    const auto end = std::min(s.find_first_of(ws, begin), s.size());
    const auto word = s.substr(begin, end - begin);
    s.remove_prefix(end);
    return word;
  }

  inline auto words(std::string_view s) -> std::vector<std::string_view>
  {
    std::vector<std::string_view> out;
    while (auto w = nextWord(s))
      out.push_back(*w);
    return out;
  }

  // Takes the next `sep`-separated field off the front of `s`; nullopt once `s` is used up.
  inline auto nextField(std::string_view &s, char sep) -> std::optional<std::string_view>
  {
    if (s.empty())
      return std::nullopt;
    const auto end = std::min(s.find(sep), s.size());
    const auto field = s.substr(0, end);
    s.remove_prefix(std::min(end + 1, s.size()));
    return field;
  }

  // "#RRGGBB"
  inline auto hexColor(std::string_view s, int &r, int &g, int &b) -> bool
  {
    if (s.size() != 7 || s[0] != '#')
      return false;
    auto byte = [&](size_t at, int &v) {
      return std::from_chars(s.data() + at, s.data() + at + 2, v, 16).ec == std::errc{};
    };
    return byte(1, r) && byte(3, g) && byte(5, b);
  }
} // namespace text
