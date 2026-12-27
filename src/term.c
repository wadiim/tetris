#define _XOPEN_SOURCE 700

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

#include "term.h"
#include "utils.h"

static struct termios orig_termios;
static struct sigaction sa;

static int get_char(void *c);
static void get_cursor_position(size_t *x, size_t *y);

void switch_to_alternate_buffer(void)
{
	if (write(STDOUT_FILENO, "\x1b[?1049h\x1b[H", 11) != 11) {
		die("Failed to switch to alternate buffer");
	}
}

void switch_to_normal_buffer(void)
{
	if (write(STDOUT_FILENO, "\x1b[?1049l", 8) != 8) {
		die("Failed to switch to normal buffer");
	}
}

void hide_cursor(void)
{
	if (write(STDOUT_FILENO, "\x1b[?25l", 6) != 6) {
		die("Failed to hide cursor");
	}
}

void show_cursor(void)
{
	if (write(STDOUT_FILENO, "\x1b[?25h", 6) != 6) {
		die("Failed to show cursor");
	}
}

void set_window_title(const char *title)
{
	char buf[64] = "\0";
	if (
		sprintf(buf, "\x1b]0;%s\x7", title) < 0
		|| write(STDOUT_FILENO, buf, sizeof(buf)) == -1
	) {
		die("Failed to set window title");
	}
}

void get_window_size(size_t *x, size_t *y)
{
	struct winsize ws;
	if (
		ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1
		|| ws.ws_col == 0
	) {
		if (write(STDOUT_FILENO, "\x1b[999C\x1b[999B", 12) != 12) {
			die("Failed to get window size");
		}
		get_cursor_position(x, y);
		if (x != NULL) ++(*x);
		if (y != NULL) ++(*y);
	} else {
		if (x != NULL) *x = ws.ws_col;
		if (y != NULL) *y = ws.ws_row;
	}
}

void switch_to_raw_mode(void)
{
	struct termios raw = orig_termios;
	if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) {
		die("Failed to switch to raw mode");
	}
	raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
	raw.c_oflag &= ~(OPOST);
	raw.c_cflag |= (CS8);
	raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
	raw.c_cc[VMIN] = 0;
	raw.c_cc[VTIME] = 0;
	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
		die("Failed to switch to raw mode");
	}
}

void switch_to_cooked_mode(void)
{
	if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios) == -1)
	{
		die("Failed to switch to cooked mode");
	}
}

int get_input_or_timeout(struct timeval *tv)
{
	fd_set readfds;
	FD_ZERO(&readfds);
	FD_SET(STDIN_FILENO, &readfds);

	unsigned char c, buf[5] = { 0 };
	int status = select(STDIN_FILENO+1, &readfds, NULL, NULL, tv);
	if (status > 0 && FD_ISSET(STDIN_FILENO, &readfds) && get_char(&c) == 1) {
		if (c != ESC) return c;

		if (get_char(&buf[0]) == -1) return ESC;
		if (get_char(&buf[1]) == -1) return ESC;

		if (buf[0] == '[' && buf[1] == '1') {
			for (size_t i = 2; i < 5; ++i) {
				if (get_char(&buf[i]) == -1) return ESC;
			}
			if (memcmp(buf, "[1;2", 4) == 0) {
				switch (buf[4])
				{
				case 'A': return SHIFT_ARROW_UP;
				case 'B': return SHIFT_ARROW_DOWN;
				case 'C': return SHIFT_ARROW_RIGHT;
				case 'D': return SHIFT_ARROW_LEFT;
				}
			}
		} else if (buf[0] == '[') {
			switch (buf[1])
			{
			case 'A': return ARROW_UP;
			case 'B': return ARROW_DOWN;
			case 'C': return ARROW_RIGHT;
			case 'D': return ARROW_LEFT;
			}
		} else {
			return ESC;
		}
	}
	return -1;
}

int get_char(void *c)
{
	ssize_t nread = read(STDIN_FILENO, c, 1);
	if (nread == -1 && errno != EAGAIN) {
		die("Failed to get input");
	}
	return nread;
}

void get_cursor_position(size_t *x, size_t *y)
{
	if (write(STDOUT_FILENO, "\x1b[6n", 4) != 4) {
		die("Failed to get cursor position");
	}

	size_t i = 0;
	char buf[32];
	while (i < sizeof(buf) - 1) {
		if (read(STDIN_FILENO, &buf[i], 1) != 1) break;
		if (buf[i] == 'R') break;
		++i;
	}
	buf[i] = '\0';
	if (x != NULL) {
		if (sscanf(&buf[4], "%zu", x) != 1) {
			die("Failed to get cursor position");
		}
		--(*x);
	}
	if (y != NULL) {
		if (sscanf(&buf[2], "%zu", y) != 1) {
			die("Failed to get cursor position");
		}
		--(*y);
	}
}

void clear_screen(void)
{
	if (
		write(STDOUT_FILENO, "\x1b[2J", 4) != 4
		|| write(STDOUT_FILENO, "\x1b[H", 3) != 3
	) {
		die("Failed to clear screen");
	}
}

void init_sigaction(void)
{
	sa.sa_flags = SA_RESTART;
	sigfillset(&sa.sa_mask);
}

void create_signal_handler(int signal, void (*handler)(int))
{
	sa.sa_handler = handler;
	if (sigaction(signal, &sa, NULL) == -1) {
		die("Failed to create signal handler");
	}
}

void destroy_signal_handler(int signal)
{
	sa.sa_handler = SIG_DFL;
	if (sigaction(signal, &sa, NULL) == -1) {
		die("Failed to destroy signal handler");
	}
}
