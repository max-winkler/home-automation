#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "Configuration.h"
#include <functional>
#include <memory>
#include <string>

class HttpServerConfiguration {
public:
  HttpServerConfiguration() : Port(8080) {}
  int getPort() const { return Port; }

  static HttpServerConfiguration fromTable(const ConfigurationTable &Table);

private:
  int Port;
};

struct HttpResponse {
  HttpResponse(int Status, const std::string &Body)
      : Status(Status), Body(Body) {}
  int Status = 200;
  std::string Body;
};

/// Interface to the HTTP server from cpp-httplib. Allows to register API
/// entries and handler for GET and POST requests.
class HttpServer {
  using PostHandler = std::function<HttpResponse(const std::string &)>;

public:
  HttpServer(int Port);
  ~HttpServer();

  /// Determine if the HTTP server is running
  inline bool isRunning() { return Running; }

  /// HTTP server starts listening for incoming requests
  void start();

  /// Shut down HTTP server
  void stop();

  /// Register an API entry and tell the server which callback to invoke
  void onPost(const std::string &entry, PostHandler callback);

  /// Set folder where the website is stored
  void setHTMLRoot(const std::string &folder);

private:
  /// Port to listen for HTTP requests
  int Port;

  /// Current state of the HTTP server
  bool Running;

  struct Impl;
  /// Data structure containing the actual server object from cpp-httplib
  std::unique_ptr<Impl> Internal;
};

#endif
