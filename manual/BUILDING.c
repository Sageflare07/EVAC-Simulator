#include <stdio.h>

#define RES_PLAYING 0
#define RES_ESCAPED 1
#define RES_BURNED 2
#define RES_TRAPPED 3
#define RES_QUIT 4
#define RES_BLOCKED 5

#define FIRE_PERIOD 2

#define MAX_SIZE 30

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

void save_report(const Game *g)
{
    const char *outcome;
    switch (g->result)
    {
    case RES_ESCAPED:
        outcome = "ESCAPED";
        break;
    case RES_BURNED:
        outcome = "BURNED";
        break;
    case RES_TRAPPED:
        outcome = "TRAPPED";
        break;
    case RES_QUIT:
        outcome = "QUIT";
        break;
    case RES_BLOCKED:
        outcome = "BLOCKED";
        break;
    default:
        outcome = "UNKNOWN";
        break;
    }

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

int exit_reachable(const Game *g)
{
    int visited[MAX_SIZE][MAX_SIZE];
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
            visited[i][j] = 0;
        }
    }

    visited[g->person_r][g->person_c] = 1;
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
            if (g->grid[nr][nc] == 'E')
                return 1;
            if (visited[nr][nc] || g->grid[nr][nc] == '#' || g->grid[nr][nc] == 'F')
                continue;

            visited[nr][nc] = 1;
            queue_r[tail] = nr;
            queue_c[tail] = nc;
            tail++;
        }
    }
    return 0;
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

int main()
{
    Game g;
    g.rows = 0;
    g.cols = 0;
    g.moves = 0;
    g.result = RES_PLAYING;

    printf("ENTER THE NUMBER OF ROWS IN THE BUILDING=");
    if (scanf("%d", &g.rows) != 1)
    {
        printf("PLEASE TRY ENTERING INTEGERS FOR DIMENSIONS . YOU GAVE A INVALID INPUT");
        return 0;
    }
    printf("ENTER THE NUMBER OF COLUMNS IN THE BUILDING=");
    if (scanf("%d", &g.cols) != 1)
    {
        printf("PLEASE TRY ENTERING INTEGERS FOR DIMENSIONS . YOU GAVE A INVALID INPUT");
        return 0;
    }

    if (g.rows > MAX_SIZE || g.rows < 3 || g.cols > MAX_SIZE || g.cols < 3)
    {
        printf("YOUR INPUT WAS INVALID");
        return 0;
    }

    if ((g.rows - 2) * (g.cols - 2) < 2)
    {
        printf("BUILDING TOO SMALL: NEEDS ROOM FOR THE PERSON AND THE FIRE");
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
    for (int i = 0; i < g.rows; i++)
    {
        for (int j = 0; j < g.cols; j++)
        {
            if ((g.person_r == i && g.person_c == j))
                g.grid[i][j] = 'P';
            else if ((rf == i && cf == j))
                g.grid[i][j] = 'F';
            else if (i == 0 || j == 0 || i == g.rows - 1 || j == g.cols - 1)
            {
                if (i == g.rows - 2 && j == 0)
                    g.grid[i][j] = 'E';
                else
                    g.grid[i][j] = '#';
            }
            else
                g.grid[i][j] = '.';
        }
    }
    print_grid(&g);
    char move;
    int newRp, newCp;

    while (g.result == RES_PLAYING)
    {
        if ((g.grid[g.person_r - 1][g.person_c] == '#' || g.grid[g.person_r - 1][g.person_c] == 'F') &&
            (g.grid[g.person_r + 1][g.person_c] == '#' || g.grid[g.person_r + 1][g.person_c] == 'F') &&
            (g.grid[g.person_r][g.person_c - 1] == '#' || g.grid[g.person_r][g.person_c - 1] == 'F') &&
            (g.grid[g.person_r][g.person_c + 1] == '#' || g.grid[g.person_r][g.person_c + 1] == 'F'))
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

        printf("Enter your move (W/A/S/D or Q to quit): ");
        if (scanf(" %c", &move) != 1)
        {
            printf("INPUT ENDED.\n");
            g.result = RES_QUIT;
            continue;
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

        g.grid[g.person_r][g.person_c] = '.';
        g.person_r = newRp;
        g.person_c = newCp;
        g.grid[g.person_r][g.person_c] = 'P';
        g.moves++;

        if (g.moves % FIRE_PERIOD == 0)
            spread_fire(&g);

        if (g.grid[g.person_r][g.person_c] == 'F')
            g.result = RES_BURNED;

        print_grid(&g);

        if (g.result == RES_BURNED)
            printf("THE FIRE REACHED YOU! EVACUATION FAILED.\n");
    }
    save_report(&g);
    show_history();
    printf("Simulation ended.\n");
    return 0;
}//Terminal version complete