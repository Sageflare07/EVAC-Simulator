#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define RES_PLAYING 0
#define RES_ESCAPED 1
#define RES_BURNED 2
#define RES_TRAPPED 3
#define RES_QUIT 4
#define RES_BLOCKED 5

#define FIRE_PERIOD 2

#define MAX_SIZE 30

#define MAX_RUNS 10000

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

void print_grid(const Game *g)
{
    for (int i = 0; i < g->rows; i++)
    {
        for (int j = 0; j < g->cols; j++)
        {
            printf("%c", g->grid[i][j]);
        }
        printf("\n");
    }
}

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
    const char *outcome = outcome_name(g->result);

    FILE *fp = fopen("report.txt", "a");
    if (fp == NULL)
    {
        printf("COULD NOT OPEN report.txt, RESULT NOT SAVED.\n");
        return;
    }
    fprintf(fp, "outcome=%s moves=%d size=%dx%d fire_period=%d fire_cells=%d\n",
            outcome, g->moves, g->rows, g->cols, FIRE_PERIOD, count_fire(g));
    fclose(fp);
    printf("Report saved to report.txt\n");
}

int shortest_path_step(const Game *g, int *step_r, int *step_c)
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
                int cr = nr;
                int cc = nc;
                while (parent_r[cr][cc] != g->person_r || parent_c[cr][cc] != g->person_c)
                {
                    int pr = parent_r[cr][cc];
                    cc = parent_c[cr][cc];
                    cr = pr;
                }
                *step_r = cr;
                *step_c = cc;
                return dist[nr][nc];
            }

            queue_r[tail] = nr;
            queue_c[tail] = nc;
            tail++;
        }
    }
    return -1;
}

char path_direction(const Game *g, int *total)
{
    int sr = g->person_r;
    int sc = g->person_c;
    *total = shortest_path_step(g, &sr, &sc);
    if (*total == -1)
        return 0;
    if (sr < g->person_r)
        return 'W';
    if (sr > g->person_r)
        return 'S';
    if (sc < g->person_c)
        return 'A';
    return 'D';
}

int exit_reachable(const Game *g)
{
    int r, c;
    return shortest_path_step(g, &r, &c) != -1;
}

void show_history(void)
{
    FILE *fp = fopen("report.txt", "r");
    if (fp == NULL)
    {
        printf("NO HISTORY YET.\n");
        return;
    }

    char line[200];
    printf("\n--- PAST RUNS ---\n");
    while (fgets(line, sizeof(line), fp) != NULL)
    {
        printf("%s", line);
    }
    fclose(fp);
}

void clear_input(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF)
    {
    }
}

