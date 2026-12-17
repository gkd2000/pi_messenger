#ifndef LOGGING_H
#define LOGGING_H

#define ERROR 0
#define WARN 1
#define INFO 2

int logft(unsigned char level, char *log_format, ...);
int logperrf(char *log_format, ...);

#endif
