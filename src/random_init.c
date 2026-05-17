#include "random_init.h"
#include <gsl/gsl_rng.h>
#include <time.h>

/**
 * @brief Генерирует равномерно распределённые случайные значения в [a, b]
 *        для внутренних узлов сетки.
 */
void init_random_u(Grid *g, int rank, double a, double b)
{
    gsl_rng *rng = gsl_rng_alloc(gsl_rng_ranlxs0);
    // Уникальный seed на основе времени и номера процесса
    unsigned long seed = (unsigned long)time(NULL) + rank * 10007UL;
    gsl_rng_set(rng, seed);

    for (int i = 1; i <= g->local_rows; i++)
    {
        for (int j = 1; j <= g->N; j++)
        {
            g->u[i][j] = a + gsl_rng_uniform(rng) * (b - a);
        }
    }
    gsl_rng_free(rng);
}

/**
 * @brief Устанавливает все внутренние узлы равными val.
 */
void init_constant_u(Grid *g, double val)
{
    for (int i = 1; i <= g->local_rows; i++)
        for (int j = 1; j <= g->N; j++)
            g->u[i][j] = val;
}