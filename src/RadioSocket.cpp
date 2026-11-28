#include "RadioSocket.h"

#include "GpioController.h"
#include "Logger.h"

#include <string>

namespace {
std::string encodeGroupCode(const std::string &GroupName) {

  if (GroupName.length() != 5) {
    Logger::Log(LogLevel::Warning,
                "Invalid length for group name. Given is \"" + GroupName +
                    "\". The group name must have length 5.");
    return std::string();
  }

  std::string Result;
  for (unsigned i = 0; i < 5; ++i) {
    const char CurChar = GroupName[i];
    switch (CurChar) {
    case '0':
      Result += 'F';
      break;
    case '1':
      Result += '0';
      break;
    case 'F':
      // Maybe needed some day
    default:
      Logger::Log(LogLevel::Error, "Invalid character \"" +
                                       std::string(1, CurChar) +
                                       "\" found in group code.");

      Result.clear();
      return Result;
      break;
    };
  }
  return Result;
}

std::string encodeChannelCode(unsigned Channel) {
  static const char *ChannelCodes[5] = {"0FFFF", "F0FFF", "FF0FF", "FFF0F",
                                        "FFFF0"};
  if (Channel < 1 || Channel > 5) {
    Logger::Log(LogLevel::Error, "Invalid radio socket channel specified. Only "
                                 "values between 1 and 5 are allowed.");
    return std::string();
  }
  return ChannelCodes[Channel - 1];
}

std::vector<Pulse> createPulseCode(unsigned PulseLength,
                                   const std::string Code) {
  std::vector<Pulse> Pulses;
  Pulses.reserve(2 * Code.length() + 1);

  for (char Letter : Code) {
    switch (Letter) {
    case '0':
      Pulses.emplace_back(Pulse(1 * PulseLength, 3 * PulseLength));
      Pulses.emplace_back(Pulse(1 * PulseLength, 3 * PulseLength));
      break;
    case 'F':
      Pulses.emplace_back(Pulse(1 * PulseLength, 3 * PulseLength));
      Pulses.emplace_back(Pulse(3 * PulseLength, 1 * PulseLength));
      break;
    default:
      Logger::Log(LogLevel::Warning,
                  "Unable to convert code word into pulse sequence.");
      Pulses.clear();
      return Pulses;
    }
  }
  Pulses.emplace_back(Pulse(1 * PulseLength, 31 * PulseLength));

  return Pulses;
}

} // namespace

RadioSocket::RadioSocket(const GpioController &Controller,
                         const std::string &GroupCode, unsigned Channel)
    : Controller(Controller), Channel(Channel) {

  std::string DeviceCode =
      encodeGroupCode(GroupCode) + encodeChannelCode(Channel);
  std::string SwitchOnString = DeviceCode + "0F";
  std::string SwitchOffString = DeviceCode + "F0";

  SwitchOnPulses = createPulseCode(350, SwitchOnString);
  SwitchOffPulses = createPulseCode(350, SwitchOffString);
}

void RadioSocket::switchOn() const { Controller.transmit(SwitchOnPulses); }
void RadioSocket::switchOff() const { Controller.transmit(SwitchOffPulses); }
