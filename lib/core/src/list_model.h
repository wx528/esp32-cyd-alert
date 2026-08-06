#pragma once
#include "notification.h"

#define LIST_MAX 20

struct ListModel {
  Notification items[LIST_MAX];
  int count;
};

void list_init(ListModel* m);
void list_add(ListModel* m, const Notification* n);  // insert at front, drop oldest if full
void list_clear(ListModel* m);
const Notification* list_get(const ListModel* m, int index);  // 0=newest, NULL if out of range
int list_count(const ListModel* m);
