/*
 * Header file for graphics library.
 */

// Protect against double-includes.
#ifndef GRAPHICS_H
#define GRAPHICS_H
#include <panel.h>

#define KEY_ESC 27

#define NEW_USER_INPUT 1
#define NO_USER_INPUT  0
#define MAX_MESSAGE_LENGTH 1024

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

void Setup_Graphics(LOGWINDOW *log);
void Start_Graphics(LOGWINDOW *log);
void Cleanup_Graphics(WINDOW *ui_win, PANEL *ui_panel, LOGWINDOW *log);

#endif
