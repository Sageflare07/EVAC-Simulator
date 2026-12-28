
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define RES_PLAYING 0
#define RES_ESCAPED 1
#define RES_BURNED 2
#define RES_TRAPPED 3
#define RES_QUIT 4
#define RES_BLOCKED 5

#define FIRE_PERIOD 2
#define MAX_SIZE 30

#define ROWS 15
#define COLS 20
#define CELL 40

#define HUD_H 100
#define AUTO_DELAY 0.30 

#define ST_FIRE 0   
#define ST_PERSON 1 
#define ST_PLAY 2
#define ST_END 3

typedef struct
{
    char grid[MAX_SIZE][MAX_SIZE];
    int rows;
    int cols;
    int person_r;
    int person_c;
    int moves;
    int result;
} Game;

void spread_fire(Game *g)
{
    char next[MAX_SIZE][MAX_SIZE];

    for (int i = 0; i < g->rows; i++)
    {
        for (int j = 0; j < g->cols; j++)
        {
            next[i][j] = g->grid[i][j];
        }
    }
    for (int i = 1; i < g->rows - 1; i++)
    {
        for (int j = 1; j < g->cols - 1; j++)
        {
            if (g->grid[i][j] == 'F')
            {
                if (g->grid[i - 1][j] == '.' || g->grid[i - 1][j] == 'P')
                    next[i - 1][j] = 'F';

                if (g->grid[i + 1][j] == '.' || g->grid[i + 1][j] == 'P')
                    next[i + 1][j] = 'F';

                if (g->grid[i][j - 1] == '.' || g->grid[i][j - 1] == 'P')
                    next[i][j - 1] = 'F';

                if (g->grid[i][j + 1] == '.' || g->grid[i][j + 1] == 'P')
                    next[i][j + 1] = 'F';
            }
        }
    }
    for (int i = 0; i < g->rows; i++)
    {
        for (int j = 0; j < g->cols; j++)
        {
            g->grid[i][j] = next[i][j];
        }
    }
}

int count_fire(const Game *g)
{
    int count = 0;
    for (int i = 0; i < g->rows; i++)
    {
        for (int j = 0; j < g->cols; j++)
        {
            if (g->grid[i][j] == 'F')
                count++;
        }
    }
    return count;
}

const char *outcome_name(int result)
{
    switch (result)
    {
    case RES_ESCAPED:
        return "ESCAPED";
    case RES_BURNED:
        return "BURNED";
    case RES_TRAPPED:
        return "TRAPPED";
    case RES_QUIT:
        return "QUIT";
    case RES_BLOCKED:
        return "BLOCKED";
    default:
        return "UNKNOWN";
    }
}

void save_report(const Game *g)
{
    FILE *fp = fopen("report.txt", "a");
    if (fp == NULL)
        return;
    fprintf(fp, "outcome=%s moves=%d size=%dx%d fire_period=%d fire_cells=%d\n",
            outcome_name(g->result), g->moves, g->rows, g->cols, FIRE_PERIOD, count_fire(g));
    fclose(fp);
}

int shortest_path(const Game *g, int path_r[], int path_c[])
{
    int dist[MAX_SIZE][MAX_SIZE];
    int parent_r[MAX_SIZE][MAX_SIZE];
    int parent_c[MAX_SIZE][MAX_SIZE];
    int queue_r[MAX_SIZE * MAX_SIZE];
    int queue_c[MAX_SIZE * MAX_SIZE];
    int dr[4] = {-1, 1, 0, 0};
    int dc[4] = {0, 0, -1, 1};
    int head = 0;
    int tail = 0;

    for (int i = 0; i < g->rows; i++)
    {
        for (int j = 0; j < g->cols; j++)
        {
            dist[i][j] = -1;
        }
    }

    dist[g->person_r][g->person_c] = 0;
    queue_r[tail] = g->person_r;
    queue_c[tail] = g->person_c;
    tail++;

    while (head < tail)
    {
        int r = queue_r[head];
        int c = queue_c[head];
        head++;

        for (int k = 0; k < 4; k++)
        {
            int nr = r + dr[k];
            int nc = c + dc[k];

            if (nr < 0 || nr >= g->rows || nc < 0 || nc >= g->cols)
                continue;
            if (dist[nr][nc] != -1 || g->grid[nr][nc] == '#' || g->grid[nr][nc] == 'F')
                continue;

            dist[nr][nc] = dist[r][c] + 1;
            parent_r[nr][nc] = r;
            parent_c[nr][nc] = c;

            if (g->grid[nr][nc] == 'E')
            {
                int len = dist[nr][nc];
                int cr = nr;
                int cc = nc;
                for (int i = len - 1; i >= 0; i--)
                {
                    path_r[i] = cr;
                    path_c[i] = cc;
                    int pr = parent_r[cr][cc];
                    cc = parent_c[cr][cc];
                    cr = pr;
                }
                return len;
            }

            queue_r[tail] = nr;
            queue_c[tail] = nc;
            tail++;
        }
    }
    return -1;
}

