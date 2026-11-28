#ifndef GPIO_CONTROLLER_H
#define GPIO_CONTROLLER_H

#include <memory>
#include <string>
#include <vector>

/// Represents a high-low sequence, measured in microseconds.
struct Pulse {
  Pulse(unsigned HighDuration, unsigned LowDuration)
      : HighDuration(HighDuration), LowDuration(LowDuration) {}

  unsigned HighDuration;
  unsigned LowDuration;
};

/// Each instance of this class controls one data PIN of Raspberry Pi's GPIO. It
/// serves as an interface for the communication with modules like
/// senders/receivers and sensors.
class GpioController {
public:
  /// Create a GPIO controller for some PIN at a chip.
  GpioController(const std::string &ChipName, int PinOffset);

  /// Release the PIN requested by the current instance.
  ~GpioController();

  /// Transmit a pulse (high-low pair)
  void transmit(Pulse) const;

  /// Transmit a pulse sequence
  void transmit(const std::vector<Pulse> &) const;

private:
  struct Impl;
  std::unique_ptr<Impl> Internal;
};

#endif
