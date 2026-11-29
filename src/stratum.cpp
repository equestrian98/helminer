#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include "stratum.h"
#include "cJSON.h"
#include <string.h>
#include <stdio.h>
#include "esp_log.h"
#include "lwip/sockets.h"
#include "utils.h"
#include "version.h"



StaticJsonDocument<BUFFER_JSON_DOC> doc;
#ifdef HELTEC_WIFI_LORA_32_V4
#include <atomic>
#include <Preferences.h>
#include "helMinerDevice.h"
static std::atomic<uint32_t> acceptedSubmissions{0}, rejectedSubmissions{0};

static uint64_t bootAccepted=0;
void loadLifetimeShares(){
  Preferences p;
  if(p.begin("helminer",true))bootAccepted=p.getULong64("allshares",0);
}
uint64_t lifetimeShares(){return bootAccepted+acceptedSubmissions.load(std::memory_order_relaxed);}
static std::atomic<uint32_t> foundShares{0};
void recordHeltecShareFound() { foundShares.fetch_add(1, std::memory_order_relaxed); }
uint32_t heltecSharesFound() { return foundShares.load(std::memory_order_relaxed); }

static std::atomic<uint32_t> staleShares{0}, duplicateShares{0}, lowShares{0};
void heltecRejectReasons(uint32_t &stale, uint32_t &duplicate, uint32_t &low) {
  stale = staleShares.load(); duplicate = duplicateShares.load(); low = lowShares.load();
}
void countHeltecShareReply() {
  // Called only for an outstanding mining.submit ID, after parsing its reply.
  if (!doc["error"].isNull() || (doc["result"].is<bool>() && !doc["result"].as<bool>())) {
    const int code = doc["error"][0] | 0;
    if (code == 21) ++staleShares;
    if (code == 22) ++duplicateShares;
    if (code == 23) ++lowShares;
    rejectedSubmissions.fetch_add(1, std::memory_order_relaxed);
  } else if (doc["result"].is<bool>() && doc["result"].as<bool>()) {
    acceptedSubmissions.fetch_add(1, std::memory_order_relaxed);
    Preferences p;
    if(!p.begin("helminer",false) || p.putULong64("allshares",lifetimeShares())!=8)
      auditEvent("Fehler","Share-Gesamtstand konnte nicht gespeichert werden");
  }
}
void heltecShareCounts(uint32_t &accepted, uint32_t &rejected) {
  accepted = acceptedSubmissions.load(std::memory_order_relaxed);
  rejected = rejectedSubmissions.load(std::memory_order_relaxed);
}
#endif
unsigned long id = 1;

//Get next JSON RPC Id
unsigned long getNextId(unsigned long id) {
    if (id == ULONG_MAX) {
      id = 1;
      return id;
    }
    return ++id;
}

//Verify Payload doesn't has zero lenght
bool verifyPayload (String* line){
  if(line->length() == 0) return false;
  line->trim();
  if(line->isEmpty()) return false;
  return true;
  
}

bool checkError(const StaticJsonDocument<BUFFER_JSON_DOC> &doc) {
  
  if (!doc.containsKey("error")) return false;
  
  if (doc["error"].isNull()) return false;

  Serial.printf("ERROR: %d | reason: %s \n", (const int) doc["error"][0], (doc["error"][1] | "Pool refused request"));

  return true;  
}


// STEP 1: Pool server connection (SUBSCRIBE)
    // Docs: 
    // - https://cs.braiins.com/stratum-v1/docs
    // - https://github.com/aeternity/protocol/blob/master/STRATUM.md#mining-subscribe
bool tx_mining_subscribe(WiFiClient& client, mining_subscribe& mSubscribe)
{
    char payload[BUFFER] = {0};
    
    // Subscribe
    id = 1; //Initialize id messages
    #ifndef HAN
    sprintf(payload, "{\"id\": %u, \"method\": \"mining.subscribe\", \"params\": [\"NerdMinerV2/%s\"]}\n", id, CURRENT_VERSION);
    #else
    sprintf(payload, "{\"id\": %u, \"method\": \"mining.subscribe\", \"params\": [\"HAN_SOLOminer/%s\"]}\n", id, CURRENT_VERSION);
    #endif
    
    Serial.printf("[WORKER] ==> Mining subscribe\n");
    Serial.print("  Sending  : "); Serial.println(payload);
    client.print(payload);
    
    vTaskDelay(200 / portTICK_PERIOD_MS); //Small delay
    
    String line = client.readStringUntil('\n');
    if(!parse_mining_subscribe(line, mSubscribe)) return false;

  
    Serial.print("    sub_details: "); Serial.println(mSubscribe.sub_details);
    Serial.print("    extranonce1: "); Serial.println(mSubscribe.extranonce1);
    Serial.print("    extranonce2_size: "); Serial.println(mSubscribe.extranonce2_size);

    if((mSubscribe.extranonce1.length() == 0) ) { 
        Serial.printf("[WORKER] >>>>>>>>> Work aborted\n"); 
        Serial.printf("extranonce1 length: %u \n", mSubscribe.extranonce1.length());
        doc.clear();
        doc.garbageCollect();
        return false; 
    }
    return true;
}

