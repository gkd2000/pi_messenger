/* Header file for graphics functions */
#ifndef GRAPHICS_H
#define GRAPHICS_H

/* Include libraries */
#include <common.h>
#include <panel.h>

/* Macro definitions */
#define KEY_ESC 27
#define NEW_USER_INPUT 1
#define NO_USER_INPUT  0
#define RAND_PAIR_ID 8 // Should always be the last color pair
#define RAND_FOREGROUND_COLOR_ID 18
#define RAND_BACKGROUND_COLOR_ID 19
#define USAGE_LINES 4

/* Structure definitions */
typedef struct {
  WINDOW *frame;
  PANEL *pan;
  WINDOW *pad;
  int log_lines; // has the same meaning as pad_h would, the height of the actual pad
  int pad_w;
  int log_h; // the height of the bad inside of the frame window
  int frame_h;
  int frame_w;
} LOGWINDOW;

typedef struct {
  PANEL *ui_panel;
  LOGWINDOW *log;
} DSP_MSG_ARGS;

/* Function signatures */
void Setup_Graphics(LOGWINDOW *log);
void Start_Graphics(LOGWINDOW *log);
void Cleanup_Graphics(WINDOW *ui_win, PANEL *ui_panel, LOGWINDOW *log);

#endif
