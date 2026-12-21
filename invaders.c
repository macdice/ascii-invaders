/**
 * ascii invaders - A curses clone of the classic video game Space Invaders
 * (c) 2001 Thomas Munro
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307 USA
 *
 * https://github.com/macdice/ascii-invaders
 * Thomas Munro <thomas.munro@gmail.com>
 *
 * $Id: invaders.c,v 1.20 2002/07/21 21:52:13 munro Exp $
 */

#include "invaders.h"

// Ask for the wide-character curses API (ncursesw), needed to draw the
// Unicode shelters one screen column at a time.
#define _XOPEN_SOURCE_EXTENDED 1
#define NCURSES_WIDECHAR 1
#include <curses.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

static const Sprite sprites[][2][2] = {
  [ALIEN30] = {
    [ASCII] = {
      {
        {
          " {@@} ",
          " /\"\"\\ ",
          "      "
        }
      },
      {
        {
          " {@@} ",
          "  \\/  ",
          "      "
        }
      }
    },
    [UNICODE] = {
      {
        {
          "⢀⡴⣿⢦⡀ ",
          "⢈⢝⠭⡫⡁ ",
          "      "
        }
      },
      {
        {
          "⢀⡴⣿⢦⡀ ",
          "⠨⡋⠛⢙⠅ ",
          "      "
        }
      }
    }
  },
  [ALIEN20] = {
    [ASCII] = {
      {
        {
          " dOOb ",
          " ^/\\^ ",
          "      "
        }
      },
      {
        {
          " dOOb ",
          " ~||~ ",
          "      "
        }
      }
    },
    [UNICODE] = {
      {
        {
          "⢀⡵⣤⡴⣅ ",
          "⠸⠹⡛⡻⠹ ",
          "      "
        }
      },
      {
        {
          "⢰⡱⣤⡴⣱ ",
          " ⡻⠛⠻⡃ ",
          "      "
        }
      }
    },
  },
  [ALIEN10] = {
    [ASCII] = {
      {
        {
          " /MM\\ ",
          " |~~| ",
          "      "
        }
      },
      {
        {
          " /MM\\ ",
          " \\~~/ ",
          "       "
        }
      }
    },
    [UNICODE] = {
      {
        {
          "⢠⡶⢿⡿⢶⡄",
          "⠨⣟⠫⠝⣻⠅",
          "      "
        }
      },
      {
        {
          "⢠⡶⢿⡿⢶⡄",
          "⢈⡽⠫⠝⢯⡁",
          "      "
        }
      }
    }
  },
  [MA] = {
    [ASCII] = {
      {
        {
          "_/MMM\\_",
          "qWAVAWp"
        }
      }
    },
    [UNICODE] = {
      {
        {
          "⢀⡴⣾⢿⡿⣷⢦⡀",
          "⠉⠻⠋⠙⠋⠙⠟⠉"
        }
      }
    }
  },
  [GUNNER] = {
    [ASCII] = {
      {
        {
          "  mAm  ",
          " MAZAM "
        }
      }
    },
    [UNICODE] = {
      {
        {
          " ⢀⣀⣾⣷⣀⡀ ",
          " ⣿⣿⣿⣿⣿⣿ "
        }
      }
    }
  },
  [GUNNER_EXPLODE] = {
    [ASCII] = {
      {
        {
          " ,' %  ",
          " ;&+,! "
        }
      },
      {
        {
          " -,+$! ",
          " +  ^~ "
        }
      }
    },
    [UNICODE] = {
      {
        {
          " ⠄⡂⣄⠄⡂⡠ ",
          " ⣪⣾⣿⣾⣷⣜ "
        }
      },
      {
        {
          " ⡐⣈⢄⠢⠡⢐ ",
          " ⣢⣷⣷⣿⣮⣲ "
        }
      }
    }
  },
  [ALIEN_EXPLODE] = {
    [ASCII] = {
      {
        {
          " \\||/ ",
          " /||\\ ",
          "       "
        }
      }
    },
    [UNICODE] = {
      {
        {
          "⣑⠄⠘⠃⠠⣊",
          "⠔⠁⠰⠆⠈⠢",
          "      "
        }
      }
    }
  },
  [SHELTER] = {
    [ASCII] = {
      {
        {
          "/MMMMM\\",
          "MMMMMMM",
          "MMM MMM"
        }
      }
    },
    [UNICODE] = {
      {
        {
          "⣠⣾⣿⣿⣿⣷⣄",
          "⣿⣿⣿⣿⣿⣿⣿",
          "⣿⣿⠁ ⠈⣿⣿"
        }
      }
    }
  }
};

static const char *const alienBlank =  "      ";

static const char *const bombAnim =   "\\|/-";

// All mutable game state.  One instance lives on the stack of main and
// a pointer to it is passed to every function that needs it.

