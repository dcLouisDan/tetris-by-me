#include <locale.h>
#include <ncursesw/ncurses.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define ROWS 21
#define COLS 12
#define TICK_LENGTH_MMS 50000
#define PADDING_X 3
#define PADDING_Y 2
#define MIN_PIECE_INDEX 0
#define MAX_PIECE_INDEX 6

#define PIECE_BASE_SCORE 25
#define CLEAR_BASE_SCORE 100

typedef struct {
  int shape[4][4];
  int size;
} Piece;

typedef enum {
  STATE_MENU,
  STATE_PLAYING,
  STATE_GAMEOVER,
  STATE_EXIT
} GameState;

int check_collision(int grid[ROWS][COLS], Piece piece, int x, int y) {
  for (int i = 1; i < piece.size; i++) {
    for (int j = 0; j < piece.size; j++) {
      if (piece.shape[i][j]) {
        int gy = y + i;
        int gx = x + j;
        if (grid[gy][gx] != 0) {
          return 1;
        }
      }
    }
  }

  return 0;
}

void draw_grid(int grid[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      if (c == 0 || c == (COLS - 1) || r == (ROWS - 1)) {
        attron(COLOR_PAIR(5));
      } else if (grid[r][c] == 0) {
        attron(COLOR_PAIR(4));
      } else if (grid[r][c] == 9) {
        attron(COLOR_PAIR(9));
      } else {
        attron(COLOR_PAIR(2));
      }

      int isEven = (r + c) % 2;
      mvprintw(r + PADDING_Y, (c + PADDING_X) * 2, isEven ? "██" : "▒▒");
      attroff(COLOR_PAIR(2));
    }
  }
}

void clear_grid(int grid[ROWS][COLS]) {
  for (int r = 0; r < ROWS; r++) {
    for (int c = 0; c < COLS; c++) {
      if (c == 0 || c == (COLS - 1) || r == (ROWS - 1)) {
        grid[r][c] = 1;
      } else {
        grid[r][c] = 0;
      }
    }
  }
}

void rotate_piece(Piece *p) {
  int tmp[4][4];
  for (int i = 0; i < p->size; i++)
    for (int j = 0; j < p->size; j++)
      tmp[j][p->size - 1 - i] = p->shape[i][j];

  for (int i = 0; i < p->size; i++)
    for (int j = 0; j < p->size; j++)
      p->shape[i][j] = tmp[i][j];
}

void handle_movement(int grid[ROWS][COLS], int *x, int *y, int ch,
                     Piece *currentPiece) {
  if (ch == 'e' || ch == KEY_UP) {
    Piece tempPiece = *currentPiece;
    rotate_piece(&tempPiece);
    if (!check_collision(grid, tempPiece, *x, *y)) {
      *currentPiece = tempPiece;
    }
  } else if (ch == 'a' || ch == KEY_LEFT) {
    int tempX = *x - 1;
    if (!check_collision(grid, *currentPiece, tempX, *y)) {
      *x = tempX;
    }
  } else if (ch == 'd' || ch == KEY_RIGHT) {
    int tempX = *x + 1;
    if (!check_collision(grid, *currentPiece, tempX, *y)) {
      *x = tempX;
    }
  } else if (ch == 's' || ch == KEY_DOWN) {
    int tempY = *y + 1;
    if (!check_collision(grid, *currentPiece, *x, tempY)) {
      *y = tempY;
    }
  } else if (ch == ' ') {
    int tempY = *y;
    while (!check_collision(grid, *currentPiece, *x, tempY + 1)) {
      tempY++;
    }
    *y = tempY;
  }
}

void draw_piece(int grid[ROWS][COLS], int *x, int *y, Piece piece) {
  for (int i = 0; i < piece.size; i++) {
    for (int j = 0; j < piece.size; j++) {
      if (piece.shape[i][j]) {
        int gy = *y + i;
        int gx = *x + j;
        if (gy >= 0 && gy < ROWS && gx >= 0 && gx < COLS) {
          grid[gy][gx] = 1;
        }
      }
    }
  }
}

void copy_grid(int oldGrid[ROWS][COLS], int newGrid[ROWS][COLS]) {
  for (int i = 0; i < ROWS; i++)
    for (int j = 0; j < COLS; j++)
      if (j == 0 || j == (COLS - 1) || i == (ROWS - 1)) {
        oldGrid[i][j] = 1;
      } else {
        oldGrid[i][j] = newGrid[i][j];
      }
}

int rand_int(int min, int max) { return min + (rand() % (max - min + 1)); }

int is_row_line(int row[COLS]) {
  for (int i = 1; i < COLS - 1; i++)
    if (row[i] == 0)
      return 0;
  return 1;
}

void clear_lines(int grid[ROWS][COLS], int *score) {
  int lineToClear[4];
  int lineCount = 0;

  for (int r = 0; r < ROWS - 1; r++) {
    if (is_row_line(grid[r])) {
      lineToClear[lineCount++] = r;
    }
  }

  if (lineCount == 0)
    return;

  for (int i = 0; i < lineCount; i++) {
    int rowY = lineToClear[i];
    for (int c = 1; c < COLS - 1; c++) {
      grid[rowY][c] = 9;
    }
  }

  draw_grid(grid);
  refresh();
  napms(150);

  int cleared;
  int totalClearScore = 0;
  int multiplier = 1;
  do {
    cleared = 0;
    for (int i = ROWS - 1; i >= 0; i--) {
      if (grid[i][1] != 9)
        continue;
      for (int r = i; r > 0; r--)
        memmove(grid[r], grid[r - 1], COLS * sizeof(int));

      for (int c = 1; c < COLS - 1; c++)
        grid[0][c] = 0;

      totalClearScore += multiplier * CLEAR_BASE_SCORE;

      cleared = 1;
      break;
    }
  } while (cleared);

  *score += totalClearScore;
}

