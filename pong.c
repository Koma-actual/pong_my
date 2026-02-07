#include <stdio.h>

/* -------------------- Настройки игрового поля -------------------- */

#define FIELD_WIDTH 80
#define FIELD_HEIGHT 25
#define PADDLE_HEIGHT 3
#define WIN_SCORE 21

#define LEFT_PADDLE_COLUMN 2
#define RIGHT_PADDLE_COLUMN (FIELD_WIDTH - 3)
#define BALL_START_COLUMN (FIELD_WIDTH / 2)
#define BALL_START_ROW (FIELD_HEIGHT / 2)

/* -------------------- Глобальное состояние игры -------------------- */

/* Верхняя строка левой и правой ракетки */
int g_left_paddle_top_row;
int g_right_paddle_top_row;

/* Текущая позиция мяча */
int g_ball_column;
int g_ball_row;

/* Скорость мяча: -1 или 1 по каждой оси */
int g_ball_speed_column;
int g_ball_speed_row;

/* Счет игроков */
int g_left_player_score;
int g_right_player_score;

/* Флаг игрового цикла */
int g_game_is_running;

/* ============================================================
 *                    1) РАЗДЕЛ: ПОЛЕ
 * ============================================================ */

void field_init(void);
int field_is_inside(int cell_column, int cell_row);
int field_clamp(int value, int min_value, int max_value);
void field_draw(void);
void field_flush_line(void);

int field_is_border(int cell_column, int cell_row);
int field_is_center_line(int cell_column, int cell_row);
int field_is_left_paddle_cell(int cell_column, int cell_row);
int field_is_right_paddle_cell(int cell_column, int cell_row);
char field_get_cell_char(int cell_column, int cell_row);

/* ============================================================
 *                  2) РАЗДЕЛ: РАКЕТКИ
 * ============================================================ */

void paddles_init(void);
void paddles_apply_command(int input_command);
int paddle_left_hits(int ball_row);
int paddle_right_hits(int ball_row);

/* ============================================================
 *                    3) РАЗДЕЛ: МЯЧ
 * ============================================================ */

void ball_init(void);
void ball_reset(int horizontal_direction);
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
    int input_command;

    /* Подготавливаем стартовое состояние игры */
    field_init();
    g_game_is_running = 1;

    while (g_game_is_running) {
        field_draw();

        input_command = game_read_command();

        /* Q завершает игру вручную */
        if (input_command == 'q' || input_command == 'Q') {
            g_game_is_running = 0;
            break;
        }

        paddles_apply_command(input_command);
        ball_step();
        game_check_end();
    }

    /* Финальная отрисовка, чтобы был виден итоговый счет */
    field_draw();
    return 0;
}

/* ============================================================
 *                      1) ПОЛЕ
 * ============================================================ */

void field_init(void) {
    g_left_player_score = 0;
    g_right_player_score = 0;

    paddles_init();
    ball_init();
}

int field_is_inside(int cell_column, int cell_row) {
    if (cell_column < 1) {
        return 0;
    }
    if (cell_column > FIELD_WIDTH - 2) {
        return 0;
    }
    if (cell_row < 1) {
        return 0;
    }
    if (cell_row > FIELD_HEIGHT - 2) {
        return 0;
    }
    return 1;
}

int field_clamp(int value, int min_value, int max_value) {
    if (value < min_value) {
        return min_value;
    }
    if (value > max_value) {
        return max_value;
    }
    return value;
}

int field_is_border(int cell_column, int cell_row) {
    if (cell_row == 0 || cell_row == FIELD_HEIGHT - 1) {
        return 1;
    }
    if (cell_column == 0 || cell_column == FIELD_WIDTH - 1) {
        return 1;
    }
    return 0;
}

int field_is_center_line(int cell_column, int cell_row) {
    if (!field_is_inside(cell_column, cell_row)) {
        return 0;
    }
    if (cell_column == FIELD_WIDTH / 2) {
        return 1;
    }
    return 0;
}

int field_is_left_paddle_cell(int cell_column, int cell_row) {
    int left_paddle_bottom_row = g_left_paddle_top_row + PADDLE_HEIGHT - 1;

    if (cell_column != LEFT_PADDLE_COLUMN) {
        return 0;
    }
    if (cell_row < g_left_paddle_top_row) {
        return 0;
    }
    if (cell_row > left_paddle_bottom_row) {
        return 0;
    }
    return 1;
}

int field_is_right_paddle_cell(int cell_column, int cell_row) {
    int right_paddle_bottom_row = g_right_paddle_top_row + PADDLE_HEIGHT - 1;

    if (cell_column != RIGHT_PADDLE_COLUMN) {
        return 0;
    }
    if (cell_row < g_right_paddle_top_row) {
        return 0;
    }
    if (cell_row > right_paddle_bottom_row) {
        return 0;
    }
    return 1;
}

char field_get_cell_char(int cell_column, int cell_row) {
    /* Порядок условий важен: сначала граница, потом мяч, потом ракетки, потом центр */
    if (field_is_border(cell_column, cell_row)) {
        return '#';
    }

    if (cell_column == g_ball_column && cell_row == g_ball_row) {
        return 'o';
    }

    if (field_is_left_paddle_cell(cell_column, cell_row)) {
        return ']';
    }

    if (field_is_right_paddle_cell(cell_column, cell_row)) {
        return '[';
    }

    if (field_is_center_line(cell_column, cell_row)) {
        return '|';
    }

    return ' ';
}