int is_trapped(const Game *g)
{
    int r = g->person_r;
    int c = g->person_c;
    return (g->grid[r - 1][c] == '#' || g->grid[r - 1][c] == 'F') &&
           (g->grid[r + 1][c] == '#' || g->grid[r + 1][c] == 'F') &&
           (g->grid[r][c - 1] == '#' || g->grid[r][c - 1] == 'F') &&
           (g->grid[r][c + 1] == '#' || g->grid[r][c + 1] == 'F');
}

void build_grid(Game *g, int rf, int cf)
{
    for (int i = 0; i < g->rows; i++)
    {
        for (int j = 0; j < g->cols; j++)
        {
            if ((g->person_r == i && g->person_c == j))
                g->grid[i][j] = 'P';
            else if ((rf == i && cf == j))
                g->grid[i][j] = 'F';
            else if (i == 0 || j == 0 || i == g->rows - 1 || j == g->cols - 1)
            {
                if (i == g->rows - 2 && j == 0)
                    g->grid[i][j] = 'E';
                else
                    g->grid[i][j] = '#';
            }
            else
                g->grid[i][j] = '.';
        }
    }
}

void apply_move(Game *g, int nr, int nc)
{
    g->grid[g->person_r][g->person_c] = '.';
    g->person_r = nr;
    g->person_c = nc;
    g->grid[g->person_r][g->person_c] = 'P';
    g->moves++;

    if (g->moves % FIRE_PERIOD == 0)
        spread_fire(g);

    if (g->grid[g->person_r][g->person_c] == 'F')
        g->result = RES_BURNED;
}

void check_end(Game *g)
{
    int path_r[MAX_SIZE * MAX_SIZE];
    int path_c[MAX_SIZE * MAX_SIZE];

    if (g->result != RES_PLAYING)
        return;
    if (is_trapped(g))
        g->result = RES_TRAPPED;
    else if (shortest_path(g, path_r, path_c) == -1)
        g->result = RES_BLOCKED;
}

void try_move(Game *g, int nr, int nc, char *message, int size)
{
    if (g->grid[nr][nc] == '#')
    {
        snprintf(message, size, "WALL BLOCKED!");
        return;
    }
    if (g->grid[nr][nc] == 'F')
    {
        snprintf(message, size, "FIRE BLOCKED!");
        return;
    }
    message[0] = '\0';
    if (g->grid[nr][nc] == 'E')
    {
        g->result = RES_ESCAPED;
        return;
    }
    apply_move(g, nr, nc);
    check_end(g);
}

void open_door(Game *g, int r, int c)
{
    if (g->grid[r][c] == '#')
        g->grid[r][c] = '.';
}

void add_walls(Game *g)
{
    int wall_col = g->cols * 2 / 5;
    int left_row = g->rows / 2 + 1;
    int right_row = g->rows / 2;

    for (int i = 1; i < g->rows - 1; i++)
    {
        if (g->grid[i][wall_col] == '.')
            g->grid[i][wall_col] = '#';
    }
    for (int j = 1; j < wall_col; j++)
    {
        if (g->grid[left_row][j] == '.')
            g->grid[left_row][j] = '#';
    }
    for (int j = wall_col + 1; j < g->cols - 1; j++)
    {
        if (g->grid[right_row][j] == '.')
            g->grid[right_row][j] = '#';
    }

    open_door(g, g->rows * 4 / 15, wall_col);
    open_door(g, g->rows * 11 / 15, wall_col);
    open_door(g, left_row, g->cols * 3 / 20);
    open_door(g, right_row, g->cols * 7 / 10);
}

