#include "Bme280.h"

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <string>
#include <sys/ioctl.h>
#include <unistd.h>

#include <array>
#include <chrono>
#include <cstdint>
#include <optional>
#include <thread>
#include <utility>

#include "I2cDevice.h"
#include "Utils.h"

namespace {
inline std::optional<int> parseAddress(std::string_view S) {
  int Base = 10;
  if (S.substr(0, 2) == "0x" || S.substr(0, 2) == "0X") {
    S.remove_prefix(2);
    Base = 16;
  }

  return ::toInt(S, Base);
}
} // anonymous namespace

Bme280Configuration
Bme280Configuration::fromTable(const ConfigurationTable &Table) {
  Bme280Configuration Config;
  auto Group = Table.getConfigurationGroup("Bme280");
  if (!Group)
    return Config;

  for (const auto &[Key, Value] : (*Group)) {
    if (Key == "name") {
      Config.DevicePath = Value;
    } else if (Key == "path") {
      Config.DevicePath = Value;
    } else if (Key == "address") {
      auto Parsed = parseAddress(Value);
      if (Parsed)
        Config.Address = *Parsed;
      else
        Logger::Error("Unable to parse BME280 device address \"" + Value +
                      "\"");
    } else {
      Logger::Warning("Found invalid configuration key for BME280 device: " +
                      Key);
    }
  }

  return Config;
}

std::optional<Bme280> Bme280::create(const std::string &Bus, int Address) {
  return Bme280::create(Bme280Configuration("unknown", Bus, Address));
}

std::optional<Bme280> Bme280::create(const Bme280Configuration &Config) {
  if (auto I2c = I2cDevice::open(Config.getDevicePath(), Config.getAddress())) {
    Bme280 Sensor(std::move(*I2c));
    Sensor.Name = Config.getName();
    if (!Sensor.readCalibrationData())
      return std::nullopt;
    return Sensor;
  }

  return std::nullopt;
}

Bme280SensorData Bme280::readSensorData() {
  // Set forced mode
  // FORCED_MODE_VAL = 1 (bit 0-1, complete config without oversampling :
  // 0x25) REGISTER = 0xF4
  std::array<uint8_t, 2> ForcedModeData = {0xF4, 0x25};
  if (!Device.write(ForcedModeData)) {
    Logger::Error(" Unable to activate forced mode of BME280 sensor.");
    return {};
  }

  // Wait for sensor to complete measurement
  std::this_thread::sleep_for(std::chrono::milliseconds(10));

  // Read sensor data
  std::array<std::uint8_t, 8> RawData;
  if (!Device.read(0xF7, RawData))
    Logger::Error("Unabe to read raw sensor data.");

  /* Variables to store the sensor data */
  uint32_t DataXlsb;
  uint32_t DataLsb;
  uint32_t DataMsb;

  /* Store the parsed register values for pressure data */
  DataMsb = (uint32_t)RawData[0] << 12;
  DataLsb = (uint32_t)RawData[1] << 4;
  DataXlsb = (uint32_t)RawData[2] >> 4;
  uint32_t Pressure = DataMsb | DataLsb | DataXlsb;

  /* Store the parsed register values for temperature data */
  DataMsb = (uint32_t)RawData[3] << 12;
  DataLsb = (uint32_t)RawData[4] << 4;
  DataXlsb = (uint32_t)RawData[5] >> 4;
  uint32_t Temperature = DataMsb | DataLsb | DataXlsb;

  /* Store the parsed register values for humidity data */
  DataMsb = (uint32_t)RawData[6] << 8;
  DataLsb = (uint32_t)RawData[7];
  uint32_t Humidity = DataMsb | DataLsb;

  Bme280SensorData Measurement = {
      compensateTemperature(Temperature) / 100.,
      compensatePressure(Pressure) / 256. / 100.,
      compensateHumidity(Humidity) / 1024.,
      std::chrono::system_clock::to_time_t(std::chrono::system_clock::now())};

  return Measurement;
}

void Bme280::info() const {
  uint8_t Data;
  Device.read(0xD0, &Data, 1);
  Logger::Info("Chip: " + std::to_string(static_cast<int>(Data)));
};

