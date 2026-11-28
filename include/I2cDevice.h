#ifndef I2C_DEVICE_H
#define I2C_DEVICE_H

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

/// Class for a generic device that allows communication via I2C.
class I2cDevice {
 public:
  /// Open an I2c compatible device
  static std::optional<I2cDevice> open(const std::string &Bus, int Address);

  ~I2cDevice();

  I2cDevice(const I2cDevice&) = delete;
  I2cDevice& operator=(const I2cDevice&) = delete;
  I2cDevice(I2cDevice&& Other) noexcept : FD(std::exchange(Other.FD, -1)) {}
  I2cDevice &operator=(I2cDevice &&Other) noexcept;

  /// Read N bytes from a register in the device
  bool read(std::uint8_t Reg, uint8_t *Data, std::size_t N) const;

  template <std::size_t N>
  bool read(std::uint8_t Reg, std::array<std::uint8_t, N>& Data) const {
    return read(Reg, Data.data(), N);
  }

  /// Write N bytes of data into the device
  bool write(const uint8_t *Data, std::size_t N) const;

  template <std::size_t N>
  bool write(const std::array<std::uint8_t, N>& Data) const {
    return write(Data.data(), N);
  }

 private:
  I2cDevice() = default;
  int FD = -1;
};

#endif
