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
		memset(wp_pool[i].expr_str, 0, sizeof(wp_pool[i].expr_str));
		wp_pool[i].val = 0; wp_pool[i].hit_times = 0;
  }
  wp_pool[NR_WP - 1].next = NULL;

  head = NULL;
  free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */

WP* new_wp() {
	if (free_ == NULL) {
		printf("not enough wp\n");
		assert(0);
	}
	WP *now = free_; free_ = free_->next;
	now->next = head; head = now;
	return now;
}

void free_wp(WP *wp) {
	if (wp == NULL) return;
	if (head == NULL) {
		printf("delete failed\n");
		assert(0);
	}
	WP *i = NULL;
	if (head == wp) {
		i = head->next;
		head->next = free_; free_ = head;
		head = i;
		return;
	}
	i = head;
	while (i->next != wp && i->next != NULL) i = i->next;
	if (i->next == NULL) {
		printf("wp not found\n");
		assert(0);
	}
	i->next = wp->next; 
	wp->next = free_; free_ = wp;
}

void info_wp() {
	if (head == NULL) {
		printf("No watchpoints.\n");
		return;
	}
	printf("Num          Hit_times          What                  Value\n");
	for (WP *i = head; i != NULL; i = i->next) {
		printf("%d            %d                  %s                     %d\n", i->NO, i->hit_times, i->expr_str, i->val);
	}
}

WP* find_wp(int n) {
	WP *i = head;
	while (i != NULL && i->NO != n) i = i->next;
	if (i == NULL || i->NO != n) return NULL;
	return i;
}

bool check_wp() {
	WP *i = head;
	bool status = true;
	while (i != NULL) {
		bool is_success;
		int now_val = expr(i->expr_str, &is_success);
		if (now_val != i->val) {
			printf("watchpoint %d: %s\n\n", i->NO, i->expr_str);
			printf("Old value = %d\n", i->val);
			printf("New Value = %d\n", now_val);
			i->val = now_val;
			status = false;
		}
		i = i->next;
	}
	return status;
}
