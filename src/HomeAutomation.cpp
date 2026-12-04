#include <atomic>
#include <chrono>
#include <csignal>
#include <exception>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <thread>

#include "Bme280.h"
#include "Configuration.h"
#include "GpioController.h"
#include "HttpServer.h"
#include "RadioSocket.h"
#include "SensorMonitor.h"
#include "Utils.h"

using nlohmann::json;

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

  Server.onPost("api/socket/fan", [&Plug](const HttpRequest &Request) {
    json Body = json::parse(Request.Body, nullptr, false);

    if (Body.is_discarded() || !Body.is_object())
      return HttpResponse{400, "text/plain", "Invalid JSON object."};

    auto It = Body.find("state");
    if (It == Body.end() || !It->is_boolean())
      return HttpResponse{400, "text/plain",
                          "Expected {\"state\": true/false}."};

    if (It->get<bool>())
      Plug.switchOn();
    else
      Plug.switchOff();

    return HttpResponse{200, "text/plain", "OK"};
  });

  Server.setHTMLRoot("www");
  Server.start();

  // Create BME280 sensor
  auto Bme280Config = Bme280Configuration::fromTable(Table);
  auto Sensor = Bme280::create(Bme280Config);

  if (!Sensor) {
    Logger::Error("BME280 sensor could not be initialized. Abort program.");
    return;
  }

  SensorMonitor Monitor(std::move(*Sensor),
                        SensorMonitorConfiguration::fromTable(Table));

  // Endpoint for last measurement
  Server.onGet("api/sensors/bme280", [&Monitor](const HttpRequest &Request) {
    auto Data = Monitor.getLastMeasurement();
    if (!Data) {
      return HttpResponse{
          503, "application/json",
          json{{"message", "No measurements available yet."}}.dump()};
    }

    json Json = {{"time", timeToHumanReadable(Data->TimePoint)},
                 {"temperature", Data->Temperature},
                 {"pressure", Data->Pressure},
                 {"humidity", Data->Humidity}};

    return HttpResponse{200, "application/json", Json.dump()};
  });

  // Endpoint for measurement history
  Server.onGet(
      "api/sensors/bme280/history", [&Monitor](const HttpRequest &Request) {
        size_t N = 0;
        if (auto It = Request.Parameters.find("limit");
            It != Request.Parameters.end()) {
          if (auto Limit = toInt(It->second))
            N = *Limit;
          else {
            Logger::Warning("Invalid value \"" + It->second +
                            "\" for the limit of a sensor monitor");
          }
        }

        std::vector<Bme280SensorData> Data = Monitor.getLastMeasurements(N);
        json Json = json::array();
        for (const auto &Measurement : Data)
          Json.push_back({
              {"time", timeToHumanReadable(Measurement.TimePoint)},
              {"temperature", Measurement.Temperature},
              {"pressure", Measurement.Pressure},
              {"humidity", Measurement.Humidity},
          });
        return HttpResponse{200, "application/json", Json.dump()};
      });

  // Terminate the program
  std::signal(SIGINT, handleSignal);
  std::signal(SIGKILL, handleSignal);

  while (!ShutdownRequested.load())
    std::this_thread::sleep_for(std::chrono::milliseconds(200));

  Logger::Log(LogLevel::Info, "Safely shutting down. Bye!");

  Server.stop();
  Monitor.stop();
}

int main() {
  try {
    run();
  } catch (std::exception &E) {
    Logger::Log(LogLevel::Error, E.what());
  }
  return 0;
}
