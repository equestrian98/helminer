#pragma once
#include <stdint.h>
#include <cmath>

// Consecutive ten-second buckets. A long scheduling pause is weighted by elapsed time.
struct HeltecOperatingPoint {
  uint32_t accepted = 0, rejected = 0, jobs = 0;
  uint16_t batteryMv = 0, heapKiB = 0;
  int8_t rssi = 0;
  bool valid = false;
  float watts=NAN, amps=NAN;
};
struct HeltecSample { float rate, temp; HeltecOperatingPoint operating; };
class HeltecHistory {
public:
  static constexpr unsigned capacity = 360;
  HeltecSample samples[capacity]{};
  unsigned count = 0, head = 0;
  uint64_t lastEnd = 0;
  double current = 0;
  float temperature = NAN;
  bool ready = false;

  bool completesBucket(uint32_t elapsed) const { return elapsed >= 10000u - used; }

  void add(uint64_t now, uint32_t elapsed, uint32_t kiloHashes, float temp, HeltecOperatingPoint point = {}) {
    if (!elapsed) return;
    current = 1000.0 * kiloHashes / elapsed;
    temperature = temp;
    ready = true;
    // A pause larger than the whole history replaces it in bounded time.
    if (elapsed > capacity * 10000u) {
      count = head = used = 0;
      work = heat = 0; heatMs = 0;
      elapsed = capacity * 10000u;
    }
    while (elapsed) {
      const uint32_t take = elapsed < 10000u - used ? elapsed : 10000u - used;
      work += current * take;
      if (std::isfinite(temp)) { heat += temp * take; heatMs += take; }
      used += take;
      elapsed -= take;
      if (used == 10000) {
        samples[head] = {(float)(work / used), heatMs ? (float)(heat / heatMs) : NAN,
                         elapsed < 10000 ? point : HeltecOperatingPoint{}};
        head = (head + 1) % capacity;
        if (count < capacity) ++count;
        lastEnd = now - elapsed;
        used = heatMs = 0;
        work = heat = 0;
      }
    }
  }
  const HeltecSample &fromOldest(unsigned i) const { return samples[(head + capacity - count + i) % capacity]; }
  double mean(unsigned buckets) const {
    if (count < buckets) return NAN;
    double sum = 0;
    for (unsigned i = count - buckets; i < count; ++i) sum += fromOldest(i).rate;
    return sum / buckets;
  }
private:
  uint32_t used = 0, heatMs = 0;
  double work = 0, heat = 0;
};