typedef struct Game {
    int score;
    int lives;
    int state;
    int screenCols;         // screen columns
    int screenRows;         // screen rows
    int timer;              // timer used to switch between game states
} Game;

typedef struct Aliens {
    int rows, cols;         // how many rows and columns of aliens are there?
    int x, y;               // alien position
    int *table;             // the table of aliens
    // which rows and columns have been cleared?
    int emptyLeft, emptyRight, emptyTop, emptyBottom;
    int direction;
    int paintRow;           // cursor for repainting row by row
    int paintWait;          // counter for repainting row by row
    int sideAnim;           // staggered sideways movement
    int count;              // how many aliens are left?
    int anim;               // used for wiggling
    struct Bomb *headBomb;  // linked list of bombs
} Aliens;

typedef struct Gun {
    int x;                  // x position
    int move;               // buffered moves
    int explodeTimer;       // timer used when gunner explodes
    struct {
        int x;              // x position
        int y;              // y position
    } missile;
    wchar_t *shields;       // shield table, one character per screen cell
} Gun;

typedef struct Ma {
    int x;                  // x position
    int pointsTimer;        // how long to leave the points on the screen
} Ma;

typedef struct GameState {
    int ctype;              // ASCII or UNICODE sprites
    Game game;
    Aliens aliens;
    Gun gun;
    Ma ma;
} GameState;


void paintShelters(GameState *gs);
void resetAliens(GameState *gs);
void resetShields(GameState *gs);
void initGame(GameState *gs);
void cleanUp(GameState *gs);
void tick(GameState *gs);
void handleKey(GameState *gs, int key);
static long long nowMicros(void);
void paintAlienRow(GameState *gs, int row, int clean);
void paintGunner(GameState *gs);
void paintIntro(GameState *gs);
void paintExplodingAlien(GameState *gs, int y, int x);
void removeAlien(GameState *gs, int y, int x);
void paintScore(GameState *gs);
void trimAliens(GameState *gs);
void addBomb(GameState *gs, int x, int y);
int removeBomb(GameState *gs, struct Bomb *b);
void freeBombs(GameState *gs);
void moveAliensDown(GameState *gs);

int main(int argc, char **argv) {
    GameState state = { .ctype = ASCII };
    GameState *gs = &state;

    if (argc > 1 && strcmp(argv[1], "--unicode") == 0) {
	setlocale(LC_CTYPE, "");
	gs->ctype = UNICODE;
    }

    // set up curses library
    initscr();
    cbreak();
    noecho();
#ifdef USE_COLORS
    curs_set(0); // hide cursor
#endif
    initscr();
    cbreak();
    noecho();
#ifdef USE_KEYS
    keypad(stdscr, TRUE);
#endif
#ifdef USE_COLORS
    if (has_colors()) {
        start_color();
        init_pair(0, COLOR_BLACK, COLOR_BLACK);
        init_pair(1, COLOR_GREEN, COLOR_BLACK);
        init_pair(2, COLOR_RED, COLOR_BLACK);
        init_pair(3, COLOR_CYAN, COLOR_BLACK);
        init_pair(4, COLOR_WHITE, COLOR_BLACK);
        init_pair(5, COLOR_MAGENTA, COLOR_BLACK);
        init_pair(6, COLOR_BLUE, COLOR_BLACK);
        init_pair(7, COLOR_YELLOW, COLOR_BLACK);
    }
#endif
    gs->game.screenCols = COLS;


    initGame(gs);
    paintIntro(gs);
    gs->game.state = STATE_INTRO;

    // Main loop.  Everything runs in this one thread: we wait for a key
    // with a timeout that expires when the next frame is due, so no signal
    // handlers are needed to drive the gs->game.
    const long long frameMicros = 1000000 / FPS;
    long long nextFrame = nowMicros() + frameMicros;

    for (;;) {
        long long now = nowMicros();

        if (now >= nextFrame) {
            tick(gs);
            nextFrame += frameMicros;
            // If we fell far behind (e.g. the process was suspended with
            // ^Z), don't try to catch up with a burst of frames.
            if (now >= nextFrame)
                nextFrame = now + frameMicros;
            continue;
        }

        // Sleep until a key arrives or the next frame is due.
        timeout((int) ((nextFrame - now + 999) / 1000));
        handleKey(gs, getch());
    }

    return 0;   // not reached
}

/**
 * Monotonic clock in microseconds, immune to wall-clock adjustments.
 */
static long long nowMicros(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long) ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

/**
 * Handle one key press (or ERR if getch timed out).
 */
