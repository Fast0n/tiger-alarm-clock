#pragma once
#include "Arduino.h"
enum HTTPMethod { HTTP_ANY, HTTP_GET, HTTP_POST }; enum { UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED };
struct HTTPUpload { int status = 0; size_t currentSize = 0; uint8_t buf[1]; };
struct WebServer { typedef std::function<void()> F; struct R { String u; int m; F f; }; std::vector<R> r; F nf; String corpo, token; int met = HTTP_GET; HTTPUpload up;
  WebServer(int) {} void on(const char *u, HTTPMethod m, F f, F = nullptr) { r.push_back({u, m, f}); } void on(const char *u, F f) { r.push_back({u, HTTP_ANY, f}); } void onNotFound(F f) { nf = f; }
  void collectHeaders(const char **, int) {} void begin() {} void handleClient() {} HTTPUpload &upload() { return up; }
  String header(const char *) { return token; } String arg(const char *) { return corpo; } HTTPMethod method() { return (HTTPMethod)met; } void sendHeader(const char *, const char *) {}
  void send(int c, const char *t = "", const String &b = "") { js_risposta(c, t, b.c_str()); } void send_P(int c, const char *t, const char *b) { js_risposta(c, t, b); }
  void richiesta(int m, const char *u, const char *b, const char *t) { met = m; corpo = b; token = t; for (auto &x : r) if (x.u == u && (x.m == HTTP_ANY || x.m == m)) return x.f(); if (nf) nf(); } };
