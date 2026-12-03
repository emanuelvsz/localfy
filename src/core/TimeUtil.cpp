#include "core/TimeUtil.h"

#include <Arduino.h>
#include <Preferences.h>
#include <sys/time.h>

#include "config/Config.h"

namespace {
constexpr const char *NS = "localfy";
constexpr const char *KEY = "clock";

// Fuso fixo de Config.h, no formato POSIX ("<-03>3" para UTC-3).
void applyTimezone() {
  char tz[16];
  int h = (int)(cfg::net::GMT_OFFSET_SEC / 3600);
  snprintf(tz, sizeof(tz), "<%+03d>%d", h, -h);
  setenv("TZ", tz, 1);
  tzset();
}

void setClock(time_t epoch) {
  timeval tv{epoch, 0};
  settimeofday(&tv, nullptr);
  applyTimezone();
}
}  // namespace

void timeutil::set(time_t epoch) {
  setClock(epoch);
  save();
}

void timeutil::restore() {
  applyTimezone();
  if (synced()) return;   // reinicio por software: o relogio continua certo
  Preferences p;
  if (!p.begin(NS, true)) return;
  uint32_t saved = p.getULong(KEY, 0);
  p.end();
  if (saved > 1600000000UL) {
    setClock((time_t)saved);
    Serial.printf("[TIME] relogio restaurado da ultima hora conhecida (%lu)\n",
                  (unsigned long)saved);
  }
}

void timeutil::save() {
  if (!synced()) return;
  Preferences p;
  if (p.begin(NS, false)) {
    p.putULong(KEY, (uint32_t)time(nullptr));
    p.end();
  }
}
