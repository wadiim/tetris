#ifndef TERM_H
#define TERM_H

struct timeval;

enum KEY
{
	ENTER = 13,
	ESC = 27,
	ARROW_LEFT = 164,
	ARROW_UP,
	ARROW_RIGHT,
	ARROW_DOWN,
	SHIFT_ARROW_LEFT,
	SHIFT_ARROW_UP,
	SHIFT_ARROW_RIGHT,
	SHIFT_ARROW_DOWN,
};

void switch_to_alternate_buffer(void);
void switch_to_normal_buffer(void);
void hide_cursor(void);
void show_cursor(void);
void set_window_title(const char *title);
void get_window_size(size_t *x, size_t *y);
void switch_to_raw_mode(void);
void switch_to_cooked_mode(void);
int get_input_or_timeout(struct timeval *tv);
void clear_screen(void);
void init_sigaction(void);
void create_signal_handler(int signal, void (*handler)(int));
void destroy_signal_handler(int signal);

#endif
