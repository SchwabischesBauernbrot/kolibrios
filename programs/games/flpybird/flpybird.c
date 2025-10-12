// SPDX-License-Identifier: GPL-2.0-only
//
// Floppy Bird - Infinite flopping game
// Copyright (C) 2021-2025 KolibriOS team
//
// Contributor zorggish - Main code
// Contributor Burer - Rewrite to C

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#include <sys/ksys.h>

#include "images.h"

/* ===== Global const strings ===== */

static const char HEADER_STRING[]   = "Floppy Bird";
static const char CONTROL_STRING[]  = "SPACEBAR TO JUMP";
static const char GAMEOVER_STRING[] = "GAME OVER";
static const char SPA_KEY_STRING[]  = "Press SPACEBAR for Restart";
static const char ESC_KEY_STRING[]  = "Press ESCAPE for Menu";
static const char FAST_STRING[]     = "1 - FAST";
static const char SLOW_STRING[]     = "2 - SLOW";

/* ===== Global const variables ===== */

static const int WIN_W      = 400;
static const int WIN_H      = 376;
static       int BORDER_TOP = 24;
static const int BORDER_WIN = 5;

/* ===== Game state ===== */

typedef enum GameState {
    GAMESTATE_MENU,
    GAMESTATE_STARTED,
    GAMESTATE_GAMEOVER
} GameState;

/* ===== Bird ===== */

#define BIRD_W 19
#define BIRD_H 20
#define BIRD_X 100

typedef struct Bird {
    int prev_y;
    int y;
    int acceleration;
} Bird;

static void Bird_initialize(Bird* b) {
    b->y = WIN_H / 2 + BORDER_TOP;
    b->acceleration = 0;
    b->prev_y = b->y;
}

static void Bird_move(Bird* b) {
    if (b->acceleration <= 30) b->acceleration += 2;
    b->prev_y = b->y;
    b->y += b->acceleration / 10;
}

static void Bird_jump(Bird* b) {
    b->acceleration = -50;
}

static void Bird_draw(const Bird* b) {
    _ksys_draw_bitmap(birdImage, BIRD_X, b->y, BIRD_W, BIRD_H);
}

/* ===== Tube ===== */

#define TUBE_WIDTH      50
#define TUBE_GAPHEIGHT  100
#define TUBE_HEADHEIGHT 18

typedef struct Tube {
    int x;
    int gapY;
} Tube;

static void Tube_randomize(Tube* t) {
    t->x = WIN_W + 1;
    t->gapY = rand() % (WIN_H / 2) + (WIN_H / 2 - TUBE_GAPHEIGHT - BORDER_WIN) / 2;
}

static void Tube_move(Tube* t) {
    t->x -= 2;
    if (t->x < -TUBE_WIDTH - 2) {
        Tube_randomize(t);
    }
}

static void Tube_draw(const Tube* t) {
    /* cleanup */
    int pixels = (WIN_W - (BORDER_WIN + BORDER_WIN)) - (t->x + TUBE_WIDTH + 2);
    if (pixels >= -1) {
        pixels = (pixels == -1) ? 1 : 2;
        _ksys_draw_bar(t->x + TUBE_WIDTH, t->gapY - TUBE_HEADHEIGHT, pixels, TUBE_HEADHEIGHT, 0x00FFFF);
        _ksys_draw_bar(t->x + TUBE_WIDTH, t->gapY + TUBE_GAPHEIGHT , pixels, TUBE_HEADHEIGHT, 0x00FFFF);
    }
    if (t->x <= 0) {
        _ksys_draw_bar(0, t->gapY - TUBE_HEADHEIGHT, 1, TUBE_HEADHEIGHT, 0x00FFFF);
        _ksys_draw_bar(0, t->gapY + TUBE_GAPHEIGHT , 1, TUBE_HEADHEIGHT, 0x00FFFF);
    }

    int offset   = t->x >= 0 ? 0 : -t->x;
    int trim     = (t->x + TUBE_WIDTH >= WIN_W - (BORDER_WIN + BORDER_WIN))
                 ? WIN_W - t->x - TUBE_WIDTH - (BORDER_WIN + BORDER_WIN) : 0;

    /* top */
    for (int y = 0; y < t->gapY - TUBE_HEADHEIGHT; ++y)
        _ksys_draw_bitmap(tubeBodyImage + offset,
                          t->x + offset, y, TUBE_WIDTH - offset + trim, 1);
    /* head top */
    for (int y = t->gapY - TUBE_HEADHEIGHT; y < t->gapY; ++y)
        _ksys_draw_bitmap(tubeHeadImage + TUBE_WIDTH * (y - (t->gapY - TUBE_HEADHEIGHT)) + offset,
                          t->x + offset, y, TUBE_WIDTH - offset + trim, 1);
    /* head down */
    for (int y = t->gapY + TUBE_GAPHEIGHT; y < t->gapY + TUBE_GAPHEIGHT + TUBE_HEADHEIGHT; ++y)
        _ksys_draw_bitmap(tubeHeadImage + TUBE_WIDTH * (y - (t->gapY + TUBE_GAPHEIGHT)) + offset,
                          t->x + offset, y, TUBE_WIDTH - offset + trim, 1);
    /* down */
    for (int y = t->gapY + TUBE_GAPHEIGHT + TUBE_HEADHEIGHT; y < WIN_H - BORDER_WIN; ++y)
        _ksys_draw_bitmap(tubeBodyImage + offset,
                          t->x + offset, y, TUBE_WIDTH - offset + trim, 1);
}

