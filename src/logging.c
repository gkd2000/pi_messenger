#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <string.h>

extern unsigned char verbosity;

int logm(unsigned char level, char* log_format, ...) {
  if (level > verbosity) {
    return 0;
  }

  FILE *term_out = stderr; // where to output the error messages
  //FILE *file_out = NULL; // TODO: log file?
  
  va_list args;
  va_start(args, log_format); // get all the arguments in the ... fields

  char time_str[64] = "";
  char *level_str = "";

  // time formatting
  time_t now = time(NULL);
  if (now == (time_t)(-1)) {
    fprintf(stderr, "`time(NULL)` call failed.");
  }
  else {
    struct tm *local_time = gmtime(&now); // probably want UTC because the pis will be in different time zones
    strftime(time_str, sizeof(time_str), "%H:%M:%S (%Y-%m-%d)", local_time);
  }

  // level formatting
  switch (level) {
    case 0:
      level_str = "ERROR";
      break;
    case 1:
      level_str = "WARN";
      break;
    case 2:
      level_str = "INFO";
      term_out = stdout; // INFO level logs can be printed just through stdout
      break;
    default:
      fprintf(stderr, "Unknown warning level of %d when logging. Log was:\n", level);
      vfprintf(stderr, log_format, args);
      return -1;
  }

  // print the log
  fprintf(term_out, "[%s] %s\n", level_str, time_str);
  fprintf(term_out, "  ");
  vfprintf(term_out, log_format, args);
  fprintf(term_out, "\n\n");
  return 0;
}
