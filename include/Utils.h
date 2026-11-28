#ifndef _UTILS_H_
#define _UTILS_H_

#include "Configuration.h"
#include <array>
#include <charconv>
#include <ctime>
#include <fstream>
#include <iostream>
#include <optional>
#include <ostream>
#include <string_view>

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

  static void Log(LogLevel Level, const char *Message) {

    if (Level > MaxLogLevel)
      return;

    (*Out) << "[" << Prefix(Level) << "] ";

    // Print current time
    char Buf[9];
    std::time_t T = std::time(nullptr);
    std::strftime(Buf, sizeof Buf, "%H:%M:%S", std::localtime(&T));
    (*Out) << Buf << ": ";

    // Print message
    (*Out) << Message << "\n";
  }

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

class GeneralConfiguration {
public:
  GeneralConfiguration() : Level(LogLevel::Info), LogFile("") {}

  LogLevel getLogLevel() const { return Level; }
  std::string getLogFileName() const { return LogFile; }

  static GeneralConfiguration fromTable(const ConfigurationTable &Table) {
    GeneralConfiguration Config;

    auto ConfigMapOpt = Table.getConfigurationGroup("General");

    // No configuration specified, so use the default values
    if (ConfigMapOpt == std::nullopt)
      return Config;

    const ConfigurationTable::ConfigGroupMap &ConfigMap = *ConfigMapOpt;
    for (const auto &[Key, Value] : ConfigMap) {
      if (Key == "log_level") {
        if (auto Level = detail::parseLogLevel(Value))
          Config.Level = *Level;
        else
          Logger::Log(LogLevel::Warning, "Invalid log level \"" + Value +
                                             "\" in configuration file.");
      } else if (Key == "log_file") {
        Config.LogFile = Value;
      } else {
        Logger::Log(LogLevel::Warning,
                    "Unknown configuration key \"" + Key + "\".");
      }
    }
    return Config;
  }

private:
  LogLevel Level;
  std::string LogFile;
};

inline std::optional<int> toInt(const std::string_view &S, int Base = 10) {
  int Result;
  auto [Ptr, Ec] =
      std::from_chars<int>(S.data(), S.data() + S.size(), Result, Base);
  if (Ec != std::errc() || Ptr != S.data() + S.size())
    return std::nullopt;
  return Result;
}

inline std::string timeToHumanReadable(std::time_t Time) {
  std::tm Tm{};
  gmtime_r(&Time, &Tm);
  char Buf[32];
  std::strftime(Buf, sizeof(Buf), "%Y-%m-%d %H:%M:%S", &Tm);
  return Buf;
}

#endif
