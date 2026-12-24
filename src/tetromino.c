#include <stdlib.h>
#include <stdio.h>
#include <errno.h>

#include "tetromino.h"

typedef struct TetrominoShape {
	int size;
	int offset;
	int bitmap[TETROMINO_BITMAP_SIZE];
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

static int map_index_clockwise(int x, int y, int size, int offset);
static int map_index_anticlockwise(int x, int y, int size, int offset);
static void swap_bitmaps(
	int (*b1)[TETROMINO_BITMAP_SIZE],
	int (*b2)[TETROMINO_BITMAP_SIZE]);
static void rotate_tetromino(
	Tetromino *tetromino,
	int (*index_map)(int, int, int, int));

void initialize_tetromino(Tetromino *tetromino, int pos)
{
	size_t shape_count = sizeof(SHAPES) / sizeof(SHAPES[0]);
	static int id = 2;
	tetromino->id = id++;
	tetromino->pos = pos;
	tetromino->shape_id = rand() % shape_count;
	for (int i = 0; i < TETROMINO_BITMAP_SIZE; ++i) {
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

static int map_index_clockwise(int x, int y, int size, int offset)
{
	return (y + offset) + (size - x - 1 + offset)*TETROMINO_BITMAP_WIDTH;
}

static int map_index_anticlockwise(int x, int y, int size, int offset)
{
	return (size - y - 1 + offset) + (x - offset)*TETROMINO_BITMAP_WIDTH;
}

void swap_bitmaps(
	int (*b1)[TETROMINO_BITMAP_SIZE],
	int (*b2)[TETROMINO_BITMAP_SIZE])
{
	for (int i = 0; i < TETROMINO_BITMAP_SIZE; ++i) {
		int tmp = (*b1)[i];
		(*b1)[i] = (*b2)[i];
		(*b2)[i] = tmp;
	}
}

void rotate_tetromino(
	Tetromino *tetromino,
	int (*index_map)(int, int, int, int))
{
	int shape_id = tetromino->shape_id;
	int size = SHAPES[shape_id].size;
	int offset = SHAPES[shape_id].offset;
	int bitmap[TETROMINO_BITMAP_SIZE] = {0};

	for (int y = 0; y < size; ++y) {
		for (int x = offset; x < offset+size; ++x) {
			bitmap[x + y*TETROMINO_BITMAP_WIDTH] = tetromino->bitmap[index_map(x, y, size, offset)];
		}
	}

	swap_bitmaps(&tetromino->bitmap, &bitmap);
}
