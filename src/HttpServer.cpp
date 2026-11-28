#include "HttpServer.h"

#include <httplib.h>
#include <string>
#include <thread>

#include "Utils.h"

HttpServerConfiguration
HttpServerConfiguration::fromTable(const ConfigurationTable &Table) {
  HttpServerConfiguration Config;

  auto ConfigMapOpt = Table.getConfigurationGroup("HttpServer");

  // No configuration specified, so use the default values
  if (ConfigMapOpt == std::nullopt)
    return Config;

  const ConfigurationTable::ConfigGroupMap &ConfigMap = *ConfigMapOpt;
  for (const auto &[Key, Value] : ConfigMap) {
    if (Key == "port") {
      if (auto Result = toInt(Value))
        Config.Port = *Result;
      else
        Logger::Log(LogLevel::Warning,
                    "Invalid port \"" + Value +
                        "\" specified in configuration file.");
    }
  }

  return Config;
}

struct HttpServer::Impl {
  httplib::Server ServerInstance;
  std::thread Worker;
};

HttpServer::HttpServer(int Port)
    : Port(Port), Running(false), Internal(std::make_unique<Impl>()) {}

HttpServer::~HttpServer() = default;

void HttpServer::start() {

  if (!Internal->ServerInstance.bind_to_port("0.0.0.0", Port)) {
    Logger::Log(LogLevel::Error, "Unable to bind HTTP server to port \"" +
                                     std::to_string(Port) +
                                     "\". Port probably in use already.");
    exit(-1);
  }

  Running = true;
  Internal->Worker = std::thread([this]() {
    Internal->ServerInstance.listen_after_bind();
    Running = false;
  });

  Logger::Log(LogLevel::Info,
              "Http server listening on port " + std::to_string(Port) + ".");
}

void HttpServer::stop() {
  Internal->ServerInstance.stop();
  if (Internal->Worker.joinable())
    Internal->Worker.join();
  Logger::Debug("Shut down HTTP server.");
}

void HttpServer::onPost(
    const std::string &entry,
    std::function<HttpResponse(const std::string &body)> Callback) {

  httplib::Server &Server = Internal->ServerInstance;

  std::string api_entry = entry;
  if (api_entry.front() != '/')
    api_entry = "/" + api_entry;

  Server.Post(api_entry,
              [Callback](const httplib::Request &Req, httplib::Response &Res) {
                HttpResponse Response = Callback(Req.body);
                Res.set_content(Response.Body, "text/plain");
              });
}

void HttpServer::setHTMLRoot(const std::string &folder_) {
  httplib::Server &Server = Internal->ServerInstance;

  std::string folder = folder_;

  if (folder.substr(0, 2) != "./")
    folder = "./" + folder;

  Server.set_mount_point("/", folder);
}
