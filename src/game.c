#define _DEFAULT_SOURCE
#define _POSIC_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "game.h"
#include "term.h"
#include "tetris.h"
#include "tetromino.h"
#include "utils.h"

#define CELLS_PER_SEC 2
#define SOFT_DROP_CELLS_PER_SEC (4*CELLS_PER_SEC)
#define ROW_REMOVALS_PER_SEC 4

#define USECS_IN_SEC 1e6
#define NSECS_IN_SEC 1e9

#define PREVIEW_ROWS 8
#define PREVIEW_COLS 8

#define SCORE_VIEW_COLS 8

#define CELL_WIDTH_IN_CHARS 2
#define MAX_BOX_SEQ_LEN_IN_BYTES 6
#define MAX_ESC_SEQ_LEN_IN_BYTES 10

#define CANVAS_COLS ((BOARD_COLS - 1) + (PREVIEW_COLS - 1))
#define CANVAS_WIDTH_IN_CHARS CANVAS_COLS*CELL_WIDTH_IN_CHARS
#define CANVAS_HEIGHT_IN_CHARS (BOARD_ROWS - 1)

#define BOARD_SIZE_IN_CHARS CELL_WIDTH_IN_CHARS*BOARD_COLS*BOARD_ROWS
#define BOARD_SIZE_IN_BYTES BOARD_SIZE_IN_CHARS*MAX_BOX_SEQ_LEN_IN_BYTES
#define BOARD_CAPACITY_IN_BYTES BOARD_SIZE_IN_BYTES + BOARD_ROWS*MAX_ESC_SEQ_LEN_IN_BYTES

#define PREVIEW_WIDTH_IN_BYTES PREVIEW_COLS*CELL_WIDTH_IN_CHARS*MAX_BOX_SEQ_LEN_IN_BYTES
#define PREVIEW_CAPACITY (PREVIEW_ROWS + MAX_ESC_SEQ_LEN_IN_BYTES)*PREVIEW_WIDTH_IN_BYTES

static char *BOX_SEQS[] = {
	"\xE2\x94\xBC\xE2\x94\x80", /* 0b0000 -> "┼─" */
	"\xE2\x94\x9C\xE2\x94\x80", /* 0b0001 -> "├─" */
	"\xE2\x94\xB4\xE2\x94\x80", /* 0b0010 -> "┴─" */
	"\xE2\x94\x94\xE2\x94\x80", /* 0b0011 -> "└─" */
	"\xE2\x94\xA4 ",            /* 0b0100 -> "┤ " */
	"\xE2\x94\x82 ",            /* 0b0101 -> "│ " */
	"\xE2\x94\x98 ",            /* 0b0110 -> "┘ " */
	"",                         /* 0b0111 -> ""   */
	"\xE2\x94\xAC\xE2\x94\x80", /* 0b1000 -> "┬─" */
	"\xE2\x94\x8C\xE2\x94\x80", /* 0b1001 -> "┌─" */
	"\xE2\x94\x80\xE2\x94\x80", /* 0b1010 -> "──" */
	"",                         /* 0b1011 -> ""   */
	"\xE2\x94\x90 ",            /* 0b1100 -> "┐ " */
	"",                         /* 0b1101 -> ""   */
	"",                         /* 0b1110 -> ""   */
	"  "                        /* 0b1111 -> "  " */
};

static void update_screen(Game *game);
static int *get_cell_neighbours(size_t idx, size_t width, int *cells);
static char *cell_to_box_seq(size_t idx, size_t width, int *cells);
static char *get_board_string(Tetris *tetris, size_t start_x, size_t start_y);
static char *get_preview_string(Tetris *tetris, size_t start_x, size_t start_y);
static int *get_preview_bitmap(Tetromino *tetromino);
static char *get_score_view_string(Game *game, size_t start_x, size_t start_y);
static bool handle_bottom_collision(Game *game);
static void update_score(Game *game, size_t num_of_rows_removed);

void initialize_game(Game *game)
{
	game->score = 0;
	game->tetris = malloc(sizeof(Tetris));
	initialize_tetris(game->tetris);
	add_new_tetromino(game->tetris);
}

void terminate_game(Game *game)
{
	terminate_tetris(game->tetris);
	free(game->tetris);
}