/* ===== Globals ===== */

static int       loopDelay;
static GameState gameState;
static char      scoreString[] = "Score:    ";
static bool      scoreChanged;
static int       score;
static Bird      bird;
static int       tubeNumber;
static Tube      tubes[3];
static int       WIN_X;
static int       WIN_Y;

/* ===== Functions - Helpers ===== */


static void WriteBorderedText(uint32_t x, uint32_t y, uint8_t fontType, uint32_t textColor,
                              const char *textPtr, uint32_t textLen, uint32_t borderColor, int borderSize) {

    uint32_t bc = ((uint32_t)fontType << 24) | (borderColor & 0x00FFFFFF);
    uint32_t tc = ((uint32_t)fontType << 24) | (textColor   & 0x00FFFFFF);

    for (int bx = x - borderSize; bx <= x + borderSize; bx++) {
        for (int by = y - borderSize; by <= y + borderSize; by++) {
            _ksys_draw_text(textPtr, bx, by, textLen, bc);
        }
    }
    _ksys_draw_text(textPtr, x, y, textLen, tc);
}

/* ===== Functions - Game Logic ===== */

static bool checkCollision(const Tube* t) {
    return ((t->x <= (BIRD_X + BIRD_W) && t->x + TUBE_WIDTH >= BIRD_X)
         && (bird.y <= t->gapY || bird.y + BIRD_H >= t->gapY + TUBE_GAPHEIGHT));
}

static bool checkAddScore(const Tube* t) {
    return (((BIRD_X - (t->x + TUBE_WIDTH)) >> 1) == 0);
}

static void updateScoreString(void) {
    int temp = score;
    int index = 9;
    do {
        scoreString[index--] = (char)(temp % 10 + '0');
        temp /= 10;
    } while (temp > 0);
}

/* ===== Functions - Game Drawing ===== */

static void drawGameWindow(void) {
    BORDER_TOP = _ksys_get_skin_height();
    _ksys_create_window(WIN_X, WIN_Y, WIN_W, WIN_H + BORDER_TOP, HEADER_STRING, 0x00FFFF, 0x34);
}

static void redrawGameWindow(void) {
    /* cleaning the score area */
    if (scoreChanged)
        _ksys_draw_bar(8, 8, 122, 18, 0x00FFFF);

    if (bird.y > bird.prev_y)
        _ksys_draw_bar(BIRD_X, bird.prev_y,     BIRD_W, bird.y - bird.prev_y, 0x00FFFF);
    else
        _ksys_draw_bar(BIRD_X, bird.y + BIRD_H, BIRD_W, bird.prev_y - bird.y, 0x00FFFF);

    Bird_draw(&bird);
    for (int i = 0; i < tubeNumber; ++i) Tube_draw(&tubes[i]);

    WriteBorderedText(10, 10, 0x81, 0xFFFFFF, scoreString, 0, 0x000000, 2);
}

static void drawGameOverWindow(void) {
    BORDER_TOP = _ksys_get_skin_height();
    _ksys_create_window(WIN_X, WIN_Y, WIN_W, WIN_H + BORDER_TOP, HEADER_STRING, 0x000000, 0x34);

    _ksys_draw_text(GAMEOVER_STRING, 116, 100, 0, 0x82FFFFFF);
    _ksys_draw_text(    scoreString, 136, 154, 0, 0x81FFFFFF);
    _ksys_draw_text( SPA_KEY_STRING,  40, 200, 0, 0x81FFFFFF);
    _ksys_draw_text( ESC_KEY_STRING,  70, 230, 0, 0x81FFFFFF);
}