int read_two_ints(int *a, int *b)
{
    int got = scanf("%d %d", a, b);
    if (got == EOF)
        return -1;
    clear_input();
    if (got != 2)
        return 0;
    return 1;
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

int read_size(Game *g)
{
    printf("ENTER THE NUMBER OF ROWS IN THE BUILDING=");
    if (scanf("%d", &g->rows) != 1)
    {
        printf("PLEASE TRY ENTERING INTEGERS FOR DIMENSIONS . YOU GAVE A INVALID INPUT");
        return 0;
    }
    printf("ENTER THE NUMBER OF COLUMNS IN THE BUILDING=");
    if (scanf("%d", &g->cols) != 1)
    {
        printf("PLEASE TRY ENTERING INTEGERS FOR DIMENSIONS . YOU GAVE A INVALID INPUT");
        return 0;
    }

    if (g->rows > MAX_SIZE || g->rows < 3 || g->cols > MAX_SIZE || g->cols < 3)
    {
        printf("YOUR INPUT WAS INVALID");
        return 0;
    }

    if ((g->rows - 2) * (g->cols - 2) < 2)
    {
        printf("BUILDING TOO SMALL: NEEDS ROOM FOR THE PERSON AND THE FIRE");
        return 0;
    }
    return 1;
}

int ask_menu(void)
{
    int choice = -1;
    while (1)
    {
        printf("1 = PLAY, 2 = SIMULATE, 0 = QUIT\nENTER YOUR CHOICE=");
        int got = scanf("%d", &choice);
        if (got == EOF)
        {
            printf("INPUT ENDED.\n");
            return 0;
        }
        clear_input();
        if (got == 1 && choice >= 0 && choice <= 2)
            return choice;
        printf("INVALID CHOICE! ");
    }
}

void play_auto(Game *g, char *path, int size)
{
    int len = 0;
    while (g->result == RES_PLAYING)
    {
        int total;
        if (is_trapped(g))
        {
            g->result = RES_TRAPPED;
            break;
        }
        char dir = path_direction(g, &total);
        if (dir == 0)
        {
            g->result = RES_BLOCKED;
            break;
        }
        if (len < size - 1)
        {
            path[len] = dir;
            len++;
        }

        int nr = g->person_r;
        int nc = g->person_c;
        if (dir == 'W')
            nr--;
        else if (dir == 'S')
            nr++;
        else if (dir == 'A')
            nc--;
        else
            nc++;

        if (g->grid[nr][nc] == 'E')
            g->result = RES_ESCAPED;
        else
            apply_move(g, nr, nc);
    }
    path[len] = '\0';
}

void run_simulation(Game *g)
{
    int runs = 0;
    int seed = 0;
    int verbose = 0;
    int count[6] = {0, 0, 0, 0, 0, 0};
    long escaped_moves = 0;
    char path[2000];

    printf("ENTER THE NUMBER OF RUNS (1-%d)=", MAX_RUNS);
    if (scanf("%d", &runs) != 1 || runs < 1 || runs > MAX_RUNS)
    {
        printf("INVALID NUMBER OF RUNS");
        return;
    }
    printf("ENTER A SEED FOR THE RANDOM NUMBERS (0 = DIFFERENT EVERY TIME)=");
    if (scanf("%d", &seed) != 1)
    {
        printf("INVALID SEED");
        return;
    }
    printf("SHOW EVERY RUN? (1 = YES, 0 = NO)=");
    if (scanf("%d", &verbose) != 1)
    {
        printf("INVALID CHOICE");
        return;
    }

    srand(seed == 0 ? (unsigned int)time(NULL) : (unsigned int)seed);

    int width = g->cols - 2;
    int cells = (g->rows - 2) * width;
    for (int run = 1; run <= runs; run++)
    {

        int p = rand() % cells;
        int f = rand() % (cells - 1);
        if (f >= p)
            f++;

        g->person_r = 1 + p / width;
        g->person_c = 1 + p % width;
        int rf = 1 + f / width;
        int cf = 1 + f % width;
        g->moves = 0;
        g->result = RES_PLAYING;
        build_grid(g, rf, cf);

        play_auto(g, path, sizeof(path));

        count[g->result]++;
        if (g->result == RES_ESCAPED)
            escaped_moves += g->moves;
        if (verbose)
            printf("RUN %d: PERSON (%d,%d) FIRE (%d,%d) PATH %s -> %s, %d MOVES\n",
                   run, 1 + p / width, 1 + p % width, rf, cf, path, outcome_name(g->result), g->moves);
    }

    printf("\n--- SIMULATION RESULTS ---\n");
    printf("BUILDING %dx%d, FIRE PERIOD %d, RUNS %d\n", g->rows, g->cols, FIRE_PERIOD, runs);
    int shown[4] = {RES_ESCAPED, RES_BURNED, RES_TRAPPED, RES_BLOCKED};
    for (int i = 0; i < 4; i++)
        printf("%-8s: %d (%.1f%%)\n", outcome_name(shown[i]), count[shown[i]], 100.0 * count[shown[i]] / runs);
    if (count[RES_ESCAPED] > 0)
        printf("AVERAGE MOVES OF ESCAPED RUNS: %.1f\n", (double)escaped_moves / count[RES_ESCAPED]);

    FILE *fp = fopen("report.txt", "a");
    if (fp == NULL)
    {
        printf("COULD NOT OPEN report.txt, SUMMARY NOT SAVED.\n");
        return;
    }
    fprintf(fp, "simulation runs=%d escaped=%d burned=%d trapped=%d blocked=%d size=%dx%d fire_period=%d\n",
            runs, count[RES_ESCAPED], count[RES_BURNED], count[RES_TRAPPED], count[RES_BLOCKED],
            g->rows, g->cols, FIRE_PERIOD);
    fclose(fp);
    printf("Summary saved to report.txt\n");
}

int main()
{
    Game g;
    g.rows = 0;
    g.cols = 0;
    g.moves = 0;
    g.result = RES_PLAYING;

    /* NEW: menu first; the size questions are now read_size */
    int choice = ask_menu();
    if (choice == 0)
        return 0;
    if (!read_size(&g))
        return 0;
    if (choice == 2)
    {
        run_simulation(&g);
        return 0;
    }

    printf("ENTER THE POSITION OF THE PERSON IN THE BUILDING ((0-based indices))=");
    g.person_r = -1;
    g.person_c = -1;
    int status = read_two_ints(&g.person_r, &g.person_c);
    while (status != 1 || g.person_r <= 0 || g.person_r >= g.rows - 1 || g.person_c <= 0 || g.person_c >= g.cols - 1)
    {
        if (status == -1)
        {
            printf("INPUT ENDED.\n");
            return 0;
        }
        printf("INVALID POSITION! ENTER ROW AND COLUMN AGAIN: ");
        status = read_two_ints(&g.person_r, &g.person_c);
    }

    printf("ENTER THE POSITION OF THE FIRE IN THE BUILDING ((0-based indices))=");
    int rf = -1;
    int cf = -1;
    status = read_two_ints(&rf, &cf);
    while (status != 1 || rf <= 0 || rf >= g.rows - 1 || cf <= 0 || cf >= g.cols - 1 || (rf == g.person_r && cf == g.person_c))
    {
        if (status == -1)
        {
            printf("INPUT ENDED.\n");
            return 0;
        }
        if (status != 1 || rf <= 0 || rf >= g.rows - 1 || cf <= 0 || cf >= g.cols - 1)
            printf("INVALID POSITION! ENTER ROW AND COLUMN AGAIN: ");
        else
            printf("YOU CANNOT PUT FIRE DIRECTLY ON THE PERSON,PLEASE RE ENTER:");
        status = read_two_ints(&rf, &cf);
    }
    build_grid(&g, rf, cf);
    print_grid(&g);
    char move;
    int newRp, newCp;
    int auto_mode = 0;

    while (g.result == RES_PLAYING)
    {
        if (is_trapped(&g))
        {
            g.result = RES_TRAPPED;
            printf("YOU ARE TRAPPED! THERE IS NO WAY OUT. EVACUATION FAILED.\n");
            continue;
        }
        if (!exit_reachable(&g))
        {
            g.result = RES_BLOCKED;
            printf("THE FIRE HAS CUT OFF THE EXIT! EVACUATION FAILED.\n");
            continue;
        }

        if (auto_mode)
        {
            int total;
            move = path_direction(&g, &total);
            printf("AUTO: MOVE %c (%d MOVES TO THE EXIT)\n", move, total);
        }
        else
        {
            printf("Enter your move (W/A/S/D, H for hint, R for auto, Q to quit): ");
            if (scanf(" %c", &move) != 1)
            {
                printf("INPUT ENDED.\n");
                g.result = RES_QUIT;
                continue;
            }
        }

        newRp = g.person_r;
        newCp = g.person_c;

        switch (move)
        {
        case 'w':
        case 'W':
            newRp--;
            break;

        case 's':
        case 'S':
            newRp++;
            break;

        case 'a':
        case 'A':
            newCp--;
            break;

        case 'd':
        case 'D':
            newCp++;
            break;

        case 'h':
        case 'H':
        {
            int total;
            char dir = path_direction(&g, &total);
            if (dir == 0)
            {
                printf("NO PATH TO THE EXIT.\n");
                continue;
            }
            printf("HINT: MOVE %c (%d MOVES TO THE EXIT)\n", dir, total);
            continue;
        }

        case 'r':
        case 'R':
            auto_mode = 1;
            printf("AUTO MODE ON: FOLLOWING THE SHORTEST PATH.\n");
            continue;

        case 'q':
        case 'Q':
            g.result = RES_QUIT;
            continue;

        default:
            printf("INVALID MOVE! TRY AGAIN.\n");
            continue;
        }
        if (newRp < 0 || newRp >= g.rows ||
            newCp < 0 || newCp >= g.cols)
        {
            printf("INVALID POSITION! OUTSIDE THE BUILDING.\n");
            continue;
        }

        if (g.grid[newRp][newCp] == '#')
        {
            printf("WALL BLOCKED! YOU CANNOT MOVE THERE.\n");
            continue;
        }

        if (g.grid[newRp][newCp] == 'F')
        {

            printf("FIRE BLOCKED! YOU CANNOT MOVE THERE.\n");
            continue;
        }

        if (g.grid[newRp][newCp] == 'E')
        {
            printf("EVACUATION SUCCESSFUL!\n");
            g.result = RES_ESCAPED;
            break;
        }

        apply_move(&g, newRp, newCp);

        print_grid(&g);

        if (g.result == RES_BURNED)
            printf("THE FIRE REACHED YOU! EVACUATION FAILED.\n");
    }
    save_report(&g);
    show_history();
    printf("Simulation ended.\n");
    return 0;
} // Terminal version complete