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

void Start_Graphics(WINDOW *log_win, PANEL *log_panel);

#endif
