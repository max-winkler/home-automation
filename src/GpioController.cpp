#include "GpioController.h"

#include <cerrno>
#include <chrono>
#include <gpiod.h>
#include <system_error>

namespace {

void sleepPrecise(unsigned Microseconds) {
  std::chrono::steady_clock Clock;
  std::chrono::time_point StartTime = Clock.now();
  std::chrono::time_point EndTime =
      StartTime + std::chrono::microseconds(Microseconds);
  while (Clock.now() < EndTime) {
  }
  return;
}
} // namespace

struct GpioController::Impl {
  struct gpiod_chip *Chip;
  struct gpiod_line *Line;
  ~Impl() {
    if (Line)
      gpiod_line_release(Line);
    if (Chip)
      gpiod_chip_close(Chip);
  }
};

GpioController::GpioController(const std::string &ChipName, int PinOffset)
    : Internal(std::make_unique<Impl>()) {
  Internal->Chip = gpiod_chip_open_by_name(ChipName.c_str());
  if (!Internal->Chip) {
    throw std::system_error(errno, std::generic_category(),
                            "Unable to open GPIO chip \"" + ChipName + "\".");
  }

  Internal->Line = gpiod_chip_get_line(Internal->Chip, PinOffset);
  if (!Internal->Line) {
    throw std::system_error(errno, std::generic_category(),
                            "Unable to get GPIO line at offset " +
                                std::to_string(PinOffset) + "\".");
  }

  if (gpiod_line_request_output(Internal->Line, "home_automation", 0) < 0) {
    throw std::system_error(errno, std::generic_category(),
                            "Requesting line \"" + std::to_string(PinOffset) +
                                "\" as output failed");
  }
}

GpioController::~GpioController() = default;

void GpioController::transmit(Pulse P) const {
  gpiod_line_set_value(Internal->Line, 1);
  sleepPrecise(P.HighDuration);
  gpiod_line_set_value(Internal->Line, 0);
  sleepPrecise(P.LowDuration);
}

void GpioController::transmit(const std::vector<Pulse> &Pulses) const {
  for (unsigned i = 0; i < 10; ++i) {
    for (const Pulse &P : Pulses)
      transmit(P);
  }
}
