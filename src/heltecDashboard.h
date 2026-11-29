#pragma once
#include <stdint.h>

enum class HeltecLink : uint8_t { Connecting, Authorizing, Authorized, Refused };
void updateHeltecDashboard(bool portalActive);
void recordDashboardRate(uint32_t kiloHashes, uint32_t elapsedMs);
void dashboardLink(HeltecLink state);
void dashboardJob();
void dashboardDifficulty(double assigned);
void dashboardBest(double confirmed);
void dashboardRestoredBest(double stored);
