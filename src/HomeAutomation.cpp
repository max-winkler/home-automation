#include <atomic>
#include <chrono>
#include <csignal>
#include <exception>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <sstream>
#include <string>
#include <thread>

#include "Bme280.h"
#include "Configuration.h"
#include "GpioController.h"
#include "HttpServer.h"
#include "RadioSocket.h"
#include "Utils.h"

std::atomic<int> ShutdownRequested(0);
static_assert(std::atomic<int>::is_always_lock_free);
void handleSignal(int i) {
  Logger::Debug("Program received signal " + std::to_string(i));
  ShutdownRequested.store(1);
}

void run() {
  // Read configuration and apply to the server
  ConfigurationTable Table = ConfigurationTable::fromFile("default.conf");

  GeneralConfiguration Config = GeneralConfiguration::fromTable(Table);

  Logger::setLogFile(Config.getLogFileName());
  Logger::setLogLevel(Config.getLogLevel());

  // Initialize power plug
  GpioController Controller("gpiochip0", 17);

  RadioSocket Plug(Controller, "11111", 2);

  // Start Http Server
  HttpServerConfiguration HttpConfig =
      HttpServerConfiguration::fromTable(Table);

  HttpServer Server(HttpConfig.getPort());

  Server.onPost("api/socket/fan", [&](const std::string &Msg) {
    Logger::Debug("Received message via HTTP POST: " + Msg + ".");
    if (Msg == "on")
      Plug.switchOn();
    else if (Msg == "off")
      Plug.switchOff();
    else
      Logger::Debug("Received unknown message on \"" + Msg + "\".");

    return HttpResponse(200, "OK");
  });

  Server.setHTMLRoot("www");
  Server.start();

  // Create BME280 sensor
  const char *DevicePath = "/dev/i2c-1";
  const int Addr = 0x76;
  auto Sensor = Bme280::create(DevicePath, Addr);

  std::thread SensorThread([&]() {
    if (!Sensor)
      return;
    while (!ShutdownRequested.load()) {
      Bme280SensorData SensorData = Sensor->readSensorData();
      std::ostringstream SS;
      SS << SensorData;
      Logger::Info(SS.str());
      std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    Logger::Debug("Shut down sensor thread.");
  });

  Server.onPost("api/sensors/bme280", [&](const std::string &Msg) {
    Logger::Debug("Received message via HTTP POST: " + Msg + ".");
    Bme280SensorData Data = Sensor->getLastMeasurement();
    nlohmann::json Response = {{"time", timeToHumanReadable(Data.TimePoint)},
                               {"temperature", Data.Temperature},
                               {"pressure", Data.Pressure},
                               {"humidity", Data.Humidity}};

    return HttpResponse(200, Response.dump());
  });

  // Terminate the program
  std::signal(SIGINT, handleSignal);
  std::signal(SIGKILL, handleSignal);

  while (!ShutdownRequested.load())
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

  Logger::Log(LogLevel::Info, "Safely shutting down. Bye!");
  SensorThread.join();
  Server.stop();
}

int main() {
  try {
    run();
  } catch (std::exception &E) {
    Logger::Log(LogLevel::Error, E.what());
  }
  return 0;
}
