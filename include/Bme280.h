#ifndef BME280_H
#define BME280_H

#include <ctime>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <string>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cstdint>
#include <iomanip>
#include <optional>

#include "Configuration.h"
#include "I2cDevice.h"

/// Structure storing the configuration of a BME280 device. Can be initialized
/// from a map obtained from a parsed configuration group
class Bme280Configuration {
public:
  Bme280Configuration() = default;
  Bme280Configuration(std::string Name, std::string Path, int Address)
      : Name(std::move(Name)), DevicePath(std::move(Path)), Address(Address) {}

  static Bme280Configuration fromTable(const ConfigurationTable &Table);

  const std::string &getName() const { return Name; }
  const std::string &getDevicePath() const { return DevicePath; }
  int getAddress() const { return Address; }

private:
  std::string Name = "BME280";
  std::string DevicePath = "/dev/i2c-1";
  int Address = 0x76;
};

/// Structure that stores temperature, pressure and humidity measured by a
/// BME280 sensor
struct Bme280SensorData {
  double Temperature, Pressure, Humidity;
  std::time_t TimePoint;

  friend std::ostream &operator<<(std::ostream &os,
                                  const Bme280SensorData &Data) {
    const auto Flags = os.flags();
    const auto Precision = os.precision();

    os << std::fixed << std::setprecision(2) << "T: " << std::setw(6)
       << Data.Temperature << " °C" << "    "
       << "P: " << std::setw(8) << Data.Pressure << " hPa" << "    "
       << "H: " << std::setw(6) << Data.Humidity << " %";

    os.flags(Flags);
    os.precision(Precision);
    return os;
  }
};

/// Class implements the protocol for BME280 sensors. Communication is done via
/// I2C.
class Bme280 {
public:
  /// Connext to a BME280 sensor at a bus (/dev/i2c-1) and address (0x76)
  static std::optional<Bme280> create(const std::string &Bus, int Address);
  static std::optional<Bme280> create(const Bme280Configuration &);

  /// Read the current sensor values and return them in a structure
  Bme280SensorData readSensorData();
  Bme280SensorData getLastMeasurement() const { return LastMeasurement; }

  void info() const;

private:
  explicit Bme280(I2cDevice &&D) : Device(std::move(D)) {}

  /// Read the calibration data of the device. These information are needed in
  /// the compensation formula to compute the correct physical values of the
  /// measured values.
  bool readCalibrationData();

  /// Compensate temperature data according to the BME280 data sheet. To get
  /// temperature in degrees Celsius divide the result by 100.
  std::int32_t compensateTemperature(std::int32_t TUncomp);

  /// Compensate pressure data according to the BME280 data sheet. To get the
  /// pressure in Pa divide the result by 256.
  std::uint32_t compensatePressure(std::int32_t Puncomp);

  /// Compensate humidity data according to the BME280 data sheet. To get the
  /// humidity in precent divide the result by 1024.
  std::uint32_t compensateHumidity(std::int32_t Huncomp);

  /// Structure for storing the calibration data of the BME280 device. These
  /// data are needet in the compensation formulas to get physical values for
  /// temperature, pressure and humidity.
  struct CalibrationData {
    std::uint16_t T1;
    std::int16_t T2, T3;

    std::uint16_t P1;
    std::int16_t P2, P3, P4, P5, P6, P7, P8, P9;

    std::uint8_t H1;
    std::int16_t H2;
    std::uint8_t H3;
    std::int16_t H4, H5;
    std::int8_t H6;
    std::int32_t Tfine{};
  } CalibData;

  Bme280SensorData LastMeasurement;
  I2cDevice Device;
  std::string Name;
};

#endif
