#ifndef _CONFIGURATION_H_
#define _CONFIGURATION_H_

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

#endif