void handleKey(GameState *gs, int key) {
    switch (key) {
        case 'q':
                cleanUp(gs);
                break;
        case 'j':
#ifdef USE_KEYS
        case KEY_LEFT:
#endif
                gs->gun.move = -2;
                break;
        case 'k':
#ifdef USE_KEYS
        case KEY_RIGHT:
#endif
                gs->gun.move = 2;
                break;
        case ' ':
                if (gs->game.state == STATE_INTRO) {
                    gs->game.lives = 3;
                    gs->game.score = 0;
                    gs->game.state = STATE_PLAY;
                    resetShields(gs);

                    resetAliens(gs);
                    gs->game.timer = 0;
                    clear();
                    paintShelters(gs);
                } else if (gs->game.state == STATE_PLAY
                        && gs->game.timer > GUNNER_ENTRANCE 
                        && gs->gun.missile.y == 0) {
                    gs->gun.missile.x = gs->gun.x;
                    gs->gun.missile.y = LINES - GUNNER_HEIGHT - 1;
                }
                break;
    }
}

void paintShelters(GameState *gs) {
    int n, y;

#ifdef USE_COLORS
    if (has_colors()) attron(COLOR_PAIR(1));
#endif
    n = 0;
    for (y = 0; y < SHELTER_HEIGHT; y++) {
        move(LINES - 1 - SHELTER_HEIGHT - GUNNER_HEIGHT + y, 0);
        addnwstr(&gs->gun.shields[n], gs->game.screenCols);
        n += gs->game.screenCols;
    }
    refresh();
}

/**
 * Advance the game by one frame.  This is the logic that moves all the
 * sprites around the screen.
 */
