#include <ncurses.h>
#include <string.h>
#include <panel.h>

#define COLOR_GRAY 16
#define MY_GREEN 17

void DisplayText(char *str) {
  initscr();
    cbreak();
    noecho();
  keypad(stdscr, TRUE); // Enable number/arrow keys for stdscr

    // 1. Check and start color support
    if (!has_colors()) {
        endwin();
        printf("Terminal does not support colors.\n");
        return;
    }
    start_color();

    // 2. Define a color pair: (pair_id, foreground, background)
    init_pair(1, COLOR_WHITE, COLOR_BLUE);

    // 3. Create a new window: (height, width, start_y, start_x)
    WINDOW *win = newwin(10, 30, 5, 10);

    // 4. Apply the color pair to the entire window background
    wbkgd(win, COLOR_PAIR(1));

    // Add a border and text (they will inherit the window's colors)
    box(win, 0, 0);
    mvwprintw(win, 2, 2, "Custom colored window!");

    // Refresh stdscr first, then the custom window
    refresh();
    wrefresh(win);

    getch();
    delwin(win);
    endwin();
}