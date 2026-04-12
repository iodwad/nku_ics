#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint {
  int NO;
  struct watchpoint *next;

  /* TODO: Add more members if necessary */
	char expr_str[1 << 8];
	int hit_times;
	int val;
	/*
	watchpoint() {
		memset(expr_str, 0, sizeof(expr_str));
		val = 0;
		hit_times = 0;
	}
	*/
} WP;

#endif

extern WP* new_wp();
extern void free_wp(WP *wp);

extern void info_wp();
extern WP* find_wp(int n);
extern bool check_wp();
