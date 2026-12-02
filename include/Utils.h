#ifndef _UTILS_H_
#define _UTILS_H_

#include <algorithm>
#include <charconv>
#include <ctime>
#include <optional>
#include <string>
#include <string_view>

inline std::optional<int> toInt(const std::string_view &S, int Base = 10) {
  int Result;
  auto [Ptr, Ec] =
      std::from_chars<int>(S.data(), S.data() + S.size(), Result, Base);
  if (Ec != std::errc() || Ptr != S.data() + S.size())
    return std::nullopt;
  return Result;
}

inline std::string toLower(const std::string &Str) {
  std::string LowerStr = Str;
  std::transform(LowerStr.begin(), LowerStr.end(), LowerStr.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return LowerStr;
}

inline std::string timeToHumanReadable(std::time_t Time) {
  std::tm Tm{};
  gmtime_r(&Time, &Tm);
  char Buf[32];
  std::strftime(Buf, sizeof(Buf), "%Y-%m-%d %H:%M:%S", &Tm);
  return Buf;
}

#endif
