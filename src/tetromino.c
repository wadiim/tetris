#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "tetromino.h"

typedef struct TetrominoShape {
	size_t size;
	size_t offset;
	bool bitmap[TETROMINO_BITMAP_SIZE];
} TetrominoShape;

static TetrominoShape SHAPES[] = {
	{
		/*   I   */
		.size = 4,
		.offset = 0,
		.bitmap = {
			0, 0, 0, 0,
			1, 1, 1, 1,
			0, 0, 0, 0,
			0, 0, 0, 0,
		},
	},
	{
		/*   J   */
		.size = 3,
		.offset = 0,
		.bitmap = {
			1, 0, 0, 0,
			1, 1, 1, 0,
			0, 0, 0, 0,
			0, 0, 0, 0,
		},
	},
	{
		/*   L   */
		.size = 3,
		.offset = 0,
		.bitmap = {
			0, 0, 1, 0,
			1, 1, 1, 0,
			0, 0, 0, 0,
			0, 0, 0, 0,
		},
	},
	{
		/*   O   */
		.size = 2,
		.offset = 1,
		.bitmap = {
			0, 1, 1, 0,
			0, 1, 1, 0,
			0, 0, 0, 0,
			0, 0, 0, 0,
		},
	},
	{
		/*   S   */
		.size = 3,
		.offset = 0,
		.bitmap = {
			0, 1, 1, 0,
			1, 1, 0, 0,
			0, 0, 0, 0,
			0, 0, 0, 0,
		},
	},
	{
		/*   T   */
		.size = 3,
		.offset = 0,
		.bitmap = {
			0, 1, 0, 0,
			1, 1, 1, 0,
			0, 0, 0, 0,
			0, 0, 0, 0,
		},
	},
	{
		/*   Z   */
		.size = 3,
		.offset = 0,
		.bitmap = {
			1, 1, 0, 0,
			0, 1, 1, 0,
			0, 0, 0, 0,
			0, 0, 0, 0,
		},
	},
};

static size_t map_index_clockwise(
	size_t x, size_t y, size_t size, size_t offset);
static size_t map_index_anticlockwise(
	size_t x, size_t y, size_t size, size_t offset);
static void swap_bitmaps(
	bool (*b1)[TETROMINO_BITMAP_SIZE],
	bool (*b2)[TETROMINO_BITMAP_SIZE]);
static void rotate_tetromino(
	Tetromino *tetromino,
	size_t (*index_map)(size_t, size_t, size_t, size_t));

void initialize_tetromino(Tetromino *tetromino, size_t pos)
{
	size_t shape_count = sizeof(SHAPES) / sizeof(SHAPES[0]);
	static int id = 2;
	tetromino->id = id++;
	tetromino->pos = pos;
	tetromino->shape_id = rand() % shape_count;
	for (size_t i = 0; i < TETROMINO_BITMAP_SIZE; ++i) {
		tetromino->bitmap[i] = SHAPES[tetromino->shape_id].bitmap[i];
	}
}

void rotate_tetromino_clockwise(Tetromino *tetromino)
{
	rotate_tetromino(tetromino, map_index_clockwise);
}

void rotate_tetromino_anticlockwise(Tetromino *tetromino)
{
	rotate_tetromino(tetromino, map_index_anticlockwise);
}

static size_t map_index_clockwise(
	size_t x, size_t y, size_t size, size_t offset)
{
	return (y + offset) + (size - x - 1 + offset)*TETROMINO_BITMAP_WIDTH;
}

static size_t map_index_anticlockwise(
	size_t x, size_t y, size_t size, size_t offset)
{
	return (size - y - 1 + offset) + (x - offset)*TETROMINO_BITMAP_WIDTH;
}

void swap_bitmaps(
	bool (*b1)[TETROMINO_BITMAP_SIZE],
	bool (*b2)[TETROMINO_BITMAP_SIZE])
{
	for (size_t i = 0; i < TETROMINO_BITMAP_SIZE; ++i) {
		bool tmp = (*b1)[i];
		(*b1)[i] = (*b2)[i];
		(*b2)[i] = tmp;
	}
}

void rotate_tetromino(
	Tetromino *tetromino,
	size_t (*index_map)(size_t, size_t, size_t, size_t))
{
	size_t shape_id = tetromino->shape_id;
	size_t size = SHAPES[shape_id].size;
	size_t offset = SHAPES[shape_id].offset;
	bool bitmap[TETROMINO_BITMAP_SIZE] = {0};

	for (size_t y = 0; y < size; ++y) {
		for (size_t x = offset; x < offset+size; ++x) {
			bitmap[x + y*TETROMINO_BITMAP_WIDTH] = tetromino->bitmap[index_map(x, y, size, offset)];
		}
	}

	swap_bitmaps(&tetromino->bitmap, &bitmap);
}
