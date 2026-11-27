#include "firebase_client.h"

#include <HTTPClient.h>

namespace net {

namespace {
constexpr int HTTP_OK = 200;
constexpr int HTTP_UNAUTHORIZED = 401;
}

FirebaseClient::FirebaseClient(const char* baseUrl, const char* secret, uint16_t timeoutMs, LogQueue& log)
    : baseUrl_(baseUrl), secret_(secret), timeoutMs_(timeoutMs), log_(log) {}

void FirebaseClient::begin() { client_.setInsecure(); }

bool FirebaseClient::configured() const { return baseUrl_ != nullptr && *baseUrl_ != '\0'; }

String FirebaseClient::urlFor(const char* path, const char* query) const {
  String url = String(baseUrl_) + path + ".json";
  const bool hasQuery = query != nullptr && *query != '\0';
  const bool hasSecret = secret_ != nullptr && *secret_ != '\0';
  if (hasQuery || hasSecret) url += "?";
  if (hasQuery) url += query;
  if (hasQuery && hasSecret) url += "&";
  if (hasSecret) url += String("auth=") + secret_;
  return url;
}

bool FirebaseClient::send(const char* method, const char* path, const char* json, String* body, const char* query) {
  HTTPClient http;
  http.setTimeout(timeoutMs_);
  if (!http.begin(client_, urlFor(path, query))) return false;
  http.addHeader("Content-Type", "application/json");
  const int status = http.sendRequest(method, reinterpret_cast<uint8_t*>(const_cast<char*>(json)), strlen(json));
  if (status == HTTP_OK && body != nullptr) *body = http.getString();
  http.end();
  if (status != HTTP_OK) {
    log_.printf("firebase %s %s -> %d%s", method, path, status,
                status == HTTP_UNAUTHORIZED ? " (check FIREBASE_SECRET and database rules)" : "");
  }
  return status == HTTP_OK;
}

bool FirebaseClient::put(const char* path, const char* json) { return send("PUT", path, json, nullptr); }

bool FirebaseClient::post(const char* path, const char* json) { return send("POST", path, json, nullptr); }

bool FirebaseClient::get(const char* path, const char* query, String& body) {
  return send("GET", path, "", &body, query);
}

bool FirebaseClient::remove(const char* path) { return send("DELETE", path, "", nullptr); }

}
