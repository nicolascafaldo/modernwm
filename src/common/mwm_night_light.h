#ifndef MWM_NIGHT_LIGHT_H
#define MWM_NIGHT_LIGHT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MWM_NIGHT_LIGHT_MIN_K 1500
#define MWM_NIGHT_LIGHT_MAX_K 6500
#define MWM_NIGHT_LIGHT_DEFAULT_K 4000

typedef enum {
  MWM_NIGHT_LIGHT_MODE_SCHEDULE = 0,
  MWM_NIGHT_LIGHT_MODE_MANUAL = 1,
} MwmNightLightMode;

/* Clamp a color temperature in Kelvin to [MWM_NIGHT_LIGHT_MIN_K, MWM_NIGHT_LIGHT_MAX_K]. */
int mwm_night_light_clamp_kelvin(int kelvin);

/* Convert color temperature in Kelvin (1500..6500) to normalized linear RGB multipliers
 * in [0.0, 1.0]. At 6500K (or above), returns (1.0, 1.0, 1.0). */
void mwm_night_light_kelvin_to_rgb(int kelvin, double *r_out, double *g_out, double *b_out);

/* Fill 16-bit DRM gamma LUT channels (r, g, b each of length ramp_size) for the given
 * color temperature in Kelvin. Returns true on success, false on invalid arguments. */
bool mwm_night_light_fill_gamma_lut(int kelvin, size_t ramp_size,
                                    uint16_t *r, uint16_t *g, uint16_t *b);

/* Parse an "HH:MM" 24-hour clock string into minutes since midnight [0, 1439].
 * Returns true on valid input, false otherwise. */
bool mwm_night_light_parse_hhmm(const char *str, int *minutes_out);

/* Format minutes since midnight [0, 1439] as "HH:MM". */
void mwm_night_light_format_hhmm(int minutes, char *out, size_t out_sz);

/* Evaluate whether now_minutes [0..1439] falls inside the schedule window [start, end).
 * Handles overnight wrap-around windows such as 21:00 -> 07:00.
 * If start == end, returns false. */
bool mwm_night_light_is_scheduled_active(int now_minutes, int start_minutes, int end_minutes);

/* Parse mode string ("schedule" / "manual"). Defaults to MWM_NIGHT_LIGHT_MODE_SCHEDULE. */
MwmNightLightMode mwm_night_light_parse_mode(const char *raw);
const char *mwm_night_light_mode_str(MwmNightLightMode mode);

#endif
