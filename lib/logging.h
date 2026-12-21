#ifndef LOGGING_H
#define LOGGING_H

#include <ncurses.h>

#define ALWAYS 0
#define ERROR 1
#define WARN 2
#define INFO 3

#define LOG_SCROLLBACK 30

int get_lines_printed();
void init_log_win(WINDOW *w);
void change_log_win(WINDOW *w);
void logft(unsigned char level, char *log_format, ...);
void logperrf(char *log_format, ...);

#endif
