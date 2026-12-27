#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"
#include "term.h"

char exit_msg[MAX_EXIT_MSG_LEN] = { 0 };

void die(const char *msg)
{
	if (errno) {
		char *errmsg = strerror(errno);
		snprintf(exit_msg, MAX_EXIT_MSG_LEN, "%s: %s", msg, errmsg);
		exit(errno);
	}

	snprintf(exit_msg, MAX_EXIT_MSG_LEN, "%s", msg);
	exit(EXIT_FAILURE);
}

void game_over(size_t final_score)
{
	snprintf(exit_msg, MAX_EXIT_MSG_LEN, "Score: %zu", final_score);
}

void show_exit_msg(void)
{
	puts(exit_msg);
}