void tick(GameState *gs) {
    int x;
    struct Bomb *b;

    // check which state the game is in
    if (gs->game.state == STATE_INTRO) {
        // intro anim
        return;
    } else if (gs->game.state == STATE_WAIT) {
        if (gs->game.timer++ == 10) {
            gs->game.state = STATE_PLAY;
            paintScore(gs);
        }
        return;
    } else if (gs->game.state == STATE_GAMEOVER) {
        if (gs->game.timer++ == 40) {
            gs->game.state = STATE_INTRO;
            paintIntro(gs);
            refresh();
        }
        // game over anim
        return;
    } else if (gs->game.state == STATE_EXPLODE) {
        // explode anim
        if (gs->gun.explodeTimer++ % 4 == 0) {
            paintGunner(gs);
        }
        if (gs->gun.explodeTimer == 40) {
            if (gs->game.lives-- == 0) {
                // game over
                gs->game.state = STATE_GAMEOVER;
                gs->game.timer = 0;
                mvprintw(LINES / 2, (COLS / 2) - 5, "GAME OVER");
                refresh();
                return;
            } else {
                // start next life
                // if the aliens have reached the shields
                // then move them back up to the top of the screen
                int lastLine = gs->aliens.y + (ALIEN_HEIGHT * gs->aliens.emptyBottom) - 1;
                int shieldTop = LINES - GUNNER_HEIGHT - SHELTER_HEIGHT - 1;
                if (lastLine >= shieldTop) gs->aliens.y = 0;

                gs->game.timer = 0;
                gs->game.state = STATE_WAIT;
                gs->ma.x = 0;   // just in case she was there at the time
                freeBombs(gs);    // get rid of any bombs
                clear();
                paintShelters(gs);
                refresh();
                gs->aliens.paintRow = gs->aliens.rows;
                return;
            }
        }
    }

    // otherwise handle game play...
    gs->game.timer++;
   
    if (gs->game.timer == GUNNER_ENTRANCE && gs->game.state == STATE_PLAY) {
        paintGunner(gs);
    }

    // decide if it's time to send on ma
    if (gs->game.timer % MA_ENTRANCE == MA_ENTRANCE - 1 && gs->aliens.y > 5) {
        gs->ma.x = COLS - ALIEN_WIDTH - 1;
    }

    // if ma is currently on, display
    if (gs->ma.x > 0) {
        int i;
        
#ifdef USE_COLORS
        if (has_colors()) attron(COLOR_PAIR(2));
#endif
        if (gs->ma.pointsTimer != 0) {
            // ma has been shot and is now just showing points
            if (gs->ma.pointsTimer++ == 20) {
                mvprintw(2, gs->ma.x, "%s", alienBlank);
                gs->ma.pointsTimer = 0;
                gs->ma.x = 0;
            }
        } else {
            // ma is grooving across the top of the screen
            gs->ma.x--;
            for (i = 0; i < MA_HEIGHT; i++)
                mvprintw(2 + i, gs->ma.x, "%s ", sprites[MA][gs->ctype][0].lines[i]);
            refresh();
            // if we have reach the edge then remove ma
            if (gs->ma.x == 0) {
                for (i = 0; i < MA_HEIGHT; i++)
                    mvprintw(2 + i, gs->ma.x, "%s ", alienBlank);
            }
        }
    }

    // drop bombs
    if (gs->game.timer > GUNNER_ENTRANCE) {
        for (x = gs->aliens.emptyLeft; x < gs->aliens.emptyRight; x++) {
            int y;
            // find the first alien from the bottom
            for (y = gs->aliens.emptyBottom - 1; y >= 0; y--) {
                if (gs->aliens.table[(gs->aliens.cols * y) + x] > ALIEN_EMPTY) {
                    if (1 == (int) (50.0 * rand() / (RAND_MAX + 1.0))) {
                        addBomb(gs, gs->aliens.x + (x * ALIEN_WIDTH) + (ALIEN_WIDTH / 2), 
                            gs->aliens.y + (y * ALIEN_HEIGHT) + ALIEN_HEIGHT - 1);
                    }
                    break;
                }
            }
        }
    }

    // handle gunner movements
    if (gs->game.state == STATE_PLAY && gs->game.timer > GUNNER_ENTRANCE) {
        if (gs->gun.move < 0 && gs->gun.x > GUNNER_WIDTH / 2) {
            gs->gun.move++;
            gs->gun.x--;
            paintGunner(gs);
            refresh();
        }
        if (gs->gun.move > 0 && gs->gun.x < COLS - (GUNNER_WIDTH / 2)) {
            gs->gun.move--;
            gs->gun.x++;
            paintGunner(gs);
            refresh();
        }
    }

    // handle alien movements
    if (--gs->aliens.paintWait <= 0) {
        // time to repaint one row of aliens (speeds up as you shoot aliens)
        gs->aliens.paintWait = (int) ((double) PAINT_WAIT * ((double) gs->aliens.count 
            / (double) (gs->aliens.cols * gs->aliens.rows)));;
        gs->aliens.paintRow--;
        paintAlienRow(gs, gs->aliens.paintRow, 0);
        refresh();
        if (gs->aliens.paintRow <= gs->aliens.emptyTop) {
            // time to move the block of aliens
            gs->aliens.paintRow = gs->aliens.emptyBottom;               // reset counter
            gs->aliens.anim = (gs->aliens.anim ? 0 : 1);    // wiggle
            if (gs->aliens.direction == -1) {
                if (--gs->aliens.x + (gs->aliens.emptyLeft * ALIEN_WIDTH) == 0) {
                    // change direction, clear top line, shuffle down
                    gs->aliens.direction = 1;
                    move(gs->aliens.y, 0);
                    clrtoeol();
                    moveAliensDown(gs);
                }
            } else if (gs->aliens.direction == 1) {
                if (++gs->aliens.x + (gs->aliens.emptyRight * ALIEN_WIDTH) == COLS) {
                    // change direction, clear top line, shuffle down
                    gs->aliens.direction = -1;
                    move(gs->aliens.y, 0);
                    clrtoeol();
                    moveAliensDown(gs);
                }
            }
            paintScore(gs);
/*
            // see if the aliens have hit the bottom
            if (gs->game.state == STATE_PLAY
                    && gs->aliens.y + (ALIEN_HEIGHT * 
                            (gs->aliens.rows - gs->aliens.emptyBottom)) 
                    > LINES - 1 - GUNNER_HEIGHT - SHELTER_HEIGHT) {
                gs->game.state = STATE_EXPLODE;
                gs->gun.explodeTimer = 0;
            }
*/
        }
    }

#ifdef USE_COLORS
    // use white for missiles and bombs
    if (has_colors()) attron(COLOR_PAIR(4));
#endif

    // handle bomb movements
    for (b = gs->aliens.headBomb; b != NULL; ) {
        struct Bomb *next = b->next;
        move(b->y, b->x);
        addch(' ');
        if (++(b->y) < LINES) {
            if (gs->gun.missile.y != 0 
                    && abs(b->x - gs->gun.missile.x) < 2 
                    && abs(b->y - gs->gun.missile.y) < 2) {
                // collision with missile
                removeBomb(gs, b);
                move(gs->gun.missile.y, gs->gun.missile.x);
                addch(' ');
                gs->gun.missile.y = 0;
            } else if (gs->game.state == STATE_PLAY
                    && gs->game.timer > GUNNER_ENTRANCE
                    && b->y >= LINES - GUNNER_HEIGHT
                    && b->x > (gs->gun.x - (GUNNER_WIDTH / 2))
                    && b->x < (gs->gun.x + (GUNNER_WIDTH / 2))) {
                // collision with gunner
                removeBomb(gs, b);
#ifndef BULLET_PROOF
                gs->game.state = STATE_EXPLODE;
                gs->gun.explodeTimer = 0;
#endif
            } else if (b->y < LINES - 1 - GUNNER_HEIGHT 
                && b->y >= LINES - 1 - GUNNER_HEIGHT - SHELTER_HEIGHT
                && gs->gun.shields[((b->y - (LINES - 1 - GUNNER_HEIGHT - SHELTER_HEIGHT))
                    * gs->game.screenCols) + b->x] != ' ') {
                // collision with shield
                gs->gun.shields[((b->y - (LINES - 1 - GUNNER_HEIGHT 
                                - SHELTER_HEIGHT))
                    * gs->game.screenCols) + b->x] = ' ';
                mvaddch(b->y, b->x, ' ');
                removeBomb(gs, b);
            } else {
                // advance bomb
                move(b->y, b->x);
                addch(bombAnim[b->anim++]);
                if (b->anim == BOMB_ANIM_SIZE) {
                    b->anim = 0;
                }
            }
        } else {
            removeBomb(gs, b);
        }
            
        b = next;
        refresh();
    }

    // handle missile movements
    if (gs->gun.missile.y != 0) {
        move(gs->gun.missile.y, gs->gun.missile.x);
        addch(' ');
        if ((gs->gun.missile.y -= 2) > 0) {
            move(gs->gun.missile.y, gs->gun.missile.x);
            addch('!');
        } else {
            gs->gun.missile.y = 0;
        }

        // test for collision with shield
        if (gs->gun.missile.y < LINES - 1 - GUNNER_HEIGHT 
                && gs->gun.missile.y >= LINES - 1 - GUNNER_HEIGHT 
                - SHELTER_HEIGHT) {
            if (gs->gun.shields[((gs->gun.missile.y - (LINES - 1 - GUNNER_HEIGHT 
                    - SHELTER_HEIGHT))
                    * gs->game.screenCols) + gs->gun.missile.x] != ' ') {
                gs->gun.shields[((gs->gun.missile.y - (LINES - 1 - GUNNER_HEIGHT 
                    - SHELTER_HEIGHT))
                    * gs->game.screenCols) + gs->gun.missile.x] = ' ';

                mvaddch(gs->gun.missile.y, gs->gun.missile.x, ' ');
                gs->gun.missile.y = 0;
            }
        }

        // test for collision with aliens
        else if (gs->gun.missile.x >= gs->aliens.x && gs->gun.missile.x < gs->aliens.x 
                + (ALIEN_WIDTH * gs->aliens.cols)
            && gs->gun.missile.y < gs->aliens.y + ALIEN_HEIGHT * gs->aliens.rows && 
                gs->gun.missile.y >= gs->aliens.y) {
            int alien;
            int x = gs->gun.missile.x - gs->aliens.x;
            int y = gs->gun.missile.y - gs->aliens.y;
            if (x % ALIEN_WIDTH != 0 && x % ALIEN_WIDTH != ALIEN_WIDTH -1) {
                // it didn't sneak between two aliens
                x /= ALIEN_WIDTH;
                y /= ALIEN_HEIGHT;
                alien = gs->aliens.table[(y * gs->aliens.cols) + x];
                if (alien > ALIEN_EMPTY) {
                    gs->game.score += alien * 10;
                    paintExplodingAlien(gs, y, x);
                    paintScore(gs);
                    gs->gun.missile.y = 0;   // no more missile
                    gs->aliens.table[(y * gs->aliens.cols) + x] = ALIEN_EXPLODE1;
                    if (--gs->aliens.count == 0) {
                        resetAliens(gs);
                        gs->game.timer = 0;
                        clear();
                        paintShelters(gs);
                    }
                    refresh();
                    trimAliens(gs);
                }
            }
        }

        // test for collection with ma
        else if (gs->ma.x != 0
                && gs->gun.missile.y <= 2 + MA_HEIGHT 
                && gs->gun.missile.x >= gs->ma.x 
                && gs->gun.missile.x <= gs->ma.x + ALIEN_WIDTH) {
            // chose a 'random' number of points, either 50, 100 or 150
            int points = ((time(0) % 3) + 1) * 50;
            int i;
            gs->game.score += points;
            // remove ma
            for (i = 0; i < MA_HEIGHT; i++)
                mvprintw(2 + i, gs->ma.x, "%s ", alienBlank);
            // draw the number of points
            mvprintw(2, gs->ma.x, "  %d", points);
            gs->ma.pointsTimer = 1;
            paintScore(gs);
        }
            
        refresh();
    }
}

