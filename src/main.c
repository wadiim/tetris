#include <time.h>
#include <stdlib.h>
#include <signal.h>
#include <stdio.h>

#include "game.h"
#include "term.h"

static int final_score = -1;

static void show_score(void);
static void handle_signal(int signal);

int main(void)
{
	Game game;

	srand(time(NULL));

	initialize_game(&game);
	atexit(show_score);

	switch_to_alternate_buffer();
	atexit(switch_to_normal_buffer);
	switch_to_raw_mode();
	atexit(switch_to_cooked_mode);
	hide_cursor();
	atexit(show_cursor);
	set_window_title("Tetris");
	init_sigaction();
	create_signal_handler(SIGWINCH, &handle_signal);

	game_loop(&game);

	final_score = game.score;
	terminate_game(&game);

	return 0;
}

void show_score(void)
{
	if (final_score < 0) return;
	printf("Score: %d\n", final_score);
}

void handle_signal(int signal)
{
	switch (signal)
	{
	case SIGWINCH:
		clear_screen();
		break;
	}
}
