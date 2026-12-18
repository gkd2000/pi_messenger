#include <ncurses.h>
#include <string.h>
#include <panel.h>

#define COLOR_GRAY 16
#define MY_GREEN 17

void DisplayText(char *str) {
  initscr(); // Initialize stuff, refresh standard screen
  if(has_colors())
  {
    start_color();
  }

  cbreak(); // Turn off buffering, retain function of control character sequences
  noecho(); // Do not echo the current character to screen
  keypad(stdscr, TRUE); // Enable number/arrow keys for stdscr
  // start_color();
  init_pair(1, MY_GREEN, COLOR_GRAY);
  init_color(COLOR_GRAY, 100, 100, 169);
  init_color(MY_GREEN, 0, 0xff, 0);

  int x = 0;
  int y = 0;
  getmaxyx(stdscr, y, x);
  printw("x is %d and y is %d. COLORS is %d\n", x, y, COLORS);

  // WINDOW *testWin = newwin(y, x, 0, 0);
  // if (!testWin) {
  //   printw("failed to make window\n");
  // }
  // else
  // {
  //   printw("window created\n");
  // }
  // wbkgd(testWin, COLOR_PAIR(1));
  // wrefresh(testWin);
  refresh(); // refresh before background means that vscode terminal displays correctly
  bkgd(COLOR_PAIR(1));
  refresh();
  attron(COLOR_PAIR(1));
  char *msg = "hello bonzo <3";
  int msgLen = strlen(msg);
  attron(A_BOLD);
  mvprintw(y / 2, (x - msgLen) / 2, "%s", msg);
  // printw("Try resizing your window(if possible) and then run this program again");
  attroff(COLOR_PAIR(1));
  attroff(A_BOLD);
  refresh();

  int ch;
  while((ch = getch()) != ' ') {;}

  // wborder(testWin, ' ', ' ', ' ',' ',' ',' ',' ',' ');
	/* The parameters taken are 
	 * 1. win: the window on which to operate
	 * 2. ls: character to be used for the left side of the window 
	 * 3. rs: character to be used for the right side of the window 
	 * 4. ts: character to be used for the top side of the window 
	 * 5. bs: character to be used for the bottom side of the window 
	 * 6. tl: character to be used for the top left corner of the window 
	 * 7. tr: character to be used for the top right corner of the window 
	 * 8. bl: character to be used for the bottom left corner of the window 
	 * 9. br: character to be used for the bottom right corner of the window
	 */
	// wrefresh(testWin);
	// delwin(testWin);

  endwin(); // shut it down
}