/**
 * Move aliens down one row.
 */
void moveAliensDown(GameState *gs) {
    // figure out which screen row the bottom alien is one
    // and if it's over the sheilds then clear the line of
    // the shields or at the bottom of the screen
    int lastLine = ++gs->aliens.y + (ALIEN_HEIGHT * gs->aliens.emptyBottom) - 1;
    int topShield = LINES - GUNNER_HEIGHT - SHELTER_HEIGHT - 1;
    int gunnerTop = LINES - GUNNER_HEIGHT - 1;

    if (lastLine >= topShield && lastLine < topShield + SHELTER_HEIGHT) {
        // clear the shield line
        int i = (lastLine - topShield) * gs->game.screenCols;
        int j;
        for (j = 0; j < gs->game.screenCols; j++) {
            gs->gun.shields[i + j] = ' ';   // DEBUG
        }
        paintShelters(gs);
    }
    if (lastLine == gunnerTop) {
        // blow up gunner if not already blowing up
        if (gs->game.state != STATE_EXPLODE) {
            gs->game.state = STATE_EXPLODE;
            gs->gun.explodeTimer = 0;
        }
    }
}

/**
 * Adjusts the size of the block of aliens for left and right (the bottom
 * adjustment is made by the alien drawing code).
 */
void trimAliens(GameState *gs) {
    // update empty line pointers
    int found = 0;
    for (;;) {
        int i;
        for (i = 0; i < gs->aliens.rows; i++) {
            if (gs->aliens.table[(i * gs->aliens.cols) + gs->aliens.emptyLeft] 
                    != ALIEN_EMPTY) {
                found = 1;
                break;
            }
        }
        if (found) break;
        else gs->aliens.emptyLeft++;
    } 

    found = 0;
    for (;;) {
        int i;
        for (i = 0; i < gs->aliens.rows; i++) {
            if (gs->aliens.table[(i * gs->aliens.cols) + gs->aliens.emptyRight - 1] 
                    != ALIEN_EMPTY) {
                found = 1;
                break;
            }
        }
        if (found) break;
        else gs->aliens.emptyRight--;
    }

    found = 0;
    for (;;) {
        int i;
        for (i = 0; i < gs->aliens.cols; i++) {
            if (gs->aliens.table[((gs->aliens.emptyBottom - 1) * gs->aliens.cols) + i] 
                    != ALIEN_EMPTY) {
                found = 1;
                break;
            }
        }
        if (found) break;
        else gs->aliens.emptyBottom--;
    }
}