void game_loop(Game *game)
{
	bool is_soft_drop = false;

	struct timespec start, end;
	clock_gettime(CLOCK_MONOTONIC, &start);

	struct timeval tv = {
		.tv_sec = 0,
		.tv_usec = 0,
	};

	int input;
	while ((input = get_input_or_timeout(&tv)) != 'q') {
		switch (input)
		{
		case 'h':
		case ARROW_LEFT:
			move_active_tetromino_left(game->tetris);
			break;
		case 'l':
		case ARROW_RIGHT:
			move_active_tetromino_right(game->tetris);
			break;
		case 'j':
		case ARROW_DOWN:
			rotate_active_tetromino_clockwise(game->tetris);
			break;
		case 'k':
		case ARROW_UP:
			rotate_active_tetromino_anticlockwise(game->tetris);
			break;
		case 'H':
		case SHIFT_ARROW_LEFT:
			while (move_active_tetromino_left(game->tetris)) {}
			break;
		case 'L':
		case SHIFT_ARROW_RIGHT:
			while (move_active_tetromino_right(game->tetris)) {}
			break;
		case ' ':
			is_soft_drop = !is_soft_drop;
			break;
		case ENTER:
			drop_active_tetromino(game->tetris);
			break;
		}

		clock_gettime(CLOCK_MONOTONIC, &end);
		double elapsed = (end.tv_sec - start.tv_sec)
			+ (end.tv_nsec - start.tv_nsec) / NSECS_IN_SEC;
		double step_time = (is_soft_drop)
			? 1.0/SOFT_DROP_CELLS_PER_SEC : 1.0/CELLS_PER_SEC;

		bool is_time_to_move_down = elapsed >= step_time;
		if (is_time_to_move_down) {
			bool is_colliding = move_active_tetromino_down(game->tetris) == 0;
			if (is_colliding) {
				if (!handle_bottom_collision(game)) return;
				is_soft_drop = false;
			}
			start = end;
			tv.tv_usec = USECS_IN_SEC*step_time;
		} else {
			tv.tv_usec = USECS_IN_SEC*(step_time - elapsed);
		}
		tv.tv_sec = 0;

		if (is_time_to_move_down || input > 0) update_screen(game);
	}
}

static void update_screen(Game *game)
{
	size_t wrows, wcols;
	get_window_size(&wcols, &wrows);
	if (wcols < CANVAS_WIDTH_IN_CHARS || wrows < CANVAS_HEIGHT_IN_CHARS) {
		die("Too small window size");
	}

	size_t start_x = (wcols - CELL_WIDTH_IN_CHARS*BOARD_COLS - PREVIEW_COLS) / 2;
	size_t start_y = (wrows - CANVAS_HEIGHT_IN_CHARS) / 2;

	char *board_string = get_board_string(game->tetris, start_x, start_y);
	start_x += (BOARD_COLS - 1)*CELL_WIDTH_IN_CHARS;
	char *preview_string = get_preview_string(game->tetris, start_x, start_y);
	start_y += PREVIEW_ROWS;
	char *score_view_string = get_score_view_string(game, start_x, start_y);

	write(STDOUT_FILENO, board_string, strlen(board_string));
	write(STDOUT_FILENO, preview_string, strlen(preview_string));
	write(STDOUT_FILENO, score_view_string, strlen(score_view_string));

	free(score_view_string);
	free(preview_string);
	free(board_string);
}

static int *get_cell_neighbours(size_t idx, size_t width, int *cells)
{
	int *n = malloc(4*sizeof(int));
	if (n == NULL) {
		die("Failed to get cell's neighbours");
	}
	n[0] = (idx < width + 1) ? 0 : cells[idx - width - 1];
	n[1] = (idx < width) ? 0 : cells[idx - width];
	n[2] = (idx < 1) ? 0 : cells[idx - 1];
	n[3] = cells[idx];
	return n;
}

static char *cell_to_box_seq(size_t idx, size_t width, int *cells)
{
	size_t bchar_idx = 0;
	int *n = get_cell_neighbours(idx, width, cells);
	if (n[0] == n[2]) bchar_idx += 1;
	if (n[2] == n[3]) bchar_idx += 2;
	if (n[3] == n[1]) bchar_idx += 4;
	if (n[1] == n[0]) bchar_idx += 8;
	free(n);
	return BOX_SEQS[bchar_idx];
}

static char *get_board_string(Tetris *tetris, size_t start_x, size_t start_y)
{
	size_t str_pos = 0;

	char *str = malloc(BOARD_CAPACITY_IN_BYTES*sizeof(char));
	if (str == NULL) {
		die("Failed to generate string representation of tetris");
	}

	for (size_t i = BOARD_COLS; i < BOARD_COLS*BOARD_ROWS; ++i) {
		if (i % BOARD_COLS == 0) {
			str_pos += sprintf(
				str + str_pos,
				"\x1b[%zu;%zuH",
				start_y + (i / BOARD_COLS), start_x);
			continue;
		}

		char *bchars = cell_to_box_seq(i, BOARD_COLS, tetris->cells);
		memcpy(str + str_pos, bchars, strlen(bchars));
		str_pos += strlen(bchars);
	}

	str[str_pos] = '\0';
	return str;
}

