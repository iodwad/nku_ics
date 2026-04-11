#include "nemu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <sys/types.h>
#include <regex.h>

enum {
  TK_NOTYPE = 256,

  /* TODO: Add more token types */

	TK_NUM, TK_HEXNUM, TK_REG, 
	TK_NEG, TK_DEREF, 
	TK_EQ, TK_NEQ, TK_LEQ, TK_GEQ, TK_LAND, TK_LOR, 
	TK_LSHIFT, TK_RSHIFT, 

};

static int get_precedence(int type) {
	switch (type) {
		case TK_NEG:
		case TK_DEREF:
		case '!':
		case '~':
			return 13;
		case '*':
		case '/':
			return 12;
		case '+':
		case '-':
			return 11;
		case TK_LSHIFT:
		case TK_RSHIFT:
			return 10;
		case TK_LEQ:
		case TK_GEQ:
		case '<':
		case '>':
			return 9;
		case TK_EQ:
		case TK_NEQ:
			return 8;
		case '&':
			return 7;
		case '^':
			return 6;
		case '|':
			return 5;
		case TK_LAND:
			return 4;
		case TK_LOR:
			return 3;
		default:
			Log("type=%d", type);
			assert(0);
			return -1;
	}
	return -1;
}

static struct rule {
  char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},              // spaces
	{"<=", TK_LEQ},                 // <=
	{"<<", TK_LSHIFT},              // <<, bitwise
	{"<", '<'},                     // <
	{">=", TK_GEQ},                 // >=
	{">>", TK_RSHIFT},              // >>
	{">", '>'},                     // >
  {"\\+", '+'},                   // plus
  {"==", TK_EQ},                  // equal
	{"!=", TK_NEQ},                 // ==
	{"&&", TK_LAND},                // &&
	{"&", '&'},                     // &
	{"\\|\\|", TK_LOR},             // ||
	{"\\|", '|'},                   // |
	{"~", '~'},                     // ~
	{"\\^", '^'},                   // ^
	{"!", '!'},                     // !
	{"-", '-'}, 					          // sub
	{"/", '/'},                     // div
	{"\\*", '*'},                   // multiply
	{"\\(", '('},                   // left brace
	{"\\)", ')'},                   // right brace
	{"0[xX][0-9a-fA-F]+", TK_HEXNUM},     // HEXNUM
	{"[0-9]+", TK_NUM},             // TK_NUM
	{"\\$[a-z]+", TK_REG}, // TK_REG
};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]) )

static regex_t re[NR_REGEX];

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

Token tokens[32];
int nr_token;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);
        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {	
					case TK_NOTYPE:
						break;

					case TK_NUM:
					case TK_HEXNUM:
					case TK_REG:
						tokens[nr_token].type = rules[i].token_type;

						assert(substr_len < 32); // need one char for '\0'
						// int len = min(substr_len, 31);
						int len = substr_len < 31 ? substr_len : 31;
						strncpy(tokens[nr_token].str, substr_start, len);
						tokens[nr_token].str[len] = '\0';

						++nr_token;
						break;

          default: 
						tokens[nr_token].type = rules[i].token_type;
						++nr_token;
						break;
        }

        break;
      }
    }
    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

	Log("nr_token=%d", nr_token);
	for (int i = 0; i < nr_token; ++i) {
		Log("type=%d str=%s", tokens[i].type, tokens[i].str);
	}

  return true;
}

static bool is_expr_valid;

static bool check_parentheses(int l, int r) {
	if (tokens[l].type != '(' || tokens[r].type != ')') return false;
	int tot = 1;
	for (int i = l + 1; i < r; ++i) {
		if (tokens[i].type == '(') ++tot;
		if (tokens[i].type == ')') --tot;
		if (tot == 0) return false;
	}
	return tot == 1;
}