/**
 * Ends and tidies up.
 */
void cleanUp(GameState *gs) {
    if (gs->aliens.table != NULL) free(gs->aliens.table);
    if (gs->gun.shields != NULL) free(gs->gun.shields);
    endwin();
    exit(EXIT_SUCCESS);
}

void paintGunner(GameState *gs) {
    int i;
#ifdef USE_COLORS
    if (has_colors()) attron(COLOR_PAIR(1));
#endif
    for (i = 0; i < GUNNER_HEIGHT; i++) {
        move(LINES - GUNNER_HEIGHT + i, gs->gun.x - (GUNNER_WIDTH / 2));
        if (gs->game.state == STATE_PLAY) {
            printw("%s", sprites[GUNNER][gs->ctype][0].lines[i]);
        } else if (gs->game.state == STATE_EXPLODE) {
          printw("%s", sprites[GUNNER_EXPLODE][gs->ctype][(gs->game.timer / 4) % 2].lines[i]);
        }
    }
}

void paintExplodingAlien(GameState *gs, int y, int x) {
    int i;
    for (i = 0; i < ALIEN_HEIGHT; i++) {
        move((y * ALIEN_HEIGHT) + gs->aliens.y + i, (x * ALIEN_WIDTH) + gs->aliens.x
            + (y > gs->aliens.paintRow ? gs->aliens.direction : 0));    
                // adjustment because of
                // alien drawing technique
        printw("%s", sprites[ALIEN_EXPLODE][gs->ctype][0].lines[i]);
    }
}

void removeAlien(GameState *gs, int y, int x) {
    int i;
    for (i = 0; i < ALIEN_HEIGHT; i++) {
        move((y * ALIEN_HEIGHT) + gs->aliens.y + i, (x * ALIEN_WIDTH) + gs->aliens.x);
        printw("%s", alienBlank);
    }
}

void paintScore(GameState *gs) {
#ifdef USE_COLORS
    if (has_colors()) attron(COLOR_PAIR(4));
#endif
    if (gs->aliens.y > 0) {
        move(0, 0);
        printw("Ascii-Invaders  Score: %d   Lives remaining: %d", gs->game.score, 
                gs->game.lives);
    }
}

/**
 * Paints a row of aliens (but doesn't call refresh).
 * @param row which row of aliens to draw
 * @param clean whether to paint the line above this row of aliens white
 */