static char *get_preview_string(Tetris *tetris, size_t start_x, size_t start_y)
{
	size_t str_pos = 0;
	int *bitmap = get_preview_bitmap(tetris->next_tetromino);

	char *str = malloc(PREVIEW_CAPACITY*sizeof(char));
	if (str == NULL) {
		die("Failed to allocate string for tetromino preview");
	}

	for (size_t row = 1; row < PREVIEW_ROWS; ++row) {
		str_pos += sprintf(
			str + str_pos,
			"\x1b[%zu;%zuH",
			row + start_y, start_x);
		for (size_t col = 1; col < PREVIEW_COLS; ++col) {
			char *bchars = cell_to_box_seq(
				row*PREVIEW_COLS + col,
				PREVIEW_COLS,
				bitmap);
			memcpy(str + str_pos, bchars, strlen(bchars));
			str_pos += strlen(bchars);
		}
	}
	str[str_pos] = '\0';
	free(bitmap);

	return str;
}

static int *get_preview_bitmap(Tetromino *tetromino)
{
	int *bitmap = calloc(PREVIEW_COLS*PREVIEW_ROWS, sizeof(int));
	if (bitmap == NULL) {
		die("Failed to generate tetromino preview bitmap");
	}

	/* Generate borders */
	for (size_t i = 0; i < PREVIEW_COLS; ++i) {
		bitmap[i] = 1;
		bitmap[PREVIEW_COLS*PREVIEW_ROWS - i - 1] = 1;
		bitmap[i*PREVIEW_COLS] = 1;
		bitmap[i*PREVIEW_COLS + (PREVIEW_COLS - 1)] = 1;
	}

	for (size_t col = 0; col < TETROMINO_BITMAP_WIDTH; ++col) {
		for (size_t row = 0; row < TETROMINO_BITMAP_HEIGHT; ++row) {
			size_t preview_idx = (row + 2)*PREVIEW_COLS + (col + 2);
			bitmap[preview_idx] = tetromino->bitmap[row*4 + col];
		}
	}

	return bitmap;
}

static char *get_score_view_string(Game *game, size_t start_x, size_t start_y)
{
	char *str = malloc(3*SCORE_VIEW_COLS*MAX_BOX_SEQ_LEN_IN_BYTES*sizeof(char));
	if (str == NULL) {
		die("Failed to generate score view string");
	}

	size_t str_pos = sprintf(
		str,
		"\x1b[%zu;%zuH%s",
		start_y, start_x, BOX_SEQS[9]);

	for (size_t i = 0; i < (SCORE_VIEW_COLS / 2) + 1; ++i) {
		str_pos += sprintf(str + str_pos, "%s", BOX_SEQS[10]);
	}

	str_pos += sprintf(
		str + str_pos,
		"%s\x1b[%zu;%zuH%s%10zu%s\x1b[%zu;%zuH%s",
		BOX_SEQS[12],
		start_y + 1,
		start_x,
		BOX_SEQS[5],
		game->score,
		BOX_SEQS[5],
		start_y + 2,
		start_x,
		BOX_SEQS[3]);

	for (size_t i = 0; i < (SCORE_VIEW_COLS / 2) + 1; ++i) {
		str_pos += sprintf(str + str_pos, "%s", BOX_SEQS[10]);
	}

	str_pos += sprintf(str + str_pos, "%s", BOX_SEQS[6]);

	str[str_pos] = '\0';
	return str;
}

static bool handle_bottom_collision(Game *game)
{
	size_t num_of_rows_removed = remove_full_rows(game->tetris);
	if (num_of_rows_removed > 0) {
		update_score(game, num_of_rows_removed);
		update_screen(game);
		usleep(USECS_IN_SEC/ROW_REMOVALS_PER_SEC);
		remove_empty_rows(game->tetris);
	}
	return (add_new_tetromino(game->tetris) != 0);
}

static void update_score(Game *game, size_t num_of_rows_removed)
{
	switch (num_of_rows_removed)
	{
	case 1:
		game->score += 40;
		break;
	case 2:
		game->score += 100;
		break;
	case 3:
		game->score += 300;
		break;
	case 4:
		game->score += 1200;
		break;
	}
}