bool Bme280::readCalibrationData() {
  // Get Temperature and Pressure calibration data
  // Register: 0x88
  // Length: 26
  std::array<std::uint8_t, 26> CalibPT;
  if (!Device.read(0x88, CalibPT)) {
    Logger::Error("Unable to read calibration data for pressure and "
                  "temperature of BME280 device \"" +
                  Name + "\"");

    return false;
  }

  // Get Humidity calibration data
  std::array<std::uint8_t, 7> CalibH;
  if (!Device.read(0xE1, CalibH)) {
    Logger::Error(
        "Unable to read calibration data for humidity of BME280 device \"" +
        Name + "\"");
    return false;
  }

  // Set calibration data
  auto ConcatBytes = [&](const auto &msb, const auto &lsb) {
    return ((uint16_t)msb << 8) | (uint16_t)lsb;
  };

  CalibData.T1 = ConcatBytes(CalibPT[1], CalibPT[0]);
  CalibData.T2 = (int16_t)ConcatBytes(CalibPT[3], CalibPT[2]);
  CalibData.T3 = (int16_t)ConcatBytes(CalibPT[5], CalibPT[4]);
  CalibData.P1 = ConcatBytes(CalibPT[7], CalibPT[6]);
  CalibData.P2 = (int16_t)ConcatBytes(CalibPT[9], CalibPT[8]);
  CalibData.P3 = (int16_t)ConcatBytes(CalibPT[11], CalibPT[10]);
  CalibData.P4 = (int16_t)ConcatBytes(CalibPT[13], CalibPT[12]);
  CalibData.P5 = (int16_t)ConcatBytes(CalibPT[15], CalibPT[14]);
  CalibData.P6 = (int16_t)ConcatBytes(CalibPT[17], CalibPT[16]);
  CalibData.P7 = (int16_t)ConcatBytes(CalibPT[19], CalibPT[18]);
  CalibData.P8 = (int16_t)ConcatBytes(CalibPT[21], CalibPT[20]);
  CalibData.P9 = (int16_t)ConcatBytes(CalibPT[23], CalibPT[22]);
  CalibData.H1 = CalibPT[25];
  CalibData.H2 = (int16_t)ConcatBytes(CalibH[1], CalibH[0]);
  CalibData.H3 = CalibH[2];
  CalibData.H4 =
      ((int16_t)(int8_t)CalibH[3] * 16) | (int16_t)(CalibH[4] & 0x0F);
  CalibData.H5 = ((int16_t)(int8_t)CalibH[5] * 16) | (int16_t)(CalibH[4] >> 4);
  CalibData.H6 = (int8_t)CalibH[6];

  return true;
}

std::int32_t Bme280::compensateTemperature(std::int32_t TUncomp) {
  std::int32_t Temp1, Temp2, T;
  Temp1 = ((((TUncomp >> 3) - ((std::int32_t)CalibData.T1 << 1))) *
           ((std::int32_t)CalibData.T2)) >>
          11;
  Temp2 = (((((TUncomp >> 4) - ((std::int32_t)CalibData.T1)) *
             ((TUncomp >> 4) - ((std::int32_t)CalibData.T1))) >>
            12) *
           ((std::int32_t)CalibData.T3)) >>
          14;
  CalibData.Tfine = Temp1 + Temp2;
  T = (CalibData.Tfine * 5 + 128) >> 8;
  return T;
}
std::uint32_t Bme280::compensatePressure(std::int32_t Puncomp) {
  std::int64_t Temp1, Temp2, P;
  Temp1 = ((std::int64_t)CalibData.Tfine) - 128000;
  Temp2 = Temp1 * Temp1 * (std::int64_t)CalibData.P6;
  Temp2 = Temp2 + ((Temp1 * (std::int64_t)CalibData.P5) << 17);
  Temp2 = Temp2 + (((std::int64_t)CalibData.P4) << 35);
  Temp1 = ((Temp1 * Temp1 * (std::int64_t)CalibData.P3) >> 8) +
          ((Temp1 * (std::int64_t)CalibData.P2) << 12);
  Temp1 =
      (((((std::int64_t)1) << 47) + Temp1)) * ((std::int64_t)CalibData.P1) >>
      33;
  if (Temp1 == 0) {
    return 0;
  }
  P = 1048576 - Puncomp;
  P = (((P << 31) - Temp2) * 3125) / Temp1;
  Temp1 = (((std::int64_t)CalibData.P9) * (P >> 13) * (P >> 13)) >> 25;
  Temp2 = (((std::int64_t)CalibData.P8) * P) >> 19;
  P = ((P + Temp1 + Temp2) >> 8) + (((std::int64_t)CalibData.P7) << 4);
  return (std::uint32_t)P;
}

std::uint32_t Bme280::compensateHumidity(std::int32_t Huncomp) {
  std::int32_t Temp;
  Temp = (CalibData.Tfine - ((std::int32_t)76800));
  Temp = (((((Huncomp << 14) - (((std::int32_t)CalibData.H4) << 20) -
             (((std::int32_t)CalibData.H5) * Temp)) +
            ((std::int32_t)16384)) >>
           15) *
          (((((((Temp * ((std::int32_t)CalibData.H6)) >> 10) *
               (((Temp * ((std::int32_t)CalibData.H3)) >> 11) +
                ((std::int32_t)32768))) >>
              10) +
             ((std::int32_t)2097152)) *
                ((std::int32_t)CalibData.H2) +
            8192) >>
           14));
  Temp =
      (Temp -
       (((((Temp >> 15) * (Temp >> 15)) >> 7) * ((std::int32_t)CalibData.H1)) >>
        4));
  Temp = (Temp < 0 ? 0 : Temp);
  Temp = (Temp > 419430400 ? 419430400 : Temp);
  return (std::uint32_t)(Temp >> 12);
}
