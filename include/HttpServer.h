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

struct HttpRequest {
  std::string Method;
  std::string Path;
  std::map<std::string, std::string> Headers;
  std::map<std::string, std::string> Parameters;
  std::string Body;
};

struct HttpResponse {
  int Status = 200;
  std::string ContentType;
  std::string Body;
};

/// Interface to the HTTP server from cpp-httplib. Allows to register API
/// entries and handler for GET and POST requests.
class HttpServer {
  using RequestHandler = std::function<HttpResponse(const HttpRequest &)>;

public:
  HttpServer(int Port);
  ~HttpServer();

  /// Determine if the HTTP server is running
  inline bool isRunning() { return Running; }

  /// HTTP server starts listening for incoming requests
  void start();

  /// Shut down HTTP server
  void stop();

  /// Register API entry for GET requests and associate to a callback
  void onGet(const std::string &Entry, RequestHandler Callback);

  /// Register API entry for POST requests and associate to a callback
  void onPost(const std::string &Entry, RequestHandler Callback);

  /// Set folder where the website is stored
  void setHTMLRoot(const std::string &Folder);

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
