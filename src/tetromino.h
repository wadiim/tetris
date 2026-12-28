#ifndef TETROMINO_H
#define TETROMINO_H

#define TETROMINO_BITMAP_WIDTH 4
#define TETROMINO_BITMAP_HEIGHT 4
#define TETROMINO_BITMAP_SIZE 16

typedef struct Tetromino
{
	int id;
	size_t shape_id;
	size_t pos;
	_Bool bitmap[TETROMINO_BITMAP_SIZE];
} Tetromino;

void initialize_tetromino(Tetromino *tetromino, size_t pos);
void rotate_tetromino_clockwise(Tetromino *tetromino);
void rotate_tetromino_anticlockwise(Tetromino *tetromino);

#endif
