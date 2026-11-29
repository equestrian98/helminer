#pragma once
#include <ArduinoJson.h>
void swarmRun(bool online, float rate, bool secure);
void swarmStatus(JsonDocument &doc, float localRate);
bool configureSwarm(unsigned role, const char *code);

void refreshSwarm();