static void drawMenuWindow(void) {
    BORDER_TOP = _ksys_get_skin_height();
    _ksys_create_window(WIN_X, WIN_Y, WIN_W, WIN_H + BORDER_TOP, HEADER_STRING, 0x00FFFF, 0x34);

    WriteBorderedText( 88, 34, 0x04, 0xFFFFFF, HEADER_STRING,     6, 0x000000, 2);
    WriteBorderedText(188, 87, 0x04, 0xFFFFFF, HEADER_STRING + 7, 4, 0x000000, 2);

    // FAST and SLOW mode buttons
    _ksys_define_button(50, 158, WIN_W - (BORDER_WIN + BORDER_WIN + 50) - 1, TUBE_WIDTH - 5, 0x6000000A, 0x00);
    _ksys_define_button(50, 240, WIN_W - (BORDER_WIN + BORDER_WIN + 50) - 1, TUBE_WIDTH - 5, 0x6000000B, 0x00);

    rgb_t* pos = &tubeHeadImage[0];
    for (int x = 50 - 1; x >= 50 - TUBE_HEADHEIGHT; --x) {
        for (int y = 156; y < 156 + TUBE_WIDTH; ++y) {
            _ksys_draw_pixel(x,      y, (pos->red << 16) + (pos->green << 8) + (pos->blue));
            _ksys_draw_pixel(x, y + 82, (pos->red << 16) + (pos->green << 8) + (pos->blue));
            ++pos;
        }
    }

    for (int x = 50; x < WIN_W - (BORDER_WIN + BORDER_WIN); ++x)
    {
        _ksys_draw_bitmap(tubeBodyImage, x, 156, 1, TUBE_WIDTH);
        _ksys_draw_bitmap(tubeBodyImage, x, 238, 1, TUBE_WIDTH);
    }

    WriteBorderedText(139, 171, 0x82, 0xFFFFFF, FAST_STRING, 0, 0x000000, 2);
    WriteBorderedText(139, 253, 0x82, 0xFFFFFF, SLOW_STRING, 0, 0x000000, 2);

    // Control hint
    WriteBorderedText(100, 322, 0x81, 0xFFFFFF, CONTROL_STRING, 0, 0x000000, 2);
}

/* ===== Functions - Game Main ===== */

static void startGame(void) {
    Bird_initialize(&bird);

    score = 0;
    memset((uint8_t*)scoreString + 6, ' ', 3);
    updateScoreString();

    tubeNumber = 1;
    Tube_randomize(&tubes[0]);

    gameState = GAMESTATE_STARTED;
    drawGameWindow();
}

int main(int argc, char **argv) {
    _ksys_set_key_input_mode(KSYS_KEY_INPUT_MODE_SCANC);

    /* Seed PRNG ? was rtlSrand(kos_GetSystemClock()); */
    ksys_time_bcd_t t = _ksys_get_time();
    srand((unsigned)(t.val));  // ok for simple tube RNG

    /* Centering window */
    ksys_pos_t screen = _ksys_screen_size();
    WIN_X = (screen.x - WIN_W) / 2;
    WIN_Y = (screen.y - WIN_H) / 2;

    gameState = GAMESTATE_MENU;

    for (;;) {
        switch (gameState) {
        case GAMESTATE_STARTED: {
            _ksys_delay(loopDelay);

            Bird_move(&bird);

            /* Adding new tubes */
            if ((tubeNumber == 1 || tubeNumber == 2) && (tubes[tubeNumber - 1].x < (WIN_W - WIN_W / 3)))
                Tube_randomize(&tubes[tubeNumber++]);

            /* Processing all tubes */
            scoreChanged = false;
            for (int i = 0; i < tubeNumber; ++i) {
                /* Adding score */
                if (checkAddScore(&tubes[i])) {
                    ++score;
                    scoreChanged = true;
                }

                /* Check collision with bird */
                if (checkCollision(&tubes[i])) {
                    gameState = GAMESTATE_GAMEOVER;
                    continue;
                }

                /* Move tube */
                Tube_move(&tubes[i]);
            }

            if (scoreChanged) updateScoreString();

            /* Checking bird is too high or low */
            if (bird.y + BIRD_H > WIN_H - (BORDER_WIN - 1) || bird.y < 0) {
                gameState = GAMESTATE_GAMEOVER;
                continue;
            }

            redrawGameWindow();

            switch (_ksys_check_event()) {
            case KSYS_EVENT_REDRAW:
                drawGameWindow();
                break;
            case KSYS_EVENT_KEY: {
                ksys_oskey_t k = _ksys_get_key();
                if (k.code == KSYS_SCANCODE_SPACE)
                    Bird_jump(&bird);
            } break;
            case KSYS_EVENT_BUTTON:
                _ksys_exit();
                break;
            }
        } break;

        case GAMESTATE_GAMEOVER:
            drawGameOverWindow();
            switch (_ksys_wait_event()) {
            case KSYS_EVENT_REDRAW:
                drawGameOverWindow();
                break;
            case KSYS_EVENT_KEY: {
                ksys_oskey_t k = _ksys_get_key();
                if (k.code == KSYS_SCANCODE_SPACE)
                    startGame();
                if (k.code == KSYS_SCANCODE_ESC) {
                    gameState = GAMESTATE_MENU;
                    drawMenuWindow();
                }
            } break;
            case KSYS_EVENT_BUTTON:
                _ksys_exit();
                break;
            }
            break;

        case GAMESTATE_MENU:
            switch (_ksys_wait_event()) {
                case KSYS_EVENT_REDRAW:
                    drawMenuWindow();
                    break;

                case KSYS_EVENT_KEY: {
                    ksys_oskey_t k = _ksys_get_key();
                    if (k.code == KSYS_SCANCODE_1 || k.code == KSYS_SCANCODE_2) {
                        loopDelay = k.code - 1;
                        startGame();
                    }
                } break;

                case KSYS_EVENT_BUTTON: {
                    int button = _ksys_get_button();
                    if (button >= 0x0A) {
                        loopDelay = button - 0x09;
                        startGame();
                        break;
                    }
                    _ksys_exit();
                } break;
            } break;
        }
    }

    return 0;
}
