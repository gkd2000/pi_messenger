#include <ncurses.h>
#include <panel.h>

void DisplayText(char *str) {
  initscr(); // Initialize stuff, refresh standard screen
  if(has_colors())
  {
    start_color();
  }

  cbreak(); // Turn off buffering, retain function of control character sequences
  noecho(); // Do not echo the current character to screen
  keypad(stdscr, TRUE); // Enable number/arrow keys for stdscr
  start_color();
  init_pair(1, COLOR_BLUE, COLOR_RED);

  // WINDOW *testWin = newwin(50, 50, 0, 0);
  // wbkgd(testWin, COLOR_PAIR(1));
  attron(COLOR_PAIR(1));
  printw("Try resizing your window(if possible) and then run this program again");
  attroff(COLOR_PAIR(1));
  refresh();

  int ch;
  while((ch = getch()) != ' ') {;}

  endwin(); // shut it down
}