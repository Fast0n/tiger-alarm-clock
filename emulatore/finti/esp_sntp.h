#pragma once
#include "WiFi.h"
enum { SNTP_SYNC_STATUS_RESET, SNTP_SYNC_STATUS_COMPLETED };
extern bool emu_ntp, emu_fatto;
inline void configTzTime(const char *tz, const char *, const char *) { setenv("TZ", tz, 1); emu_ntp = true; }
inline void sntp_set_sync_status(int) { emu_fatto = false; }
inline int sntp_get_sync_status() { if (!emu_ntp || emu_fatto || WiFi.status() != WL_CONNECTED) return SNTP_SYNC_STATUS_RESET; js_regola(js_mondo()); emu_fatto = true; return SNTP_SYNC_STATUS_COMPLETED; }
