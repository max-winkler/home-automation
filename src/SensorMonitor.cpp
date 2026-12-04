#include "SensorMonitor.h"
#include "Bme280.h"
#include "Utils.h"
#include <cstddef>
#include <mutex>
#include <optional>

SensorMonitorConfiguration
SensorMonitorConfiguration::fromTable(const ConfigurationTable &Table) {
  SensorMonitorConfiguration Config;
  auto Group = Table.getConfigurationGroup("Bme280");
  if (!Group)
    return Config;

  for (const auto &[Key, Value] : (*Group)) {
    if (Key == "scan_interval") {
      auto Interval = toInt(Value);
      if (!Interval || Interval < 1)
        Logger::Error("Invalid scan interval for BME280 device specified. "
                      "Using default value instead.");
      else
        Config.ScanInterval = *Interval;
    } else if (Key == "history_hours") {
      auto Hours = toInt(Value);
      if (!Hours || Hours < 1)
        Logger::Error("Invalid history size for BME280 device specified. Using "
                      "default value instead");
      else
        Config.HistoryHours = *Hours;
    } else {
      Logger::Warning("Found invalid configuration key for BME280 device: " +
                      Key);
    }
  }
  return Config;
}

void SensorMonitor::stop() {
  ShutdownRequested.store(1);
  if (PollThread.joinable())
    PollThread.join();
}

std::optional<Bme280SensorData> SensorMonitor::getLastMeasurement() const {
  std::lock_guard<std::mutex> Lock(Mutex);
  if (History.empty())
    return std::nullopt;
  return History.back();
}

std::vector<Bme280SensorData>
SensorMonitor::getLastMeasurements(size_t N) const {
  std::lock_guard<std::mutex> lock(Mutex);
  if (N == 0 || N > History.size())
    N = History.size();

  auto First = History.end() - static_cast<std::ptrdiff_t>(N);
  return std::vector<Bme280SensorData>(First, History.end());
}

void SensorMonitor::pollSensor() {
  std::condition_variable Condition;

  while (!ShutdownRequested.load()) {
    auto SensorData = Sensor.readSensorData();
    std::ostringstream SS;
    SS << SensorData;
    Logger::Info(SS.str());
    {
      // Update history
      std::lock_guard<std::mutex> Lock(Mutex);
      if (History.size() >= HistorySize)
        History.pop_front();
      History.push_back(SensorData);
    }
    // TODO: This loop takes in total a little bit more a than ScanInterval
    // seconds. Compute waiting time in dependence on the last timepoint
    // scanned.
    std::this_thread::sleep_for(std::chrono::seconds(ScanInterval));
  }
  Logger::Debug("Shut down sensor thread.");
}
