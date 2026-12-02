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

namespace {
HttpRequest toRequest(const httplib::Request &Req) {
  std::map<std::string, std::string> Headers, Parameters;

  for (const auto &[Key, Value] : Req.headers)
    Headers.try_emplace(toLower(Key), Value);

  for (const auto &[Key, Value] : Req.params) {
    auto It = Parameters.find(Key);
    if (It == Parameters.end())
      Parameters.emplace(Key, Value);
    else
      It->second += ", " + Value;
  }
  return {Req.method, Req.path, Headers, Parameters, Req.body};
}

std::string formatApiEndpoint(const std::string &Entry) {
  std::string ApiEntry = Entry;
  if (ApiEntry.front() != '/')
    ApiEntry = "/" + ApiEntry;
  return ApiEntry;
}

bool hasJsonContentTypeHeader(const HttpRequest &Request) {
  auto It = Request.Headers.find("content-type");
  return It != Request.Headers.end() &&
         It->second.substr(0, 16) == "application/json";
}
} // namespace

struct HttpServer::Impl {
  httplib::Server ServerInstance;
  std::thread Worker;
};

HttpServer::HttpServer(int Port)
    : Port(Port), Running(false), Internal(std::make_unique<Impl>()) {}

HttpServer::~HttpServer() = default;

void HttpServer::start() {

  if (!Internal->ServerInstance.bind_to_port("0.0.0.0", Port)) {
    Logger::Error("Unable to bind HTTP server to port \"" +
                  std::to_string(Port) + "\". Port probably in use already.");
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

void HttpServer::onGet(const std::string &Entry, RequestHandler Callback) {

  httplib::Server &Server = Internal->ServerInstance;
  std::string ApiEntry = formatApiEndpoint(Entry);

  // Register listener for GET requests
  Server.Get(ApiEntry, [Callback](const httplib::Request &Req,
                                  httplib::Response &Res) {
    Logger::Debug("Received HTTP GET request from " + Req.remote_addr);

    HttpResponse Response = Callback(toRequest(Req));
    Res.status = Response.Status;
    Res.set_content(Response.Body, Response.ContentType);
  });
}

void HttpServer::onPost(const std::string &Entry, RequestHandler Callback) {

  httplib::Server &Server = Internal->ServerInstance;
  std::string ApiEntry = formatApiEndpoint(Entry);

  // Register listener for POST requests
  Server.Post(ApiEntry, [Callback](const httplib::Request &Req,
                                   httplib::Response &Res) {
    Logger::Debug("Received HTTP POST request from " + Req.remote_addr);
    HttpRequest Request = toRequest(Req);

    // Check if requested content type is JSON
    if (!hasJsonContentTypeHeader(Request)) {
      Logger::Debug("Received wrong content type for HTTP POST request");
      Res.status = 415;
      Res.set_content("Invalid content type. Only application/json is allowed.",
                      "text/plain");
      return;
    }

    HttpResponse Response = Callback(Request);
    Res.status = Response.Status;
    Res.set_content(Response.Body, Response.ContentType);
  });
}

void HttpServer::setHTMLRoot(const std::string &folder_) {
  httplib::Server &Server = Internal->ServerInstance;

  std::string folder = folder_;

  if (folder.substr(0, 2) != "./")
    folder = "./" + folder;

  Server.set_mount_point("/", folder);
}
