#include "Configuration.h"
#include "Utils.h"
#include <cassert>
#include <cstddef>
#include <fstream>
#include <string>

namespace {
std::string trimString(const std::string &String) {
  size_t Begin = String.find_first_not_of(" \t");
  size_t End = String.find_last_not_of(" \t");
  return String.substr(Begin, End + 1 - Begin);
}
} // namespace

ConfigurationTable ConfigurationTable::fromFile(const std::string &filename) {
  std::ifstream IS(filename);
  if (!IS) {
    Logger::Log(LogLevel::Error, "Cannot open configuration file " + filename);
    exit(0);
  }

  ConfigurationTable Config;
  ConfigMap::iterator CurrentGroup = Config.Data.end();

  while (!IS.eof()) {
    // Read line from config
    std::string Line;
    std::getline(IS, Line);

    if (Line.empty())
      continue;

    // Trim line
    Line = trimString(Line);

    if (Line.front() == '[' && Line.back() == ']') {
      // New configuration group
      std::string GroupName = Line.substr(1, Line.length() - 2);
      Logger::Log(LogLevel::Debug, "Configuration group " + GroupName);

      CurrentGroup = Config.Data.find(GroupName);

      if (CurrentGroup != Config.Data.end()) {
        // Configuration group already exists
        Logger::Log(
            LogLevel::Warning,
            "The configuration group " + GroupName +
                " appears multiple times in the configuration file. "
                "Entries are merged and duplicate entries overwritten.");
      } else {
        // Create a new configuration group
        auto InsResult = Config.Data.insert({GroupName, {}});
        CurrentGroup = InsResult.first;
      }
    } else if (size_t SeparatorPos = Line.find_first_of(':')) {
      std::string ConfigKey = trimString(Line.substr(0, SeparatorPos));
      std::string ConfigValue = trimString(Line.substr(SeparatorPos + 1));

      if (ConfigKey.empty() || ConfigValue.empty())
        Logger::Log(LogLevel::Warning,
                    "Invalid line in configuration file found. Key is \"" +
                        ConfigKey + "\" and value is \"" + ConfigValue +
                        "\".\n");

      auto [Temp, Inserted] =
          CurrentGroup->second.try_emplace(ConfigKey, ConfigValue);
      if (!Inserted)
        Logger::Log(LogLevel::Warning,
                    "The value for the key \"" + ConfigKey +
                        "\" is set multiple times in the configuration file.");
    }
  }

  // For debugging: Move to a dump() method?
  /*
  for (auto GroupIt : Config.Data) {
    std::cout << "Group " << GroupIt.first << "\n";
    for (auto It : GroupIt.second) {
          std::cout << "  " << It.first << " = " << It.second << "\n";
        }
  }
  */

  return Config;
}

std::optional<ConfigurationTable::ConfigGroupMap>
ConfigurationTable::getConfigurationGroup(std::string const &GroupName) const {
  auto Result = Data.find(GroupName);
  if (Result == Data.end())
    return std::nullopt;
  return Result->second;
}

GeneralConfiguration
GeneralConfiguration::fromTable(const ConfigurationTable &Table) {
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

HttpServerConfiguration
HttpServerConfiguration::fromTable(const ConfigurationTable &Table) {
  HttpServerConfiguration Config;

  auto ConfigMapOpt = Table.getConfigurationGroup("HttpServer");

  // No configuration specified, so use the default values
  if (ConfigMapOpt == std::nullopt)
    return Config;

  const ConfigurationTable::ConfigGroupMap &ConfigMap = *ConfigMapOpt;
  for (const auto &[Key, Value] : ConfigMap) {
    if (Key == "port") {
      if (auto Result = toInt(Value))
        Config.Port = *Result;
      else
        Logger::Log(LogLevel::Warning,
                    "Invalid port \"" + Value +
                        "\" specified in configuration file.");
    }
  }

  return Config;
}