void make_building(Game *g, int rf, int cf)
{
    build_grid(g, rf, cf);
    add_walls(g);
}
void empty_building(Game *g)
{
    g->person_r = -1;
    g->person_c = -1;
    g->moves = 0;
    g->result = RES_PLAYING;
    make_building(g, -1, -1);
}

int is_doorway(const Game *g, int r, int c)
{
    if (g->grid[r][c] == '#' || g->grid[r][c] == 'E')
        return 0;
    return (g->grid[r - 1][c] == '#' && g->grid[r + 1][c] == '#') ||
           (g->grid[r][c - 1] == '#' && g->grid[r][c + 1] == '#');
}

void draw_base(const Game *g, int r, int c)
{
    int x = c * CELL;
    int y = r * CELL;
    char ch = g->grid[r][c];

    if (ch == '#')
    {
        if (r == 0 || c == 0 || r == g->rows - 1 || c == g->cols - 1)
        {
            Color mortar = (Color){105, 52, 40, 255};
            DrawRectangle(x, y, CELL, CELL, (Color){158, 86, 64, 255});
            DrawLine(x, y + CELL / 2, x + CELL, y + CELL / 2, mortar);
            DrawLine(x + CELL / 2, y, x + CELL / 2, y + CELL / 2, mortar);
            DrawLine(x + CELL / 4, y + CELL / 2, x + CELL / 4, y + CELL, mortar);
            DrawLine(x + 3 * CELL / 4, y + CELL / 2, x + 3 * CELL / 4, y + CELL, mortar);
        }
        else
        {
            DrawRectangle(x, y, CELL, CELL, (Color){70, 74, 88, 255});
            DrawRectangle(x + 3, y + 3, CELL - 6, CELL - 6, (Color){112, 116, 132, 255});
        }
        return;
    }

    DrawRectangle(x, y, CELL, CELL, ((r + c) % 2 == 0) ? (Color){233, 227, 212, 255} : (Color){224, 217, 200, 255});
    DrawRectangleLines(x, y, CELL, CELL, (Color){206, 199, 182, 255});

    if (ch == 'E')
    {
        float glow = 0.5f + 0.5f * (float)sin(GetTime() * 4.0);
        DrawRectangle(x, y, CELL, CELL, (Color){30 + (int)(30 * glow), 150 + (int)(40 * glow), 80, 255});
        DrawRectangleLines(x, y, CELL, CELL, (Color){20, 90, 50, 255});
        DrawText("EXIT", x + (CELL - MeasureText("EXIT", 15)) / 2, y + CELL / 2 - 8, 15, WHITE);
    }
    else if (is_doorway(g, r, c))
    {
        DrawRectangle(x, y, CELL, CELL, (Color){176, 128, 84, 255});
        DrawRectangle(x + 5, y + 5, CELL - 10, CELL - 10, (Color){198, 152, 104, 255});
    }
}

void draw_room_names(const Game *g)
{
    int wall_col = g->cols * 2 / 5;
    int left_row = g->rows / 2 + 1;
    int right_row = g->rows / 2;
    Color tint = (Color){176, 168, 150, 255};
    const char *names[4] = {"LAB", "LOBBY", "OFFICE", "HALL"};
    int rows_c[4] = {(1 + left_row - 1) / 2, (left_row + 1 + g->rows - 2) / 2, (1 + right_row - 1) / 2, (right_row + 1 + g->rows - 2) / 2};
    int cols_c[4] = {(1 + wall_col - 1) / 2, (1 + wall_col - 1) / 2, (wall_col + 1 + g->cols - 2) / 2, (wall_col + 1 + g->cols - 2) / 2};

    for (int i = 0; i < 4; i++)
    {
        int w = MeasureText(names[i], 20);
        DrawText(names[i], cols_c[i] * CELL + (CELL - w) / 2, rows_c[i] * CELL + CELL / 2 - 10, 20, tint);
    }
}

