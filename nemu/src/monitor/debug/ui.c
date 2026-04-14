#include "monitor/monitor.h"
#include "monitor/expr.h"
#include "monitor/watchpoint.h"
#include "nemu.h"

#include <stdlib.h>
#include <readline/readline.h>
#include <readline/history.h>

void cpu_exec(uint64_t);

/* We use the `readline' library to provide more flexibility to read from stdin. */
char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}

static int cmd_q(char *args) {
  return -1;
}

static int cmd_help(char *args);

static int cmd_si(char *args);

static int cmd_info(char *args);

static int cmd_p(char *args);

static int cmd_x(char *args);

static int cmd_w(char *args);

static int cmd_d(char *args);

/*
static struct {
  char *name;
  char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display informations about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },

	{ "si", "Step instruction", cmd_si },
	{ "info", "info", cmd_info },
	{ "p", "p EXPR", cmd_p }, 
	{ "x", "x", cmd_x },
	{ "w", "w", cmd_w }, 
	{ "d", "d", cmd_d }, 
};
*/

static struct {
	char *name;
	char *description;
	int (*handler) (char *);
} cmd_table [] = {
	{ "help", "Display informations about all supported commands", cmd_help },
	{ "c", "Continue the execution of the program", cmd_c },
	{ "q", "Exit NEMU", cmd_q },

	/* TODO: Add more commands */
	{ "si", "Single step execution: si [N]. Step N instructions, default is 1", cmd_si },
	{ "info", "Print program status: info r (registers) or info w (watchpoints)", cmd_info },
	{ "p", "Evaluate expression: p EXPR. Calculate the value of the given expression", cmd_p },
	{ "x", "Scan memory: x N EXPR. Evaluate EXPR as address, print N consecutive 4-bytes in hex", cmd_x },
	{ "w", "Set watchpoint: w EXPR. Pause program when the value of EXPR changes", cmd_w },
	{ "d", "Delete watchpoint: d N. Delete the watchpoint with ID number N", cmd_d },
};
#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

static int cmd_si(char *args) {
	char *arg = strtok(NULL, " ");
	int i;

	if (arg == NULL) {
		i = 1;
	} else {
		sscanf(arg, "%d", &i);
	}

	cpu_exec(i); // no need to care about if i < 0
	return 0;
}

static int cmd_info(char *args) {
	char *arg = strtok(NULL, " ");

	if (arg == NULL) {
		printf("ERROR: lack of subcmd for info\n");
		return 0;
	}
	if (strcmp(arg, "r") == 0) { // registers
		for (int i = R_EAX; i <= R_EDI; ++i) 
			printf("%s %#20x %20d\n", regsl[i], reg_l(i), reg_l(i));
		printf("eip %#20x\n", cpu.eip);
		for (int i = R_AX; i <= R_DI; ++i) 
			printf("%s %#20x %20d\n", regsw[i], reg_w(i), reg_w(i));
		for (int i = R_AL; i <= R_BH; ++i) 
			printf("%s %#20x %20d\n", regsb[i], reg_b(i), reg_b(i));
	} else if (strcmp(arg, "w") == 0) { // watchpoints
		// printf("waiting for implement\n");
		info_wp();
	} else {
		printf("ERROR: valid args\n");
	}
	return 0;
}

static int cmd_p(char *args) {
	bool is_success;
	int result = expr(args, &is_success);
	if (is_success) {
		printf("result = %d\n", result);
		return 0;
	}

	printf("Invalid expression!\n");
	return 0;
}

static int cmd_x(char *args) { 
	char *arg = strtok(NULL, " ");
	int n, val;
	if (arg == NULL) {
		printf("ERROR: lack of parameter\n");
		return 0;
	}
	sscanf(arg, "%d", &n);
	// arg = strtok(NULL, " ");
	char *expr_str = arg + strlen(arg) + 1;
	// puts(expr_str); assert(0);
	if (*expr_str == '\0') {
		printf("ERORR: lack of parameter\n");
		return 0;
	}
	// sscanf(arg, "%x", &expr);
	// Log("n=%d expr=%x\n", n, expr);
	bool is_success = false; 
	val = expr(expr_str, &is_success);
	if (is_success == false) {
		printf("Invalid expression!\n");
		return 0;
	}

	for (int i = 0; i < n; ++i) {
		printf("%#x:  %#.8x\n", val, vaddr_read(val, 4));
		val += 4;
	}
	return 0;
}

static int cmd_w(char *args) {
	char *arg = args;
	while (*arg == ' ') ++arg;
	puts(arg);
	if (*arg == '\0') {
		printf("ERROR: lack of parameter\n");
		return 0;
	}
	bool is_valid_expr = false;
	int nowv = expr(arg, &is_valid_expr);
	if (!is_valid_expr) {
		printf("ERORR: invalid expr!\n");
		return 0;
	}
	WP *now_wp = new_wp();
	strcpy(now_wp->expr_str, arg);
	now_wp->val = nowv;
	return 0;
}

static int cmd_d(char *args) {
	char *arg = strtok(NULL, " ");
	if (arg == NULL) {
		printf("ERROR: lack of parameter\n");
		return 0;
	}
	int N;
	sscanf(args, "%d", &N);
	WP *now_wp = find_wp(N);
	if (now_wp == NULL) {
		printf("watchpoints not found!\n");
		return 0;
	}
	free_wp(now_wp);
	return 0;
}

void ui_mainloop(int is_batch_mode) {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  while (1) {
    char *str = rl_gets();
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef HAS_IOE
    extern void sdl_clear_event_queue(void);
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}
