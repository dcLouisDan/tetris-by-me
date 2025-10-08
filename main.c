#include <ncurses.h>
#include <stdlib.h>
#include <unistd.h>

#define ROWS 21
#define COLS 12
#define TICK_LENGTH_MMS 50000
#define PADDING_X 3
#define PADDING_Y 2

typedef struct {
  int shape[4][4];
  int size;
} Piece;

int check_collision(int grid[ROWS][COLS], Piece piece, int x, int y) {
  for (int i = 0; i < piece.size; i++) {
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
        mvprintw(r+PADDING_Y, (c+PADDING_X) * 2, "X");
      } else {
        mvprintw(r+PADDING_Y, (c+PADDING_X) * 2, grid[r][c] ? "[]" : ".");
      }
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
  if (ch == 'e') {
    Piece tempPiece = *currentPiece;
    rotate_piece(&tempPiece);
    if (!check_collision(grid, tempPiece, *x, *y)) {
      *currentPiece = tempPiece;
    }
  } else if (ch == 'a') {
    int tempX = *x - 1;
    if (!check_collision(grid, *currentPiece, tempX, *y)) {
      *x = tempX;
    }
  } else if (ch == 'd') {
    int tempX = *x + 1;
    if (!check_collision(grid, *currentPiece, tempX, *y)) {
      *x = tempX;
    }
  } else if (ch == 's') {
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

int randInt(int min, int max) { return min + (rand() % (max - min + 1)); }

int main() {
  initscr();             // Start ncurses mode
  noecho();              // Don't echo key presses
  curs_set(FALSE);       // Hide cursor
  nodelay(stdscr, TRUE); // Make getch() non-blocking
  keypad(stdscr, TRUE);  // Enable arrow keys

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
  int x = 1 + PADDING_X;
  int y = PADDING_Y;
  int ch;
  int speed = 20;
  int tickCounter = 0;
  int pieceCounter = 0;

  int pieceIndex = randInt(0, 6);
  Piece currentPiece = Pieces[pieceIndex];
  clear_grid(savedGrid);
  int gameOn = 1;

  while (gameOn) {
    ch = getch(); // check for key press(returns -1 if none)
    copy_grid(grid, savedGrid);
    if (ch == 'q')
      break;

    tickCounter++;

    if (check_collision(grid, currentPiece, x, y + 1)) {
      draw_piece(grid, &x, &y, currentPiece);
      copy_grid(savedGrid, grid);
      tickCounter = 0;
      pieceCounter++;
      x = 1 + PADDING_X;
      y = PADDING_Y;
      pieceIndex = randInt(0, 6);
      currentPiece = Pieces[pieceIndex];

      continue;
    }

    if (tickCounter == speed) {
      tickCounter = 0;
      y++;
    }

    handle_movement(grid, &x, &y, ch, &currentPiece);
    draw_piece(grid, &x, &y, currentPiece);

    clear();
    draw_grid(grid);
    mvprintw(ROWS + 4, PADDING_X + 4, "x: %d, y: %d", x, y);
    refresh();
    usleep(TICK_LENGTH_MMS);
  }

  endwin();

  return 0;
}
