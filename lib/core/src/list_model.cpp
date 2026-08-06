#include "list_model.h"
#include <string.h>

void list_init(ListModel* m) {
  if (!m) return;
  m->count = 0;
}

void list_add(ListModel* m, const Notification* n) {
  if (!m || !n) return;
  if (m->count >= LIST_MAX) {
    // Shift everything down by 1, dropping the oldest (last)
    memmove(&m->items[1], &m->items[0], (LIST_MAX - 1) * sizeof(Notification));
    m->items[0] = *n;
  } else {
    if (m->count > 0) {
      memmove(&m->items[1], &m->items[0], m->count * sizeof(Notification));
    }
    m->items[0] = *n;
    m->count++;
  }
}

void list_clear(ListModel* m) {
  if (!m) return;
  m->count = 0;
}

const Notification* list_get(const ListModel* m, int index) {
  if (!m || index < 0 || index >= m->count) return nullptr;
  return &m->items[index];
}

int list_count(const ListModel* m) {
  return m ? m->count : 0;
}