bool parse_mining_subscribe(String line, mining_subscribe& mSubscribe)
{
    if(!verifyPayload(&line)) return false;
    Serial.print("  Receiving: "); Serial.println(line);
   
    DeserializationError error = deserializeJson(doc, line);

    if (error || checkError(doc)) return false;
    if (!doc.containsKey("result")) return false;

    JsonVariant ex1 = doc["result"][1];
    const int ex2 = doc["result"][2] | 0;
    const char *prefix = ex1.as<const char *>();
    if (!prefix || strlen(prefix) > 128 || strlen(prefix)%2 ||
        strspn(prefix, "0123456789abcdefABCDEF") != strlen(prefix) || ex2 < 1 || ex2 > 32) return false;
    mSubscribe.sub_details = String((const char*) doc["result"][0][0][1]);
    mSubscribe.extranonce1 = String((const char*) doc["result"][1]);
    mSubscribe.extranonce2_size = doc["result"][2];

    return true;
}

mining_subscribe init_mining_subscribe(void)
{
    mining_subscribe new_mSub;

    new_mSub.extranonce1 = "";
    new_mSub.extranonce2 = "";
    new_mSub.extranonce2_size = 0;
    new_mSub.sub_details = "";


    return new_mSub;
}

// STEP 2: Pool server auth (authorize)
bool tx_mining_auth(WiFiClient& client, const char * user, const char * pass)
{
    StaticJsonDocument<JSON_OBJECT_SIZE(3)+JSON_ARRAY_SIZE(2)+64> request;
    id = getNextId(id);
    request["id"] = id;
    request["method"] = "mining.authorize";
    JsonArray params = request.createNestedArray("params");
    params.add(user);
    params.add(pass);
    String message;
    serializeJson(request, message);
    message += '\n';
    if (request.overflowed() || client.print(message) != message.length()) return false;

    vTaskDelay(200 / portTICK_PERIOD_MS); //Small delay

    //Don't parse here any answer
    //Miner started to receive mining notifications so better parse all at main thread

    return true;
}


stratum_method parse_mining_method(String line)
{
    if(!verifyPayload(&line)) return STRATUM_PARSE_ERROR;
    Serial.print("  Receiving: "); Serial.println(line);
    
    DeserializationError error = deserializeJson(doc, line);

    if (error || checkError(doc)) return STRATUM_PARSE_ERROR;

    if (!doc.containsKey("method")) {
#ifdef HELTEC_WIFI_LORA_32_V4
      if (!doc["result"].is<bool>()) return STRATUM_UNKNOWN;
      if (!doc["result"].as<bool>()) return STRATUM_PARSE_ERROR;
#endif
      // "error":null means success
      if (doc["error"].isNull())
        return STRATUM_SUCCESS;
      else
        return STRATUM_UNKNOWN;
    }
    stratum_method result = STRATUM_UNKNOWN;

    if (!doc["method"].is<const char *>()) return STRATUM_PARSE_ERROR;
    if (strcmp("mining.notify", (const char*) doc["method"]) == 0) {
        result = MINING_NOTIFY;
    } else if (strcmp("mining.set_difficulty", (const char*) doc["method"]) == 0) {
        result = MINING_SET_DIFFICULTY;
    }

    return result;
}