void draw_entity(char ch, int r, int c)
{
    int x = c * CELL;
    int y = r * CELL;

    if (ch == 'F')
    {
        float pulse = 3.0f * (float)sin(GetTime() * 8.0 + r * 1.7 + c * 0.9);
        DrawRectangle(x, y, CELL, CELL, (Color){196, 58, 28, 255});
        DrawCircle(x + CELL / 2, y + CELL / 2, CELL * 0.34f + pulse, (Color){255, 168, 40, 255});
        DrawCircle(x + CELL / 2, y + CELL / 2, CELL * 0.17f + pulse / 2, (Color){255, 235, 140, 255});
    }
    else if (ch == 'P')
    {
        DrawEllipse(x + CELL / 2, y + CELL - 8, CELL * 0.28f, CELL * 0.1f, (Color){0, 0, 0, 70});
        DrawCircle(x + CELL / 2, y + CELL / 2, CELL * 0.36f, (Color){40, 90, 200, 255});
        DrawCircleLines(x + CELL / 2, y + CELL / 2, CELL * 0.36f, (Color){20, 50, 130, 255});
        DrawCircle(x + CELL / 2, y + CELL / 2 - 5, CELL * 0.13f, (Color){240, 220, 200, 255});
    }
}

#ifdef _WIN32
int main(void);
int __stdcall WinMain(void *hInstance, void *hPrevInstance, char *lpCmdLine, int nCmdShow)
{
    (void)hInstance;
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;
    return main();
}
#endif

