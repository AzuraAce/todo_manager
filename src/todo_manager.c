#include <ncurses.h>

#define MAX_TASKS 256
#define MAX_TITLE 256
#define DATA_PATH "./data"

struct Task {
  char title[MAX_TITLE];
};

int main(void)
{
  WINDOW *title_win, *menu_win, *input_win;
  int key = 0, row, col, highlight = 0;
  size_t tasks_count = 0;
  struct Task tasks[MAX_TASKS];

  /* deserialize tasks */
  FILE *fd = fopen(DATA_PATH, "r");
  if (fd != NULL) {
    fread(&tasks_count, sizeof(size_t), 1, fd);
    fread(tasks, sizeof(struct Task), tasks_count, fd);
    fclose(fd);
  }

  initscr(); /* init ncurses window */
  cbreak(); /* disable line buffering, but keep terminal singal processing */
  noecho();
  curs_set(0);
  getmaxyx(stdscr, row, col);

  /*          newwin(height, width, y, x) */
  title_win = newwin(1, col, 0, 0);
  menu_win = newwin(row - 3, col, 1, 0);
  input_win = newwin(2, col, row-2, 0);

  /* print title to ncurses window */
  mvwprintw(title_win, 0, 0, "TODO Manager");
  wrefresh(title_win);

  keypad(menu_win, TRUE); /* enable arrow keys in menu_win */
  nodelay(menu_win, TRUE); /* do not block rendering with wgetch() */

  while ((key = wgetch(menu_win)) != 'q') {
    switch (key) {
    case 'n': /* new task */
      werase(input_win);

      mvwprintw(input_win, 0, 0, "Enter Task Title: ");
      wmove(input_win, 1, 0); /* move cursor to input window */
      wrefresh(input_win);

      echo();
      curs_set(1);
      wgetnstr(input_win, tasks[tasks_count++].title, 255);
      curs_set(0);
      noecho();

      highlight = tasks_count-1;
      break;

    case 'd': /* delete task */
      for (size_t i = highlight; i < tasks_count; ++i) {
        tasks[i] = tasks[i+1];
      }
      tasks_count--;
      highlight--;
      break;

    case 'u': /* update task */
      werase(input_win);

      mvwprintw(input_win, 0, 0, "Enter New Task Title: ");
      wrefresh(input_win);

      echo();
      curs_set(1);
      wgetnstr(input_win, tasks[highlight].title, 255);
      curs_set(0);
      noecho();
      break;

    case KEY_UP:
      if (highlight == 0) {
        highlight = tasks_count-1;
      } else
      highlight--;
      break;

    case KEY_DOWN:
      if (highlight == tasks_count-1) {
        highlight = 0;
      } else
      highlight++;
      break;

    default:
      break;
    }

    werase(menu_win);
    box(menu_win, 0, 0);
    for (size_t i = 0; i < tasks_count; ++i) {
      if (i == highlight) {
        wattron(menu_win, A_REVERSE); /* highlight current text */
      }
      mvwprintw(menu_win, 1+i, 1, "%s",  tasks[i].title);
      wattroff(menu_win, A_REVERSE); /* end highlight */
    }

    werase(input_win);
    mvwprintw(input_win, 0, 0,
              "Tasks: %zu/%d | n: new | d: delete | u: update | Up/Down: select | q: quit",
              MAX_TASKS-1, tasks_count);

    wrefresh(title_win);
    wrefresh(menu_win);
    wrefresh(input_win);
  }

  /* serialize tasks */
  if (tasks_count > 0) {
    fd = fopen(DATA_PATH, "w+");
    fwrite(&tasks_count, sizeof(size_t), 1, fd);
    fwrite(tasks, sizeof(struct Task), tasks_count, fd);
    fclose(fd);
  }

  nocbreak();
  curs_set(1);
  delwin(title_win);
  delwin(menu_win);
  delwin(input_win);

  endwin();

  return 0;
}
