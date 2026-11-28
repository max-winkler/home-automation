#ifndef _CONFIGURATION_H_
#define _CONFIGURATION_H_

#include "Utils.h"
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

  static GeneralConfiguration fromTable(const ConfigurationTable &Table);

private:
  LogLevel Level;
  std::string LogFile;
};

class HttpServerConfiguration {
public:
  HttpServerConfiguration() : Port(8080) {}
  int getPort() const { return Port; }

  static HttpServerConfiguration fromTable(const ConfigurationTable &Table);

private:
  int Port;
};

class Configuration {
private:
  GeneralConfiguration General;
};

#endif
