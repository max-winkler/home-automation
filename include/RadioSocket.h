#ifndef RADIO_SOCKET_H
#define RADIO_SOCKET_H

#include "GpioController.h"

class RadioSocket {
public:
  RadioSocket(const GpioController &Controller, const std::string &GroupCode,
              unsigned Channel);

  void switchOn() const;
  void switchOff() const;

private:
  const GpioController &Controller;

  char GroupCode[6];
  unsigned Channel;
  std::vector<Pulse> SwitchOnPulses;
  std::vector<Pulse> SwitchOffPulses;
};

#endif
