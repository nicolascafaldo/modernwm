#ifndef MWM_NOTIFY_HISTORY_H
#define MWM_NOTIFY_HISTORY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MWM_NOTIFY_HISTORY_CAP 50

typedef struct {
  uint32_t id;
  char app_name[64];
  char summary[128];
  char body[512];
  uint8_t urgency;
  int64_t timestamp_sec;
} MwmNotifyHistoryEntry;

typedef struct {
  MwmNotifyHistoryEntry entries[MWM_NOTIFY_HISTORY_CAP];
  int count;
  bool dnd;
  uint32_t unread_count;
} MwmNotifyHistory;

void mwm_notify_history_init(MwmNotifyHistory *h);

/* Prepend a notification to the ring buffer (newest at index 0).
 * If id already exists, replaces it in-place and moves it to index 0. */
void mwm_notify_history_push(MwmNotifyHistory *h, uint32_t id,
                             const char *app_name, const char *summary,
                             const char *body, uint8_t urgency,
                             int64_t timestamp_sec);

/* Remove entry matching id; returns true if found and removed. */
bool mwm_notify_history_remove_id(MwmNotifyHistory *h, uint32_t id);

/* Remove entry at 0-based index; returns true if valid. */
bool mwm_notify_history_remove_at(MwmNotifyHistory *h, int index);

/* Clear all entries and reset unread_count. */
void mwm_notify_history_clear(MwmNotifyHistory *h);

void mwm_notify_history_set_dnd(MwmNotifyHistory *h, bool enabled);
bool mwm_notify_history_toggle_dnd(MwmNotifyHistory *h);
void mwm_notify_history_mark_read(MwmNotifyHistory *h);

/* Build runtime state file path ($XDG_RUNTIME_DIR/modernwm-notify-state). */
bool mwm_notify_state_file_path(char *out, size_t out_sz);

/* Atomically write "dnd=<0|1> count=<N> unread=<M>\n" for HUD consumption. */
bool mwm_notify_state_write(const MwmNotifyHistory *h, const char *path_override);

/* Read state file into out parameters; returns false if missing/invalid. */
bool mwm_notify_state_read(bool *dnd_out, int *count_out, int *unread_out,
                           const char *path_override);

#endif
