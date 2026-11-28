#include "Logger.h"

#include <ctime>

void Logger::Log(LogLevel Level, const char *Message) {

  if (Level > MaxLogLevel)
    return;

  (*Out) << "[" << Prefix(Level) << "] ";

  // Print current time
  char Buf[9];
  std::time_t T = std::time(nullptr);
  std::strftime(Buf, sizeof Buf, "%H:%M:%S", std::localtime(&T));
  (*Out) << Buf << ": ";

  // Print message
  (*Out) << Message << "\n";
}