bool parse_mining_notify(String line, mining_job& mJob)
{
    Serial.println("    Parsing Method [MINING NOTIFY]");
    if(!verifyPayload(&line)) return false;
   
    DeserializationError error = deserializeJson(doc, line);

    if (error) return false;
    if (!doc.containsKey("params")) return false;

    const JsonArray params = doc["params"].as<JsonArray>();
    auto validHex = [](JsonVariant value, size_t exact, size_t limit) {
      const char *v = value.as<const char *>();
      if (!v) return false;
      const size_t n = strlen(v);
      return (!exact || n == exact) && n <= limit && n%2 == 0 && strspn(v,"0123456789abcdefABCDEF") == n;
    };
    if (params.size() < 9 || !params[0].is<const char *>() || strlen(params[0]) > 128 ||
        !validHex(params[1],64,64) || !validHex(params[2],0,12288) || !validHex(params[3],0,12288) ||
        !params[4].is<JsonArray>() || params[4].size() > 32 ||
        !validHex(params[5],8,8) || !validHex(params[6],8,8) || !validHex(params[7],8,8)) return false;
    const unsigned compactExponent = strtoul(params[6].as<const char *>(),nullptr,16) >> 24;
    if (compactExponent < 3 || compactExponent > 32) return false;
    for (JsonVariant branch : params[4].as<JsonArray>()) if (!validHex(branch,64,64)) return false;
    mJob.job_id = String((const char*) doc["params"][0]);
    mJob.prev_block_hash = String((const char*) doc["params"][1]);
    mJob.coinb1 = String((const char*) doc["params"][2]);
    mJob.coinb2 = String((const char*) doc["params"][3]);
    mJob.merkle_branch = doc["params"][4];
    mJob.version = String((const char*) doc["params"][5]);
    mJob.nbits = String((const char*) doc["params"][6]);
    mJob.ntime = String((const char*) doc["params"][7]);
    mJob.clean_jobs = doc["params"][8]; //bool

    #ifdef DEBUG_MINING
    Serial.print("    job_id: "); Serial.println(mJob.job_id);
    Serial.print("    prevhash: "); Serial.println(mJob.prev_block_hash);
    Serial.print("    coinb1: "); Serial.println(mJob.coinb1);
    Serial.print("    coinb2: "); Serial.println(mJob.coinb2);
    Serial.print("    merkle_branch size: "); Serial.println(mJob.merkle_branch.size());
    Serial.print("    version: "); Serial.println(mJob.version);
    Serial.print("    nbits: "); Serial.println(mJob.nbits);
    Serial.print("    ntime: "); Serial.println(mJob.ntime);
    Serial.print("    clean_jobs: "); Serial.println(mJob.clean_jobs);
    #endif
    //Check if parameters where correctly received
    if (checkError(doc)) {
      Serial.printf("[WORKER] >>>>>>>>> Work aborted\n"); 
      return false;
    }
    return true;
}


bool tx_mining_submit(WiFiClient& client, mining_subscribe mWorker, mining_job mJob, unsigned long nonce, unsigned long &submit_id)
{
    char nonceHex[9];
    snprintf(nonceHex, sizeof nonceHex, "%08lx", (unsigned long)nonce);
    id = getNextId(id);
    submit_id = id;
    StaticJsonDocument<JSON_OBJECT_SIZE(3)+JSON_ARRAY_SIZE(5)+64> request;
    request["id"] = id;
    request["method"] = "mining.submit";
    JsonArray params = request.createNestedArray("params");
    params.add(static_cast<const char *>(mWorker.wName));
    params.add(mJob.job_id.c_str());
    params.add(mWorker.extranonce2.c_str());
    params.add(mJob.ntime.c_str());
    params.add(static_cast<const char *>(nonceHex));
    String message;
    serializeJson(request, message);
    message += '\n';
    return !request.overflowed() && client.print(message) == message.length();
}

bool parse_mining_set_difficulty(String line, double& difficulty)
{
    Serial.println("    Parsing Method [SET DIFFICULTY]");
    if(!verifyPayload(&line)) return false;
   
    DeserializationError error = deserializeJson(doc, line);

    if (error) return false;
    if (!doc.containsKey("params")) return false;

    Serial.print("    difficulty: "); Serial.println((double)doc["params"][0],12);
    const double next = doc["params"][0].as<double>();
    if (!isfinite(next) || next <= 0) return false;
    difficulty = next;

    return true;
}

bool tx_suggest_difficulty(WiFiClient& client, double difficulty)
{
    char payload[BUFFER] = {0};

    id = getNextId(id);
    sprintf(payload, "{\"id\":%d,\"method\":\"mining.suggest_difficulty\",\"params\":[%.10g]}\n", id, difficulty);
    
    Serial.print("  Sending  : "); Serial.print(payload);
    return client.print(payload);

}


unsigned long parse_extract_id(const String &line)
{
    DeserializationError error = deserializeJson(doc, line);
    if (error)
        return 0;
    
    if (!doc.containsKey("id"))
        return 0;

    unsigned long id = doc["id"];

    return id;
}