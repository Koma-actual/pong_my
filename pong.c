#include <stdio.h>

/* -------------------- Настройки поля -------------------- */

#define WIDTH 80
#define HEIGHT 25
#define PADDLE_H 3
#define WIN_SCORE 21

#define LEFT_PADDLE_X 2
#define RIGHT_PADDLE_X (WIDTH - 3)
#define BALL_START_X (WIDTH / 2)
#define BALL_START_Y (HEIGHT / 2)

/* -------------------- Глобальное состояние -------------------- */

int g_left_y;
int g_right_y;

int g_ball_x;
int g_ball_y;
int g_ball_vx;
int g_ball_vy;

int g_score_left;
int g_score_right;
int g_running;

/* ============================================================
 *                    1) РАЗДЕЛ: ПОЛЕ
 * ============================================================ */

void field_init(void);
int field_is_inside(int x, int y);
int field_clamp(int v, int min, int max);
void field_draw(void);
void field_flush_line(void);

/* Небольшие функции для отрисовки отдельных частей поля */
int field_is_border(int x, int y);
int field_is_center_line(int x, int y);
int field_is_left_paddle_cell(int x, int y);
int field_is_right_paddle_cell(int x, int y);
char field_get_cell_char(int x, int y);

/* ============================================================
 *                  2) РАЗДЕЛ: РАКЕТКИ
 * ============================================================ */

void paddles_init(void);
void paddles_apply_command(int cmd);
int paddle_left_hits(int ball_y);
int paddle_right_hits(int ball_y);

/* ============================================================
 *                    3) РАЗДЕЛ: МЯЧ
 * ============================================================ */

void ball_init(void);
void ball_reset(int direction);
void ball_step(void);
void ball_bounce_walls(void);
void ball_bounce_paddles(void);
void ball_check_goal(void);

/* ============================================================
 *                    4) GAME LOOP
 * ============================================================ */

int game_read_command(void);
void game_check_end(void);

/* -------------------- main -------------------- */

int main(void) {
    int cmd;

    field_init();
    g_running = 1;

    while (g_running) {
        field_draw();

        cmd = game_read_command();

        if (cmd == 'q' || cmd == 'Q') {
            g_running = 0;
            break;
        }

        paddles_apply_command(cmd);
        ball_step();
        game_check_end();
    }

    field_draw();
    return 0;
}

/* ============================================================
 *                      1) ПОЛЕ
 * ============================================================ */

void field_init(void) {
    g_score_left = 0;
    g_score_right = 0;

    paddles_init();
    ball_init();
}

int field_is_inside(int x, int y) {
    if (x < 1) {
        return 0;
    }
    if (x > WIDTH - 2) {
        return 0;
    }
    if (y < 1) {
        return 0;
    }
    if (y > HEIGHT - 2) {
        return 0;
    }
    return 1;
}

int field_clamp(int v, int min, int max) {
    if (v < min) {
        return min;
    }
    if (v > max) {
        return max;
    }
    return v;
}

int field_is_border(int x, int y) {
    if (y == 0 || y == HEIGHT - 1) {
        return 1;
    }
    if (x == 0 || x == WIDTH - 1) {
        return 1;
    }
    return 0;
}

int field_is_center_line(int x, int y) {
    if (!field_is_inside(x, y)) {
        return 0;
    }
    if (x == WIDTH / 2) {
        return 1;
    }
    return 0;
}

int field_is_left_paddle_cell(int x, int y) {
    int paddle_bottom = g_left_y + PADDLE_H - 1;

    if (x != LEFT_PADDLE_X) {
        return 0;
    }
    if (y < g_left_y) {
        return 0;
    }
    if (y > paddle_bottom) {
        return 0;
    }
    return 1;
}

int field_is_right_paddle_cell(int x, int y) {
    int paddle_bottom = g_right_y + PADDLE_H - 1;

    if (x != RIGHT_PADDLE_X) {
        return 0;
    }
    if (y < g_right_y) {
        return 0;
    }
    if (y > paddle_bottom) {
        return 0;
    }
    return 1;
}

char field_get_cell_char(int x, int y) {
    if (field_is_border(x, y)) {
        return '#';
    }

    if (x == g_ball_x && y == g_ball_y) {
        return 'o';
    }

    if (field_is_left_paddle_cell(x, y)) {
        return ']';
    }

    if (field_is_right_paddle_cell(x, y)) {
        return '[';
    }

    if (field_is_center_line(x, y)) {
        return '|';
    }

    return ' ';
}

