#include "mwm_notify_history.h"
#include "modernwm-common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void mwm_notify_history_init(MwmNotifyHistory *h) {
  if (!h) return;
  memset(h, 0, sizeof(*h));
}

void mwm_notify_history_push(MwmNotifyHistory *h, uint32_t id,
                             const char *app_name, const char *summary,
                             const char *body, uint8_t urgency,
                             int64_t timestamp_sec) {
  if (!h) return;

  /* If an entry with the same non-zero id already exists, remove it first so
   * the updated version moves to the front without duplicating. */
  bool replaced = false;
  if (id != 0) {
    for (int i = 0; i < h->count; i++) {
      if (h->entries[i].id == id) {
        if (i + 1 < h->count) {
          memmove(&h->entries[i], &h->entries[i + 1],
                  (size_t)(h->count - i - 1) * sizeof(h->entries[0]));
        }
        h->count--;
        replaced = true;
        break;
      }
    }
  }

  int shift_count = (h->count < MWM_NOTIFY_HISTORY_CAP)
                        ? h->count
                        : (MWM_NOTIFY_HISTORY_CAP - 1);
  if (shift_count > 0) {
    memmove(&h->entries[1], &h->entries[0],
            (size_t)shift_count * sizeof(h->entries[0]));
  }

  MwmNotifyHistoryEntry *e = &h->entries[0];
  memset(e, 0, sizeof(*e));
  e->id = id;
  snprintf(e->app_name, sizeof(e->app_name), "%.63s",
           (app_name && app_name[0]) ? app_name : "Notification");
  snprintf(e->summary, sizeof(e->summary), "%.127s",
           (summary && summary[0]) ? summary : "");
  snprintf(e->body, sizeof(e->body), "%.511s",
           (body && body[0]) ? body : "");
  e->urgency = (urgency <= 2) ? urgency : 1;
  e->timestamp_sec = timestamp_sec;

  if (h->count < MWM_NOTIFY_HISTORY_CAP) {
    h->count++;
  }
  if (!replaced && h->unread_count < MWM_NOTIFY_HISTORY_CAP) {
    h->unread_count++;
  }
}

bool mwm_notify_history_remove_id(MwmNotifyHistory *h, uint32_t id) {
  if (!h || id == 0) return false;
  for (int i = 0; i < h->count; i++) {
    if (h->entries[i].id == id) {
      return mwm_notify_history_remove_at(h, i);
    }
  }
  return false;
}

bool mwm_notify_history_remove_at(MwmNotifyHistory *h, int index) {
  if (!h || index < 0 || index >= h->count) return false;
  if (index + 1 < h->count) {
    memmove(&h->entries[index], &h->entries[index + 1],
            (size_t)(h->count - index - 1) * sizeof(h->entries[0]));
  }
  h->count--;
  if (h->unread_count > (uint32_t)h->count) {
    h->unread_count = (uint32_t)h->count;
  }
  return true;
}

void mwm_notify_history_clear(MwmNotifyHistory *h) {
  if (!h) return;
  h->count = 0;
  h->unread_count = 0;
}

void mwm_notify_history_set_dnd(MwmNotifyHistory *h, bool enabled) {
  if (!h) return;
  h->dnd = enabled;
}

bool mwm_notify_history_toggle_dnd(MwmNotifyHistory *h) {
  if (!h) return false;
  h->dnd = !h->dnd;
  return h->dnd;
}

void mwm_notify_history_mark_read(MwmNotifyHistory *h) {
  if (!h) return;
  h->unread_count = 0;
}

bool mwm_notify_state_file_path(char *out, size_t out_sz) {
  if (!out || out_sz < 32) return false;
  const char *rt = getenv("XDG_RUNTIME_DIR");
  if (!rt || !rt[0]) return false;
  int n = snprintf(out, out_sz, "%s/modernwm-notify-state", rt);
  return n > 0 && (size_t)n < out_sz;
}

bool mwm_notify_state_write(const MwmNotifyHistory *h, const char *path_override) {
  if (!h) return false;
  char path[256];
  if (path_override && path_override[0]) {
    snprintf(path, sizeof(path), "%.255s", path_override);
  } else if (!mwm_notify_state_file_path(path, sizeof(path))) {
    return false;
  }
  char buf[96];
  snprintf(buf, sizeof(buf), "dnd=%d count=%d unread=%u\n",
           h->dnd ? 1 : 0, h->count, (unsigned)h->unread_count);
  return modernwm_write_file_atomic(path, buf, strlen(buf));
}

bool mwm_notify_state_read(bool *dnd_out, int *count_out, int *unread_out,
                           const char *path_override) {
  char path[256];
  if (path_override && path_override[0]) {
    snprintf(path, sizeof(path), "%.255s", path_override);
  } else if (!mwm_notify_state_file_path(path, sizeof(path))) {
    return false;
  }
  FILE *f = fopen(path, "r");
  if (!f) return false;
  int dnd = 0, cnt = 0, unread = 0;
  int matched = fscanf(f, "dnd=%d count=%d unread=%d", &dnd, &cnt, &unread);
  fclose(f);
  if (matched < 1) return false;
  if (dnd_out) *dnd_out = (dnd != 0);
  if (count_out) *count_out = (cnt >= 0 && cnt <= MWM_NOTIFY_HISTORY_CAP) ? cnt : 0;
  if (unread_out) *unread_out = (unread >= 0 && unread <= MWM_NOTIFY_HISTORY_CAP) ? unread : 0;
  return true;
}
