#include "mwm_night_light.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

int mwm_night_light_clamp_kelvin(int kelvin) {
  if (kelvin < MWM_NIGHT_LIGHT_MIN_K) return MWM_NIGHT_LIGHT_MIN_K;
  if (kelvin > MWM_NIGHT_LIGHT_MAX_K) return MWM_NIGHT_LIGHT_MAX_K;
  return kelvin;
}

static double clamp01(double v) {
  if (v < 0.0) return 0.0;
  if (v > 1.0) return 1.0;
  return v;
}

void mwm_night_light_kelvin_to_rgb(int kelvin, double *r_out, double *g_out, double *b_out) {
  int k = mwm_night_light_clamp_kelvin(kelvin);
  double r = 1.0;
  double g = 1.0;
  double b = 1.0;

  if (k < MWM_NIGHT_LIGHT_MAX_K) {
    /* Tanner Helland blackbody approximation in [1500K, 6500K], normalized to 6500K white. */
    double t = (double)k / 100.0;
    r = 1.0;

    double g_raw = 99.4708025861 * log(t) - 161.1195681661;
    g = clamp01(g_raw / 255.0);

    if (t <= 19.0) {
      b = 0.0;
    } else {
      double b_raw = 138.5177312231 * log(t - 10.0) - 305.0447927307;
      b = clamp01(b_raw / 255.0);
    }

    /* Normalize against 6500K reference so transitioning to 6500K is exact identity (1,1,1). */
    const double ref_g = clamp01((99.4708025861 * log(65.0) - 161.1195681661) / 255.0);
    const double ref_b = clamp01((138.5177312231 * log(55.0) - 305.0447927307) / 255.0);
    if (ref_g > 0.0) g = clamp01(g / ref_g);
    if (ref_b > 0.0) b = clamp01(b / ref_b);
  }

  if (r_out) *r_out = r;
  if (g_out) *g_out = g;
  if (b_out) *b_out = b;
}

bool mwm_night_light_fill_gamma_lut(int kelvin, size_t ramp_size,
                                    uint16_t *r, uint16_t *g, uint16_t *b) {
  if (ramp_size == 0 || !r || !g || !b) return false;

  double mr = 1.0, mg = 1.0, mb = 1.0;
  mwm_night_light_kelvin_to_rgb(kelvin, &mr, &mg, &mb);

  if (ramp_size == 1) {
    r[0] = (uint16_t)llround(clamp01(mr) * 65535.0);
    g[0] = (uint16_t)llround(clamp01(mg) * 65535.0);
    b[0] = (uint16_t)llround(clamp01(mb) * 65535.0);
    return true;
  }

  double denom = (double)(ramp_size - 1);
  for (size_t i = 0; i < ramp_size; i++) {
    double base = (double)i / denom;
    r[i] = (uint16_t)llround(clamp01(base * mr) * 65535.0);
    g[i] = (uint16_t)llround(clamp01(base * mg) * 65535.0);
    b[i] = (uint16_t)llround(clamp01(base * mb) * 65535.0);
  }
  return true;
}

bool mwm_night_light_parse_hhmm(const char *str, int *minutes_out) {
  if (!str || !minutes_out) return false;
  while (*str && isspace((unsigned char)*str)) str++;

  int hh = 0;
  int mm = 0;
  int h_digits = 0;
  while (*str && isdigit((unsigned char)*str) && h_digits < 2) {
    hh = hh * 10 + (*str - '0');
    str++;
    h_digits++;
  }
  if (h_digits == 0 || *str != ':') return false;
  str++;

  int m_digits = 0;
  while (*str && isdigit((unsigned char)*str) && m_digits < 2) {
    mm = mm * 10 + (*str - '0');
    str++;
    m_digits++;
  }
  if (m_digits != 2) return false;

  while (*str && isspace((unsigned char)*str)) str++;
  if (*str != '\0') return false;
  if (hh < 0 || hh > 23 || mm < 0 || mm > 59) return false;

  *minutes_out = hh * 60 + mm;
  return true;
}

void mwm_night_light_format_hhmm(int minutes, char *out, size_t out_sz) {
  if (!out || out_sz == 0) return;
  if (minutes < 0) minutes = 0;
  minutes %= (24 * 60);
  snprintf(out, out_sz, "%02d:%02d", minutes / 60, minutes % 60);
}

bool mwm_night_light_is_scheduled_active(int now_minutes, int start_minutes, int end_minutes) {
  if (now_minutes < 0 || now_minutes >= 24 * 60) return false;
  if (start_minutes < 0 || start_minutes >= 24 * 60) return false;
  if (end_minutes < 0 || end_minutes >= 24 * 60) return false;
  if (start_minutes == end_minutes) return false;

  if (start_minutes < end_minutes) {
    return now_minutes >= start_minutes && now_minutes < end_minutes;
  }
  /* Overnight schedule, e.g. 21:00 -> 07:00 */
  return now_minutes >= start_minutes || now_minutes < end_minutes;
}

MwmNightLightMode mwm_night_light_parse_mode(const char *raw) {
  if (raw && strcasecmp(raw, "manual") == 0) {
    return MWM_NIGHT_LIGHT_MODE_MANUAL;
  }
  return MWM_NIGHT_LIGHT_MODE_SCHEDULE;
}

const char *mwm_night_light_mode_str(MwmNightLightMode mode) {
  return (mode == MWM_NIGHT_LIGHT_MODE_MANUAL) ? "manual" : "schedule";
}
