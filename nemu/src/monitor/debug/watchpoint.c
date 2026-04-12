#include "monitor/watchpoint.h"
#include "monitor/expr.h"

#define NR_WP 32

static WP wp_pool[NR_WP];
static WP *head, *free_;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = &wp_pool[i + 1];
  }
  wp_pool[NR_WP - 1].next = NULL;

  head = NULL;
  free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */

int wp_tot;

WP* new_wp() {
	if (wp_tot == NR_WP) {
		assert(0);
	}
	++wp_tot;
	WP *now = free_; free_ = free_->next;
	now->next = head; head = now;
	return now;
}

void free_wp(WP *wp) {
	WP *i = NULL;
	if (head == wp) {
		i = head->next;
		head->next = free_; free_ = head;
		head = i;
	}
	i = head;
	for (i = head; i->next != wp; i = i->next);
}
