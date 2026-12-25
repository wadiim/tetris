#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tetromino.h"
#include "tetris.h"
#include "utils.h"
#include "term.h"

#define CELLS_SIZE BOARD_ROWS*BOARD_COLS
#define START_POS BOARD_COLS + BOARD_COLS/2 - TETROMINO_BITMAP_WIDTH/2

static bool is_colliding(Tetris *tetris, size_t new_pos);
static bool move_active_tetromino(Tetris *tetris, size_t step);
static bool insert_tetromino(Tetris *tetris, Tetromino *tetromino);
static void remove_tetromino(Tetris *tetris, Tetromino *tetromino);
static void overwrite_tetromino(Tetris *tetris, Tetromino *tetromino, int val);
static bool rotate_active_tetromino(
	Tetris *tetris,
	void (*rotate)(Tetromino *tetromino),
	void (*undo)(Tetromino *tetromino));

void initialize_tetris(Tetris *tetris)
{
	tetris->active_tetromino = NULL;

	if ((tetris->cells = calloc(CELLS_SIZE, sizeof(int))) == NULL) {
		die("Failed to initialize tetris");
	}

	/* Add horizontal borders */
	for (size_t i = 0; i < BOARD_COLS; ++i) {
		tetris->cells[i] = 1;
		tetris->cells[CELLS_SIZE - i - 1] = 1;
	}

	/* Add vertical borders */
	for (size_t i = BOARD_COLS; i < CELLS_SIZE; i += BOARD_COLS) {
		tetris->cells[i-1] = 1;
		tetris->cells[i] = 1;
	}

	/* Initialize next tetromino */
	if ((tetris->next_tetromino = malloc(sizeof(Tetromino))) == NULL) {
		die("Failed to initialize next tetromino");
	}
	initialize_tetromino(tetris->next_tetromino, START_POS);
}

void terminate_tetris(Tetris *tetris)
{
	free(tetris->cells);
	free(tetris->active_tetromino);
}

bool add_new_tetromino(Tetris *tetris)
{
	free(tetris->active_tetromino);
	tetris->active_tetromino = tetris->next_tetromino;
	if ((tetris->next_tetromino = malloc(sizeof(Tetromino))) == NULL) {
		die("Failed to add new tetromino");
	}
	initialize_tetromino(tetris->next_tetromino, START_POS);
	return insert_tetromino(tetris, tetris->active_tetromino);
}

bool move_active_tetromino_left(Tetris *tetris)
{
	return move_active_tetromino(tetris, -1);
}

bool move_active_tetromino_right(Tetris *tetris)
{
	return move_active_tetromino(tetris, 1);
}

bool move_active_tetromino_down(Tetris *tetris)
{
	return move_active_tetromino(tetris, BOARD_COLS);
}

bool rotate_active_tetromino_clockwise(Tetris *tetris)
{
	return rotate_active_tetromino(
		tetris,
		rotate_tetromino_clockwise,
		rotate_tetromino_anticlockwise);
}

bool rotate_active_tetromino_anticlockwise(Tetris *tetris)
{
	return rotate_active_tetromino(
		tetris,
		rotate_tetromino_anticlockwise,
		rotate_tetromino_clockwise);
}

void drop_active_tetromino(Tetris *tetris)
{
	while (move_active_tetromino_down(tetris))
	{
	}
}

size_t remove_full_rows(Tetris *tetris)
{
	size_t start = tetris->active_tetromino->pos / BOARD_COLS;
	size_t end = (start + TETROMINO_BITMAP_HEIGHT + 1 > BOARD_ROWS - 1) ? BOARD_ROWS - 1 : start + TETROMINO_BITMAP_HEIGHT + 1;

	bool is_full = false;
	size_t num_of_rows_removed = 0;
	for (size_t row = start; row < end; ++row) {
		is_full = true;
		for (size_t col = 1; col < BOARD_COLS - 1; ++col) {
			if (tetris->cells[col + row*BOARD_COLS] == 0) {
				is_full = 0;
				break;
			}
		}

		if (!is_full) continue;

		for (size_t col = 1; col < BOARD_COLS - 1; ++col) {
			tetris->cells[col + row*BOARD_COLS] = 0;
		}
		++num_of_rows_removed;
	}

	return num_of_rows_removed;
}

void remove_empty_rows(Tetris *tetris)
{
	size_t start = tetris->active_tetromino->pos / BOARD_COLS;

	bool is_empty = false;
	for (size_t row = BOARD_ROWS - 2; row >= start; --row)
	{
		is_empty = true;
		for (size_t col = 1; col < BOARD_COLS - 1; ++col) {
			if (tetris->cells[col + row*BOARD_COLS] != 0) {
				is_empty = false;
				break;
			}
		}

		if (!is_empty) continue;

		for (size_t col = 1; col < BOARD_COLS - 1; ++col) {
			for (size_t tmp_row = row; tmp_row > 1; --tmp_row) {
				tetris->cells[col + tmp_row*BOARD_COLS] = tetris->cells[col + (tmp_row - 1)*BOARD_COLS];
			}
		}
		++row;
		++start;
	}
}

static bool is_colliding(Tetris *tetris, size_t new_pos)
{
	for (size_t y = 0; y < TETROMINO_BITMAP_WIDTH; ++y) {
		for (size_t x = 0; x < TETROMINO_BITMAP_WIDTH; ++x) {
			if (
				tetris->active_tetromino->bitmap[x + y*TETROMINO_BITMAP_WIDTH] == 1
				&& tetris->cells[new_pos + x + y*BOARD_COLS] != 0
				&& tetris->cells[new_pos + x + y*BOARD_COLS] != tetris->active_tetromino->id
			) {
				return true;
			}
		}
	}
	return false;
}

bool move_active_tetromino(Tetris *tetris, size_t step)
{
	if (is_colliding(tetris, tetris->active_tetromino->pos + step)) {
		return false;
	}
	remove_tetromino(tetris, tetris->active_tetromino);
	tetris->active_tetromino->pos += step;
	insert_tetromino(tetris, tetris->active_tetromino);
	return true;
}

bool insert_tetromino(Tetris *tetris, Tetromino *tetromino)
{
	if (is_colliding(tetris, tetromino->pos)) return false;
	overwrite_tetromino(tetris, tetromino, tetromino->id);
	return true;
}

void remove_tetromino(Tetris *tetris, Tetromino *tetromino)
{
	overwrite_tetromino(tetris, tetromino, 0);
}

void overwrite_tetromino(Tetris *tetris, Tetromino *tetromino, int val)
{
	for (size_t y = 0; y < TETROMINO_BITMAP_WIDTH; ++y) {
		for (size_t x = 0; x < TETROMINO_BITMAP_WIDTH; ++x) {
			if (tetromino->bitmap[x + y*TETROMINO_BITMAP_WIDTH] == 1) {
				tetris->cells[tetromino->pos + x + y*BOARD_COLS] = val;
			}
		}
	}
}

static bool rotate_active_tetromino(
	Tetris *tetris,
	void (*rotate)(Tetromino *tetromino),
	void (*undo)(Tetromino *tetromino))
{
	bool rotated = true;
	remove_tetromino(tetris, tetris->active_tetromino);
	rotate(tetris->active_tetromino);
	if (is_colliding(tetris, tetris->active_tetromino->pos)) {
		undo(tetris->active_tetromino);
		rotated = false;
	}
	insert_tetromino(tetris, tetris->active_tetromino);
	return rotated;
}