void paintAlienRow(GameState *gs, int row, int clean) {
    int x, i;

    if (clean) {
        move((row * ALIEN_HEIGHT) + gs->aliens.y - 1, 0);
        deleteln();
    }
    // draw the alien space ships
#ifdef USE_COLORS
    if (has_colors()) attron(COLOR_PAIR(4));
#endif
    // this is a slight kludge - occasionally bits of explosion were left
    // behind when the aliens were moving and exploding at the same time, so:
    // if we are not right against the left or right of the screen,
    // we delete the column immediately before and after each line
    if (gs->aliens.x > 0) {
        for (i = 0; i < ALIEN_HEIGHT; i++) {
            move((row * ALIEN_HEIGHT) + gs->aliens.y + i,
                    (gs->aliens.emptyLeft * ALIEN_WIDTH) + gs->aliens.x - 1);
            addch(' ');
        }
    }
    if (gs->aliens.x + (ALIEN_WIDTH * gs->aliens.emptyRight) < gs->game.screenCols) {
        for (i = 0; i < ALIEN_HEIGHT; i++) {
            move((row * ALIEN_HEIGHT) + gs->aliens.y + i,
                    (gs->aliens.emptyRight * ALIEN_WIDTH) + gs->aliens.x);
            addch(' ');
        }
    }

    // draw the aliens
    for (x = gs->aliens.emptyLeft; x < gs->aliens.emptyRight; x++) {
        int alien = gs->aliens.table[(row * gs->aliens.cols) + x];
        for (i = 0; i < ALIEN_HEIGHT; i++) {
            move((row * ALIEN_HEIGHT) + gs->aliens.y + i, 
                    (x * ALIEN_WIDTH) + gs->aliens.x);
            switch (alien) {
                case ALIEN10:
                case ALIEN20:
                case ALIEN30:
                    printw("%s", sprites[alien][gs->ctype][gs->aliens.anim].lines[i]);
                    break;
                case ALIEN_EXPLODE1:
                    //printw("%s", alienExplode[i]);
                    // do nothing, to leave the explosion on the screen
                    break;
                case ALIEN_EXPLODE2:
                case ALIEN_EMPTY:
                    // wipe out
                    printw("%s", alienBlank);
            }
        }
        // if the alien is exploding then advance its explosion state
        if (alien == ALIEN_EXPLODE1) {
            gs->aliens.table[(row * gs->aliens.cols) + x] = ALIEN_EXPLODE2;
        } else if (alien == ALIEN_EXPLODE2) {
            gs->aliens.table[(row * gs->aliens.cols) + x] = ALIEN_EMPTY;
            trimAliens(gs);
        }
    }
}

void initGame(GameState *gs) {

    // how many aliens?
    if (COLS < 80 || LINES < 20) {
        fprintf(stderr, "Terminal size too small to play Ascii Invaders.\n");
        cleanUp(gs);
    }
    gs->aliens.cols = (COLS / ALIEN_WIDTH) - 4;
    gs->aliens.rows = (LINES / ALIEN_HEIGHT) - 4;
    gs->aliens.table = malloc(gs->aliens.cols * gs->aliens.rows * sizeof(int));
    gs->gun.shields = malloc(gs->game.screenCols * SHELTER_HEIGHT * sizeof(wchar_t));
    if (gs->aliens.table == NULL || gs->gun.shields == NULL) {
        fprintf(stderr, "Out of memory.\n");
        cleanUp(gs);
    }
}

void paintIntro(GameState *gs) {
    clear();

#ifdef USE_COLORS
    if (has_colors()) attron(COLOR_PAIR(4));
#endif
    mvprintw(2, (COLS / 2) - 30, "                _ _   _                     _               ");
    mvprintw(3, (COLS / 2) - 30, "  __ _ ___  ___(_|_) (_)_ ____   ____ _  __| | ___ _ __ ___ ");
    mvprintw(4, (COLS / 2) - 30, " / _` / __|/ __| | | | | '_ \\ \\ / / _` |/ _` |/ _ \\ '__/ __|");
    mvprintw(5, (COLS / 2) - 30, "| (_| \\__ \\ (__| | | | | | | \\ V / (_| | (_| |  __/ |  \\__ \\");
    mvprintw(6, (COLS / 2) - 30, " \\__,_|___/\\___|_|_| |_|_| |_|\\_/ \\__,_|\\__,_|\\___|_|  |___/");


#ifdef USE_COLORS
    if (has_colors()) attron(COLOR_PAIR(2));
#endif
    mvprintw( 9, (COLS / 2) - 9, sprites[MA][gs->ctype][0].lines[0]);
    mvprintw(10, (COLS / 2) - 9, sprites[MA][gs->ctype][0].lines[1]);
#ifdef USE_COLORS
    if (has_colors()) attron(COLOR_PAIR(4));
#endif
    mvprintw( 9, (COLS / 2), "= ?  points");

    mvprintw(12, (COLS / 2) - 8, sprites[ALIEN30][gs->ctype][0].lines[0]);
    mvprintw(13, (COLS / 2) - 8, sprites[ALIEN30][gs->ctype][0].lines[1]);
    mvprintw(12, (COLS / 2), "= 30 points");

    mvprintw(15, (COLS / 2) - 8, sprites[ALIEN20][gs->ctype][0].lines[0]);
    mvprintw(16, (COLS / 2) - 8, sprites[ALIEN20][gs->ctype][0].lines[1]);
    mvprintw(15, (COLS / 2), "= 20 points");

    mvprintw(18, (COLS / 2) - 8, sprites[ALIEN10][gs->ctype][0].lines[0]);
    mvprintw(19, (COLS / 2) - 8, sprites[ALIEN10][gs->ctype][0].lines[1]);
    mvprintw(18, (COLS / 2), "= 10 points");

#ifdef USE_COLORS
    if (has_colors()) attron(COLOR_PAIR(1));
#endif
    mvprintw(LINES - 1, (COLS - 41) / 2, "https://github.com/macdice/ascii-invaders");
    refresh();
}