int check_gameover(int grid[ROWS][COLS]) {
  for(int c = 1; c < COLS - 1;c++)
    if (grid[0][c] == 1) return 1;

  return 0;
}


GameState handle_playing(int *score) {
  const Piece Pieces[] = {
      {{{1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}}, 4},
      {{{1, 1}, {1, 1}}, 2},
      {{
           {1, 0, 0},
           {1, 1, 0},
           {1, 0, 0},
       },
       3},
      {{
           {1, 0, 0},
           {1, 0, 0},
           {1, 1, 0},
       },
       3},
      {{
           {1, 1, 0},
           {1, 0, 0},
           {1, 0, 0},
       },
       3},
      {{
           {0, 1, 0},
           {1, 1, 0},
           {1, 0, 0},
       },
       3},
      {{
           {1, 0, 0},
           {1, 1, 0},
           {0, 1, 0},
       },
       3}};

  int grid[ROWS][COLS];
  int savedGrid[ROWS][COLS];
  int x = 4;
  int y = 0;
  int ch;
  int speed = 20;
  int tickCounter = 0;
  int pieceCounter = 0;

  int pieceIndex = rand_int(MIN_PIECE_INDEX, MAX_PIECE_INDEX);
  Piece currentPiece = Pieces[pieceIndex];
  clear_grid(savedGrid);
  int gameOn = 1;
  int collided = 0;
  int inCollision = 0;
  *score = 0;

  while (gameOn) {
    ch = getch(); // check for key press(returns -1 if none)
    if (ch == 'r') {
      clear_grid(savedGrid);
      x = 4;
      y = 0;
      *score = 0;
      pieceIndex = rand_int(MIN_PIECE_INDEX, MAX_PIECE_INDEX);
      currentPiece = Pieces[pieceIndex];
    }
    copy_grid(grid, savedGrid);
    if (ch == 'q')
      break;

    tickCounter++;

    if (check_gameover(grid)) return STATE_GAMEOVER;

    if (collided) {
      inCollision++;
    }

    if (check_collision(grid, currentPiece, x, y + 1)) {
      collided = 1;
    }

    if (collided &&  inCollision > 10) {
      draw_piece(grid, &x, &y, currentPiece);
      clear_lines(grid, score);
      copy_grid(savedGrid, grid);
      tickCounter = 0;
      pieceCounter++;
      *score += PIECE_BASE_SCORE;

      if (pieceCounter % 10 == 0 && speed > 0) {
        speed--;
      }

      x = 4;
      y = 0;
      pieceIndex = rand_int(MIN_PIECE_INDEX, MAX_PIECE_INDEX);
      currentPiece = Pieces[pieceIndex];
      inCollision = 0;
      collided = 0;
      continue;
    }

    if (tickCounter == speed && !collided) {
      tickCounter = 0;
      y++;
    }

    handle_movement(grid, &x, &y, ch, &currentPiece);
    draw_piece(grid, &x, &y, currentPiece);

    erase();
    draw_grid(grid);
    mvprintw(8, (COLS + PADDING_X*2)*2, "SCORE: %d", *score);
    mvprintw(ROWS + 4, PADDING_X + 4, "x: %d, y: %d, speed: %d", x, y, speed);
    refresh();
    usleep(TICK_LENGTH_MMS);
  }


  return STATE_EXIT;
}

GameState handle_menu() {
  clear();

  mvprintw(8, 20, "WELCOME TO TETRIS!");
  mvprintw(16, 20, "[Enter] START GAME");
  mvprintw(24, 20, "[q] QUIT");

  refresh();

  int ch;
  while(1) {
    ch = getch();

    switch(ch) {
      case '\n':
        return STATE_PLAYING;
      case 'q':
        return STATE_EXIT;
    }

    usleep(TICK_LENGTH_MMS);
  }
  
}

GameState handle_gameover(int *score) {
  clear();

  mvprintw(8, 20, "GAME OVER");
  mvprintw(10, 20, "Final Score: %d",*score);
  mvprintw(16, 20, "[r] REPLAY");
  mvprintw(24, 20, "[q] QUIT");

  refresh();

  int ch;
  while(1) {
    ch = getch();

    switch(ch) {
      case 'r':
        return STATE_PLAYING;
      case 'q':
        return STATE_EXIT;
    }

    usleep(TICK_LENGTH_MMS);
  }
  
}
int main() {
  setlocale(LC_ALL, ""); // Use the terminal’s locale
  initscr(); // Start ncurses mode
  start_color();
  use_default_colors();
  init_pair(1, COLOR_RED, -1);
  init_pair(2, COLOR_GREEN, -1);
  init_pair(3, COLOR_BLUE, -1);
  init_pair(4, COLOR_BLACK, -1);
  init_pair(5, COLOR_CYAN, -1);
  init_pair(6, COLOR_MAGENTA, -1);
  init_pair(9, COLOR_WHITE, COLOR_RED); // highlight effect
  noecho();                             // Don't echo key presses
  curs_set(FALSE);                      // Hide cursor
  nodelay(stdscr, TRUE);                // Make getch() non-blocking
  keypad(stdscr, TRUE);                 // Enable arrow keys

  GameState currentState = STATE_MENU;
  int score = 0;

  while (currentState != STATE_EXIT) {
    switch(currentState) {
      case STATE_MENU:
        currentState = handle_menu();
        break;
      case STATE_PLAYING:
        currentState = handle_playing(&score);
        break;
      case STATE_GAMEOVER:
        currentState = handle_gameover(&score);
        break;
      case STATE_EXIT:
        break;
    }
  }

  endwin();

  return 0;
}

