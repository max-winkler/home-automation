#ifndef LOGGER_H
#define LOGGER_H

#include <array>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>

enum class LogLevel { Error = 1, Warning, Info, Debug };

namespace detail {
struct LogLevelInfo {
  LogLevel Level;
  std::string_view Name;
  std::string_view Prefix;
};

static std::array<LogLevelInfo, 4> LogLevels = {{
    {LogLevel::Error, "error", "ERROR  "},
    {LogLevel::Warning, "warning", "WARNING"},
    {LogLevel::Info, "info", "INFO   "},
    {LogLevel::Debug, "debug", "DEBUG  "},
}};

inline std::optional<LogLevel> parseLogLevel(std::string_view Name) {
  for (const auto &L : detail::LogLevels)
    if (L.Name == Name)
      return L.Level;
  return std::nullopt;
}
} // namespace detail

class Logger {
public:
  static void Log(LogLevel Level, const std::string &Message) {
    Log(Level, Message.c_str());
  }

  static void Log(LogLevel Level, const char *Message);
  
  static void Error(const std::string &Message) {
    Log(LogLevel::Error, Message);
  }
  static void Warning(const std::string &Message) {
    Log(LogLevel::Warning, Message);
  }
  static void Info(const std::string &Message) { Log(LogLevel::Info, Message); }
  static void Debug(const std::string &Message) {
    Log(LogLevel::Debug, Message);
  }

  static void setLogLevel(LogLevel Level) { MaxLogLevel = Level; }
  static void setLogFile(const std::string &FileName) {
    std::ofstream F(FileName);
    if (!F)
      return;

    File = std::move(F);
    Out = &File;
  }

private:
  static inline std::ofstream File;
  static inline std::ostream *Out = &std::cout;
  static inline LogLevel MaxLogLevel = LogLevel::Debug;

  static std::string_view Prefix(LogLevel Level) {
    for (auto Info : detail::LogLevels) {
      if (Info.Level == Level)
        return Info.Prefix;
    }
    return "[?]";
  }
};

#endif
