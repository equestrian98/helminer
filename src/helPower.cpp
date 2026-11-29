#ifdef HELTEC_WIFI_LORA_32_V4
#include "helPower.h"
#include <Wire.h>
#include <Preferences.h>
#include <atomic>
#include <cmath>
namespace {
std::atomic<int> shunt{-1};
bool readReg(uint8_t address,uint16_t &value){
  Wire1.beginTransmission(0x40);Wire1.write(address);
  if(Wire1.endTransmission(false)!=0 || Wire1.requestFrom(uint8_t(0x40),uint8_t(2))!=2)return false;
  int hi=Wire1.read();int lo=Wire1.read();value=(hi<<8)|lo;return true;
}
}
int shuntMilliOhms(){
  int v=shunt.load();if(v>=0)return v;
  Preferences p;v=p.begin("helminer",true)?p.getUChar("shunt",0):0;int empty=-1;shunt.compare_exchange_strong(empty,v);
  return shunt.load();
}
bool configureShunt(int v){
  if(v!=0 && v!=10 && v!=100)return false;
  Preferences p;if(!p.begin("helminer",false)||!p.putUChar("shunt",v))return false;
  shunt.store(v);return true;
}
void sampleShunt(float &watts,float &amps){
  watts=amps=NAN;static bool started=false;const int resistance=shuntMilliOhms();
  if(!resistance){if(started){Wire1.end();started=false;}return;}
  if(!started){started=Wire1.begin(4,5,100000);if(!started)return;Wire1.setTimeOut(15);}
  uint16_t maker,die,config,shuntRaw,bus;
  if(!readReg(0xfe,maker)||maker!=0x5449||!readReg(0xff,die)||(die>>4)!=0x226 ||
     !readReg(0,config)||(config&7)!=7||!readReg(1,shuntRaw)||!readReg(2,bus))return;
  amps=int16_t(shuntRaw)*0.0025f/resistance;
  watts=amps*bus*0.00125f;
}
#endif