void field_draw(void) {
    int y;
    int x;

    printf("\033[H\033[J");
    printf("Score: %d : %d    Controls: A/Z and K/M, Q - quit\n", g_score_left, g_score_right);

    for (y = 0; y < HEIGHT; y++) {
        for (x = 0; x < WIDTH; x++) {
            putchar(field_get_cell_char(x, y));
        }
        putchar('\n');
    }

    if (g_score_left >= WIN_SCORE) {
        printf("Left player wins!\n");
    } else if (g_score_right >= WIN_SCORE) {
        printf("Right player wins!\n");
    }
}

void field_flush_line(void) {
    int c;

    do {
        c = getchar();
    } while (c != '\n' && c != EOF);
}

/* ============================================================
 *                    2) РАКЕТКИ
 * ============================================================ */

void paddles_init(void) {
    int center_y;

    center_y = HEIGHT / 2 - PADDLE_H / 2;
    g_left_y = center_y;
    g_right_y = center_y;
}

void paddles_apply_command(int cmd) {
    switch (cmd) {
        case 'a':
        case 'A':
            g_left_y = g_left_y - 1;
            break;
        case 'z':
        case 'Z':
            g_left_y = g_left_y + 1;
            break;
        case 'k':
        case 'K':
            g_right_y = g_right_y - 1;
            break;
        case 'm':
        case 'M':
            g_right_y = g_right_y + 1;
            break;
        default:
            break;
    }

    g_left_y = field_clamp(g_left_y, 1, HEIGHT - 1 - PADDLE_H);
    g_right_y = field_clamp(g_right_y, 1, HEIGHT - 1 - PADDLE_H);
}

int paddle_left_hits(int ball_y) {
    int paddle_bottom = g_left_y + PADDLE_H - 1;

    if (ball_y < g_left_y) {
        return 0;
    }
    if (ball_y > paddle_bottom) {
        return 0;
    }
    return 1;
}

int paddle_right_hits(int ball_y) {
    int paddle_bottom = g_right_y + PADDLE_H - 1;

    if (ball_y < g_right_y) {
        return 0;
    }
    if (ball_y > paddle_bottom) {
        return 0;
    }
    return 1;
}

/* ============================================================
 *                      3) МЯЧ
 * ============================================================ */

void ball_init(void) {
    g_ball_x = BALL_START_X;
    g_ball_y = BALL_START_Y;
    g_ball_vx = 1;
    g_ball_vy = 1;
}

void ball_reset(int direction) {
    g_ball_x = BALL_START_X;
    g_ball_y = BALL_START_Y;

    if (direction >= 0) {
        g_ball_vx = 1;
        g_ball_vy = 1;
    } else {
        g_ball_vx = -1;
        g_ball_vy = -1;
    }
}

void ball_step(void) {
    g_ball_x = g_ball_x + g_ball_vx;
    g_ball_y = g_ball_y + g_ball_vy;

    ball_bounce_walls();
    ball_bounce_paddles();
    ball_check_goal();
}

void ball_bounce_walls(void) {
    if (g_ball_y <= 1) {
        g_ball_y = 1;
        g_ball_vy = -g_ball_vy;
    }

    if (g_ball_y >= HEIGHT - 2) {
        g_ball_y = HEIGHT - 2;
        g_ball_vy = -g_ball_vy;
    }
}

void ball_bounce_paddles(void) {
    if (g_ball_vx < 0) {
        if (g_ball_x == LEFT_PADDLE_X + 1) {
            if (paddle_left_hits(g_ball_y)) {
                g_ball_vx = 1;
            }
        }
    }

    if (g_ball_vx > 0) {
        if (g_ball_x == RIGHT_PADDLE_X - 1) {
            if (paddle_right_hits(g_ball_y)) {
                g_ball_vx = -1;
            }
        }
    }
}

void ball_check_goal(void) {
    if (g_ball_x <= 0) {
        g_score_right = g_score_right + 1;
        ball_reset(1);
        return;
    }

    if (g_ball_x >= WIDTH - 1) {
        g_score_left = g_score_left + 1;
        ball_reset(-1);
        return;
    }
}

/* ============================================================
 *                    4) GAME LOOP
 * ============================================================ */

int game_read_command(void) {
    int cmd;

    cmd = getchar();

    if (cmd == EOF) {
        return 'q';
    }

    if (cmd != '\n') {
        field_flush_line();
    }

    return cmd;
}

void game_check_end(void) {
    if (g_score_left >= WIN_SCORE || g_score_right >= WIN_SCORE) {
        g_running = 0;
    }
}
