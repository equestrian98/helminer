#pragma once
#include "helMinerDevice.h"
#include <Arduino.h>
#include <esp_http_server.h>
#include <esp_https_server.h>

String localMinerName();
bool localTlsEnabled();
bool localPasswordEnabled();
bool prepareLocalCert(const HelMinerSettings &settings);
bool useLocalTls(bool enabled);
String localRootCert();
String localFingerprint();
bool startLocalTls(httpd_handle_t *handle, const httpd_config_t &cfg);
bool setLocalPassword(const char *value);
bool authorizeLocal(httpd_req_t *r);

void readTrustId(char out[17]);
