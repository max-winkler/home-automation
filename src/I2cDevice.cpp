#include "I2cDevice.h"

#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <string>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <unistd.h>

#include "Logger.h"

std::optional<I2cDevice> I2cDevice::open(const std::string &Bus, int Address) {
  I2cDevice Device;
  Device.FD = ::open(Bus.c_str(), O_RDWR);

  if (Device.FD < 0) {
    Logger::Error("Error: Unable to open file " + Bus + ".");
    return std::nullopt;
  }

  if (::ioctl(Device.FD, I2C_SLAVE, Address) < 0) {
    Logger::Error("Invalid address \"" + std::to_string(Address) +
                  "\" for I2C device.");
    close(Device.FD);
    return std::nullopt;
  }

  return Device;
}

I2cDevice::~I2cDevice() { ::close(FD); }

I2cDevice &I2cDevice::operator=(I2cDevice &&Other) noexcept {
  if (this != &Other) {
    if (FD >= 0)
      ::close(FD);
    FD = std::exchange(Other.FD, -1);
  }
  return *this;
}

bool I2cDevice::read(std::uint8_t Reg, uint8_t *Data, std::size_t N) const {
  if (::write(FD, &Reg, 1) != 1) {
    Logger::Error("Unable to write register address into file.");
    return false;
  }

  if (::read(FD, Data, N) != static_cast<ssize_t>(N)) {
    Logger::Error("Unable to read register from file.");
    return false;
  }

  return true;
}

bool I2cDevice::write(const uint8_t *Data, std::size_t N) const {
  if (::write(FD, Data, N) != static_cast<ssize_t>(N)) {
    Logger::Error("Unable to write data to to device.");
    return false;
  }
  return true;
}