void resetAliens(GameState *gs) {
    int x, y = 0;

    // we make one row of alien30s...
    for (x = 0; x < gs->aliens.cols; x++)
        gs->aliens.table[x] = ALIEN30;

    // next we fill half of the remaining rows with alien20s...
    while (++y < (gs->aliens.rows / 2))
        for (x = 0; x < gs->aliens.cols; x++)
            gs->aliens.table[(y * gs->aliens.cols) + x] = ALIEN20;

    // next we stick in some alien10s...
    do
        for (x = 0; x < gs->aliens.cols; x++)
            gs->aliens.table[(y * gs->aliens.cols) + x] = ALIEN10;
    while (++y < gs->aliens.rows);

    gs->aliens.emptyLeft = gs->aliens.emptyTop = 0;
    gs->aliens.emptyRight = gs->aliens.cols;
    gs->aliens.emptyBottom = gs->aliens.rows;

    gs->aliens.x = gs->aliens.y = 0;
    gs->aliens.direction = 1;
    gs->aliens.paintWait = PAINT_WAIT;
    gs->aliens.paintRow = gs->aliens.rows;
    gs->aliens.count = gs->aliens.cols * gs->aliens.rows;
    freeBombs(gs);

    gs->ma.x = 0;

    gs->gun.x = COLS / 2;
    gs->gun.missile.x = gs->gun.missile.y = 0;
}

/**
 * Sets up the shields.
 */
void resetShields(GameState *gs) {
    int x, y;
    for (y = 0; y < SHELTER_HEIGHT * gs->game.screenCols; gs->gun.shields[y++] = ' ');
    for (x = 0; x < gs->game.screenCols - 10; x += 10) {
        for (y = 0; y < SHELTER_HEIGHT; y++) {
            // decode the (possibly multibyte UTF-8) sprite line into
            // one wide character per screen column
            wchar_t line[SHELTER_WIDTH + 1];
            const Sprite *sprite = &sprites[SHELTER][gs->ctype][0];
            size_t i, len = mbstowcs(line, sprite->lines[y], SHELTER_WIDTH + 1);
            if (len == (size_t) -1) len = 0;
            for (i = 0; i < len && i < SHELTER_WIDTH; i++)
                gs->gun.shields[(y * gs->game.screenCols) + x + i] = line[i];
        }
    }
}

/**
 * Add a bomb to the linked list of bombs.
 * @param x the x coordinate
 * @param y the y coordinate
 */
void addBomb(GameState *gs, int x, int y) {
    struct Bomb *b;
    b = malloc(sizeof(struct Bomb));
    if (b == NULL) {
	/* If we run out of memory, just don't add a bomb.
	 * Well overcommit likely means this never happens, and
	 * instead in the event of memory shortage b will not be NULL
	 * but will not have physical memory available and we'll just crash
	 * when we attempt to access it.  But this shuts scan-build up. */
	return;
    }
    b->x = x;
    b->y = y;
    b->anim = 0;
    b->next = gs->aliens.headBomb;
    gs->aliens.headBomb = b;
}

/**
 * Remove a bomb from the linked list of bombs.
 * @param b bomb pointer
 * @return whether the bomb was found
 */
int removeBomb(GameState *gs, struct Bomb *b) {
    struct Bomb *this;
    struct Bomb *last;

    // see if it's illegal to search
    if (b == NULL || gs->aliens.headBomb == NULL)
        return 0;

    // see if it's the first one
    if (gs->aliens.headBomb == b) {
        gs->aliens.headBomb = b->next;
        free(b);
        return 1;
    }

    // no, look for it in the list
    for (this = gs->aliens.headBomb, last = NULL; 
            this != NULL;
            last = this, this = this->next) {

        if (this == b) {
            last->next = this->next;
            free(this);
            return 1;
        }
    }

    // couldn't find it
    return 0;
}

/**
 * Free all alien bombs.
 */
void freeBombs(GameState *gs) {
    while (gs->aliens.headBomb)
        removeBomb(gs, gs->aliens.headBomb);
}

/* mode: C; indent-tabs-mode: nil; tab-width: 4 */