void field_draw(void) {
    int row_index;
    int column_index;

    /* ANSI-последовательность: переместить курсор в начало и очистить экран */
    printf("\033[H\033[J");
    printf("Score: %d : %d    Controls: A/Z and K/M, Q - quit\n", g_left_player_score,
           g_right_player_score);

    for (row_index = 0; row_index < FIELD_HEIGHT; row_index++) {
        for (column_index = 0; column_index < FIELD_WIDTH; column_index++) {
            putchar(field_get_cell_char(column_index, row_index));
        }
        putchar('\n');
    }

    if (g_left_player_score >= WIN_SCORE) {
        printf("Left player wins!\n");
    } else if (g_right_player_score >= WIN_SCORE) {
        printf("Right player wins!\n");
    }
}

void field_flush_line(void) {
    int input_symbol;

    /* Дочитываем все символы текущей строки до Enter */
    do {
        input_symbol = getchar();
    } while (input_symbol != '\n' && input_symbol != EOF);
}

/* ============================================================
 *                    2) РАКЕТКИ
 * ============================================================ */

void paddles_init(void) {
    int centered_top_row;

    centered_top_row = FIELD_HEIGHT / 2 - PADDLE_HEIGHT / 2;
    g_left_paddle_top_row = centered_top_row;
    g_right_paddle_top_row = centered_top_row;
}

void paddles_apply_command(int input_command) {
    switch (input_command) {
        case 'a':
        case 'A':
            g_left_paddle_top_row = g_left_paddle_top_row - 1;
            break;
        case 'z':
        case 'Z':
            g_left_paddle_top_row = g_left_paddle_top_row + 1;
            break;
        case 'k':
        case 'K':
            g_right_paddle_top_row = g_right_paddle_top_row - 1;
            break;
        case 'm':
        case 'M':
            g_right_paddle_top_row = g_right_paddle_top_row + 1;
            break;
        default:
            break;
    }

    /* Держим обе ракетки внутри внутренней области поля */
    g_left_paddle_top_row = field_clamp(g_left_paddle_top_row, 1, FIELD_HEIGHT - 1 - PADDLE_HEIGHT);
    g_right_paddle_top_row = field_clamp(g_right_paddle_top_row, 1, FIELD_HEIGHT - 1 - PADDLE_HEIGHT);
}

int paddle_left_hits(int ball_row) {
    int left_paddle_bottom_row = g_left_paddle_top_row + PADDLE_HEIGHT - 1;

    if (ball_row < g_left_paddle_top_row) {
        return 0;
    }
    if (ball_row > left_paddle_bottom_row) {
        return 0;
    }
    return 1;
}

int paddle_right_hits(int ball_row) {
    int right_paddle_bottom_row = g_right_paddle_top_row + PADDLE_HEIGHT - 1;

    if (ball_row < g_right_paddle_top_row) {
        return 0;
    }
    if (ball_row > right_paddle_bottom_row) {
        return 0;
    }
    return 1;
}

/* ============================================================
 *                      3) МЯЧ
 * ============================================================ */

void ball_init(void) {
    g_ball_column = BALL_START_COLUMN;
    g_ball_row = BALL_START_ROW;
    g_ball_speed_column = 1;
    g_ball_speed_row = 1;
}

void ball_reset(int horizontal_direction) {
    g_ball_column = BALL_START_COLUMN;
    g_ball_row = BALL_START_ROW;

    if (horizontal_direction >= 0) {
        g_ball_speed_column = 1;
        g_ball_speed_row = 1;
    } else {
        g_ball_speed_column = -1;
        g_ball_speed_row = -1;
    }
}

void ball_step(void) {
    g_ball_column = g_ball_column + g_ball_speed_column;
    g_ball_row = g_ball_row + g_ball_speed_row;

    ball_bounce_walls();
    ball_bounce_paddles();
    ball_check_goal();
}

void ball_bounce_walls(void) {
    if (g_ball_row <= 1) {
        g_ball_row = 1;
        g_ball_speed_row = -g_ball_speed_row;
    }

    if (g_ball_row >= FIELD_HEIGHT - 2) {
        g_ball_row = FIELD_HEIGHT - 2;
        g_ball_speed_row = -g_ball_speed_row;
    }
}

void ball_bounce_paddles(void) {
    /* Отскок от левой ракетки */
    if (g_ball_speed_column < 0) {
        if (g_ball_column == LEFT_PADDLE_COLUMN + 1) {
            if (paddle_left_hits(g_ball_row)) {
                g_ball_speed_column = 1;
            }
        }
    }

    /* Отскок от правой ракетки */
    if (g_ball_speed_column > 0) {
        if (g_ball_column == RIGHT_PADDLE_COLUMN - 1) {
            if (paddle_right_hits(g_ball_row)) {
                g_ball_speed_column = -1;
            }
        }
    }
}

void ball_check_goal(void) {
    if (g_ball_column <= 0) {
        g_right_player_score = g_right_player_score + 1;
        ball_reset(1);
        return;
    }

    if (g_ball_column >= FIELD_WIDTH - 1) {
        g_left_player_score = g_left_player_score + 1;
        ball_reset(-1);
        return;
    }
}

/* ============================================================
 *                    4) GAME LOOP
 * ============================================================ */

int game_read_command(void) {
    int input_command;

    input_command = getchar();

    if (input_command == EOF) {
        return 'q';
    }

    if (input_command != '\n') {
        field_flush_line();
    }

    return input_command;
}

void game_check_end(void) {
    if (g_left_player_score >= WIN_SCORE || g_right_player_score >= WIN_SCORE) {
        g_game_is_running = 0;
    }
}
