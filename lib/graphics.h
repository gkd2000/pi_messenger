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

/* Function signatures */
void Setup_Graphics(WINDOW **log_win, PANEL **log_panel);
void Start_Graphics(WINDOW *log_win, PANEL *log_panel);
void Cleanup_Graphics(WINDOW *log_win, WINDOW *ui_win, PANEL *log_panel,
                      PANEL *ui_panel);

#endif
