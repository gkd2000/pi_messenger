#ifndef LOGGING_H
#define LOGGING_H

#define ALWAYS 0
#define ERROR 1
#define WARN 2
#define INFO 3

void logft(unsigned char level, char *log_format, ...);
void logperrf(char *log_format, ...);

#endif
