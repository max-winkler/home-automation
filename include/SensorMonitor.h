#ifndef SENSOR_MONITOR_H
#define SENSOR_MONITOR_H

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

#include "Bme280.h"

/// Data structure saving the relevant configuration for the sensor monitor set
/// e.g. in a configuration file in a group [BME280].
class SensorMonitorConfiguration {
public:
  SensorMonitorConfiguration() = default;
  static SensorMonitorConfiguration fromTable(const ConfigurationTable &Table);

  int getScanInterval() const { return ScanInterval; }
  int getHistoryHours() const { return HistoryHours; }
  int getHistorySize() const { return HistoryHours * 3600 / ScanInterval; }

private:
  int ScanInterval = 1;
  int HistoryHours = 24;
};

/// Class used to collect and store data from a sensor and return to some
/// requester.
class SensorMonitor {
public:
  explicit SensorMonitor(Bme280 Sensor,
                         const SensorMonitorConfiguration &Config = {})
      : Sensor(std::move(Sensor)), History(),
        HistorySize(Config.getHistorySize()),
        ScanInterval(Config.getScanInterval()), ShutdownRequested(0),
        PollThread([this]() { pollSensor(); }) {}

  ~SensorMonitor() { stop(); }

  /// Stop the monitor and end the poll thread
  void stop();

  /// Return the last measured sensor value
  std::optional<Bme280SensorData> getLastMeasurement() const;

  /// Return the last N measured sensor values. For N=0 all available
  /// measurements are returned.
  std::vector<Bme280SensorData> getLastMeasurements(size_t N = 0) const;

private:
  void pollSensor();

  /// Sensor instance to read data from
  Bme280 Sensor;

  /// Mutex object for read/write operations on history from different threads
  mutable std::mutex Mutex;

  /// List of read sensor data
  std::deque<Bme280SensorData> History;

  /// Maximum number of entries in the history
  std::size_t HistorySize;

  /// Scan interval in seconds
  int ScanInterval;

  /// State of the sensor monitor. Used to stop the poll thread
  std::atomic<int> ShutdownRequested;

  /// Thread in which the sensor data are read
  std::thread PollThread;
};

#endif
