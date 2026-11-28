#ifndef _CONFIGURATION_H_
#define _CONFIGURATION_H_

#include "Logger.h"

#include <map>
#include <optional>
#include <string>

/// Table to store the data from configuration file in grouped key-value pairs.
/// Values are still in raw string format and have to be processed further
/// accordingly.
class ConfigurationTable {
public:
  using ConfigGroupMap = std::map<std::string, std::string>;
  using ConfigMap = std::map<std::string, ConfigGroupMap>;

  /// Read configuration file in the syntax
  ///  [General]
  ///  log_level : debug
  ///  log_file  : logfile.log
  ///  [HttpServer]
  ///  port      : 8080
  static ConfigurationTable fromFile(const std::string &);

  std::optional<ConfigGroupMap>
  getConfigurationGroup(std::string const &GroupName) const;

private:
  ConfigurationTable() : Data() {}

  ConfigMap Data;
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

#endif
