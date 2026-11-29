#pragma once
#include <stdint.h>
int shuntMilliOhms();
bool configureShunt(int value);
void sampleShunt(float &watts,float &amps);
