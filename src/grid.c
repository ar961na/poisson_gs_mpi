#include "grid.h"
#include <stdlib.h>

/**
 * @brief Создаёт локальную сетку: массивы u и f размера (local_rows+2) x (N+2).
 */
Grid *create_grid(int N, int local_rows)
{
    Grid *g = (Grid *)malloc(sizeof(Grid));
    g->N = N;
    g->local_rows = local_rows;
    g->h = 1.0 / (N + 1);
    g->start_row = 0;
    int rows = local_rows + 2;
    g->u = (double **)malloc(rows * sizeof(double *));
    g->f = (double **)malloc(rows * sizeof(double *));
    for (int i = 0; i < rows; i++)
    {
        g->u[i] = (double *)calloc(N + 2, sizeof(double));
        g->f[i] = (double *)calloc(N + 2, sizeof(double));
    }
    return g;
}

/**
 * @brief Освобождает память, занятую сеткой.
 */
void free_grid(Grid *g)
{
    int rows = g->local_rows + 2;
    for (int i = 0; i < rows; i++)
    {
        free(g->u[i]);
        free(g->f[i]);
    }
    free(g->u);
    free(g->f);
    free(g);
}