int main(void)
{
    Game g;
    char message[80] = "";
    char line[160];
    int path_r[MAX_SIZE * MAX_SIZE];
    int path_c[MAX_SIZE * MAX_SIZE];
    int path_len = -1;
    int state = ST_FIRE;
    int fire_r = -1;
    int fire_c = -1;
    int auto_mode = 0;
    int show_path = 1;
    double next_auto = 0.0;

    srand((unsigned int)time(NULL));
    g.rows = ROWS;
    g.cols = COLS;
    empty_building(&g);

    InitWindow(COLS * CELL, ROWS * CELL + HUD_H, "EVAC-SIM");
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_N))
        {
            empty_building(&g);
            state = ST_FIRE;
            auto_mode = 0;
            message[0] = '\0';
        }
        if (IsKeyPressed(KEY_P))
        {
            TakeScreenshot("evac.png");
            snprintf(message, sizeof(message), "SAVED evac.png");
        }

        if (state == ST_FIRE || state == ST_PERSON)
        {
            int mc = GetMouseX() / CELL;
            int mr = GetMouseY() / CELL;
            int inside = GetMouseY() >= 0 && mr >= 1 && mr <= ROWS - 2 && mc >= 1 && mc <= COLS - 2 && g.grid[mr][mc] == '.';

            if (IsKeyPressed(KEY_G))
            {
                int floor_r[ROWS * COLS];
                int floor_c[ROWS * COLS];
                int n = 0;
                empty_building(&g);
                for (int i = 1; i < ROWS - 1; i++)
                {
                    for (int j = 1; j < COLS - 1; j++)
                    {
                        if (g.grid[i][j] == '.')
                        {
                            floor_r[n] = i;
                            floor_c[n] = j;
                            n++;
                        }
                    }
                }
                int p = rand() % n;
                int f = rand() % (n - 1);
                if (f >= p)
                    f++;
                g.person_r = floor_r[p];
                g.person_c = floor_c[p];
                fire_r = floor_r[f];
                fire_c = floor_c[f];
                g.moves = 0;
                g.result = RES_PLAYING;
                make_building(&g, fire_r, fire_c);
                check_end(&g);
                state = ST_PLAY;
            }
            else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && inside)
            {
                if (state == ST_FIRE)
                {
                    fire_r = mr;
                    fire_c = mc;
                    g.person_r = -1;
                    g.person_c = -1;
                    make_building(&g, fire_r, fire_c);
                    state = ST_PERSON;
                }
                else if (!(mr == fire_r && mc == fire_c))
                {
                    g.person_r = mr;
                    g.person_c = mc;
                    g.moves = 0;
                    g.result = RES_PLAYING;
                    make_building(&g, fire_r, fire_c);
                    check_end(&g);
                    state = ST_PLAY;
                }
            }
        }
        
        else if (state == ST_PLAY)
        {
            int nr = g.person_r;
            int nc = g.person_c;
            int pressed = 0;

            if (IsKeyPressed(KEY_H))
                show_path = !show_path;
            if (IsKeyPressed(KEY_R))
            {
                auto_mode = !auto_mode;
                next_auto = GetTime();
            }

            if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))
            {
                nr--;
                pressed = 1;
            }
            else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN))
            {
                nr++;
                pressed = 1;
            }
            else if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT))
            {
                nc--;
                pressed = 1;
            }
            else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT))
            {
                nc++;
                pressed = 1;
            }

            if (pressed)
            {
                auto_mode = 0; 
                try_move(&g, nr, nc, message, sizeof(message));
            }
            else if (auto_mode && GetTime() >= next_auto)
            {

                path_len = shortest_path(&g, path_r, path_c);
                if (path_len > 0)
                    try_move(&g, path_r[0], path_c[0], message, sizeof(message));
                next_auto = GetTime() + AUTO_DELAY;
            }

            if (g.result != RES_PLAYING)
            {
                save_report(&g);
                state = ST_END;
                auto_mode = 0;
            }
        }

        /* ---- the path to the exit, recomputed every frame (a few hundred cells: instant) ---- */
        path_len = -1;
        if (state == ST_PLAY)
            path_len = shortest_path(&g, path_r, path_c);

        /* ---- drawing ---- */
        BeginDrawing();
        ClearBackground((Color){24, 26, 32, 255});

        /* CHANGED: three layers: the building, then the room names, then fire and person */
        for (int i = 0; i < g.rows; i++)
        {
            for (int j = 0; j < g.cols; j++)
            {
                draw_base(&g, i, j);
            }
        }
        draw_room_names(&g);
        for (int i = 0; i < g.rows; i++)
        {
            for (int j = 0; j < g.cols; j++)
            {
                if (g.grid[i][j] == 'F')
                {
                    
                    DrawCircle(j * CELL + CELL / 2, i * CELL + CELL / 2, CELL * 1.15f, (Color){255, 110, 30, 40});
                }
            }
        }
        for (int i = 0; i < g.rows; i++)
        {
            for (int j = 0; j < g.cols; j++)
            {
                draw_entity(g.grid[i][j], i, j);
            }
        }

        if (state == ST_PLAY && show_path && path_len > 0)
        {
            /* dots on every step of the path except the exit itself */
            for (int i = 0; i < path_len - 1; i++)
            {
                DrawCircle(path_c[i] * CELL + CELL / 2, path_r[i] * CELL + CELL / 2, 5, (Color){250, 200, 30, 255});
            }
        }

        if (state == ST_END)
        {
            const char *text;
            Color tint = (Color){200, 50, 40, 255};
            DrawRectangle(0, 0, COLS * CELL, ROWS * CELL, (Color){0, 0, 0, 150});
            if (g.result == RES_ESCAPED)
            {
                text = "EVACUATION SUCCESSFUL!";
                tint = (Color){90, 220, 120, 255};
            }
            else if (g.result == RES_BURNED)
                text = "THE FIRE REACHED YOU!";
            else if (g.result == RES_TRAPPED)
                text = "YOU ARE TRAPPED!";
            else
                text = "THE FIRE CUT OFF THE EXIT!";
            DrawText(text, (COLS * CELL - MeasureText(text, 34)) / 2, ROWS * CELL / 2 - 30, 34, tint);
            DrawText("Press N for a new game", (COLS * CELL - MeasureText("Press N for a new game", 20)) / 2,
                     ROWS * CELL / 2 + 16, 20, WHITE);
        }

        if (state == ST_FIRE)
            snprintf(line, sizeof(line), "Click where the FIRE starts   (G = random fire and person)");
        else if (state == ST_PERSON)
            snprintf(line, sizeof(line), "Now click where the PERSON stands");
        else if (state == ST_PLAY)
        {
            if (path_len >= 0)
                snprintf(line, sizeof(line), "Moves: %d     Moves to exit: %d     Fire spreads every %d moves     Mode: %s",
                         g.moves, path_len, FIRE_PERIOD, auto_mode ? "AUTO" : "MANUAL");
            else
                snprintf(line, sizeof(line), "Moves: %d     No path to the exit", g.moves);
        }
        else
            snprintf(line, sizeof(line), "Result: %s     Moves: %d     (saved to report.txt)", outcome_name(g.result), g.moves);

        DrawText(line, 12, ROWS * CELL + 12, 18, WHITE);
        DrawText("W/A/S/D or arrows: move   H: path   R: auto   N: new game   P: screenshot",
                 12, ROWS * CELL + 44, 16, (Color){170, 175, 190, 255});
        if (message[0] != '\0')
            DrawText(message, 12, ROWS * CELL + 70, 16, (Color){255, 170, 70, 255});

        EndDrawing();
    }

    CloseWindow();
    return 0;
}