static uint32_t eval(int l, int r) {
	// Log("l=%d r=%d", l, r);
	if (l > r) {
		is_expr_valid = false;
		Log("empty expr");
		return 0;
	} else if (l == r) {
		int num;
		switch (tokens[l].type) {
			case TK_NUM: 
				sscanf(tokens[l].str, "%d", &num);
				return num;
			case TK_HEXNUM:
				sscanf(tokens[l].str, "%x", &num);
				return num;
			case TK_REG:	
				// TODO;
				// char *_reg = tokens[l].str + 1;
				for (int i = R_EAX; i <= R_EDI; ++i) 
					if (strcmp(regsl[i], tokens[l].str + 1) == 0) return reg_l(i);
				for (int i = R_AX; i <= R_DI; ++i)
					if (strcmp(regsw[i], tokens[l].str + 1) == 0) return reg_w(i);
				for (int i = R_AL; i <= R_BH; ++i)
					if (strcmp(regsb[i], tokens[l].str + 1) == 0) return reg_b(i);
				if (strcmp("eip", tokens[l].str + 1) == 0) return cpu.eip;
				is_expr_valid = false;
				Log("register name error");
			default:
				is_expr_valid = false;
				Log("Not num");
				return 0;
		}
		return num;
	} else if (check_parentheses(l, r)) {
		return eval(l + 1, r - 1);
	} else {
		// find dominant operation
		int op = -1, min_p = 9999, tot = 0;
		for (int i = l; i <= r; ++i) {
			if (tokens[i].type == TK_NUM || tokens[i].type == TK_HEXNUM || tokens[i].type == TK_REG) {
				continue;
			} else if (tokens[i].type == '(') {
				++tot;
			} else if (tokens[i].type == ')') {
				--tot;
				if (tot < 0) {
					is_expr_valid = false;
					// Log("bracket match failed");
					Log("bracket match failed, l=%d r=%d i=%d", l, r, i);
					return 0;
				}
			} else if (tot == 0) {
				/*
				if (op == -1)
					op = i;
				else if (tokens[i].type == '-' || tokens[i].type == '+')
					op = i;
				else if (tokens[op].type == '*' || tokens[op].type == '/')
					op = i;
					*/
				// if (op == -1 || get_precence(tokens[i].type) <= get_precence(tokens[op].type)) {

				int nowp = get_precedence(tokens[i].type);
				if (nowp <= min_p) {
					if (nowp != min_p || min_p != get_precedence(TK_NEG)) {
						op = i;
						min_p = nowp;
					}
				}
			}
		}

		if (min_p == get_precedence(TK_NEG)) {
			uint32_t val = eval(op + 1, r);
			switch (tokens[op].type) {
				case TK_NEG: return -val;
				case TK_DEREF: return vaddr_read(val, 4);
				case '!': return !val;
				case '~': return ~val;
				default:
					assert(0);	
					return 0;
			}
		}

		uint32_t val1 = eval(l, op - 1), val2 = eval(op + 1, r);
		if (is_expr_valid == false) return 0;
		switch (tokens[op].type) {	
			case '*': return val1 * val2;
			case '/':
				if (val2 == 0) { 
					is_expr_valid = false; 
					Log("Divided by 0");
					return 0;
				}
				return val1 / val2;
			case '+': return val1 + val2;
			case '-': return val1 - val2;
			case TK_LAND: return val1 && val2;
			case TK_LOR: return val1 || val2;
			case TK_EQ: return val1 == val2;
			case TK_NEQ: return val1 != val2;
			case TK_LEQ: return val1 <= val2;
			case '<': return val1 < val2;
			case TK_GEQ: return val1 >= val2;
			case '>': return val1 > val2;
			case '&': return val1 & val2;
			case '|': return val1 | val2;
			case '^': return val1 ^ val2;
			case TK_LSHIFT: return val1 << val2;
			case TK_RSHIFT: return val1 >> val2;
			default:
				is_expr_valid = false;
				Log("Other");
				return 0;
		}
	}
}

uint32_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  // TODO();
	for (int i = 0; i < nr_token; ++i) {
		if (tokens[i].type == '*' && 
				(i == 0 || (tokens[i - 1].type != TK_NUM && tokens[i - 1].type != ')'))) {
			tokens[i].type = TK_DEREF;
		}
		if (tokens[i].type == '-' &&
				(i == 0 || (tokens[i - 1].type != TK_NUM && tokens[i - 1].type != ')'))) {
			tokens[i].type = TK_NEG;
		}
	}

	is_expr_valid = true; // initialization

	int32_t result = eval(0, nr_token - 1);
	if (is_expr_valid) {
		*success = true;
		return result;
	} 

	*success = false;
  return 0;
}
