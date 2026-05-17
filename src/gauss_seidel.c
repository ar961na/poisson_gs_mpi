#include "gauss_seidel.h"
#include <mpi.h>
#include <math.h>

/**
 * @brief Одна итерация Гаусса–Зейделя с ленточным разбиением и MPI.
 *
 * Выполняет асинхронный обмен верхней и нижней граничными строками
 * с соседними процессами. Пока идёт передача, обрабатываются внутренние
 * строки, не зависящие от границ. После завершения обменов довычисляются
 * строки, использующие ghost-ячейки.
 *
 * @param g          Локальная сетка.
 * @param my_rank    Ранг текущего процесса.
 * @param num_procs  Общее количество процессов.
 * @return Локальная максимальная разность |u_new - u_old|.
 */
double gauss_seidel_iteration(Grid *g, int my_rank, int num_procs)
{
    int N = g->N;
    int M = g->local_rows;
    double dmax_local = 0.0;
    double h2 = g->h * g->h;

    MPI_Request requests[4];
    int req_count = 0;
    int prev = my_rank - 1;
    int next = my_rank + 1;

    // ---------- асинхронный обмен границами (единый тег 0) ----------
    // Верхняя граница: принимаем от prev его нижнюю строку → в u[0],
    //                 отправляем свою верхнюю строку u[1] → prev
    if (prev >= 0)
    {
        MPI_Irecv(g->u[0], N + 2, MPI_DOUBLE, prev, 0, MPI_COMM_WORLD, &requests[req_count++]);
        MPI_Isend(g->u[1], N + 2, MPI_DOUBLE, prev, 0, MPI_COMM_WORLD, &requests[req_count++]);
    }

    // Нижняя граница: принимаем от next его верхнюю строку → в u[M+1],
    //                 отправляем свою нижнюю строку u[M] → next
    if (next < num_procs)
    {
        MPI_Irecv(g->u[M + 1], N + 2, MPI_DOUBLE, next, 0, MPI_COMM_WORLD, &requests[req_count++]);
        MPI_Isend(g->u[M], N + 2, MPI_DOUBLE, next, 0, MPI_COMM_WORLD, &requests[req_count++]);
    }

    // ---------- счёт внутренних строк (не зависят от ghost-значений) ----------
    for (int i = 2; i < M; i++)
    { // индексы 1..M – свои строки
        for (int j = 1; j <= N; j++)
        {
            double old = g->u[i][j];
            g->u[i][j] = 0.25 * (g->u[i - 1][j] + g->u[i + 1][j] +
                                 g->u[i][j - 1] + g->u[i][j + 1] - h2 * g->f[i][j]);
            double diff = fabs(old - g->u[i][j]);
            if (diff > dmax_local)
                dmax_local = diff;
        }
    }

    // ждём окончания всех обменов
    MPI_Waitall(req_count, requests, MPI_STATUSES_IGNORE);

    // ---------- строки, требующие уже пересланных крайних ячеек ----------
    if (M >= 1)
    {
        for (int j = 1; j <= N; j++)
        {
            double old = g->u[1][j];
            g->u[1][j] = 0.25 * (g->u[0][j] + g->u[2][j] +
                                 g->u[1][j - 1] + g->u[1][j + 1] - h2 * g->f[1][j]);
            double diff = fabs(old - g->u[1][j]);
            if (diff > dmax_local)
                dmax_local = diff;
        }
    }
    if (M >= 2)
    {
        for (int j = 1; j <= N; j++)
        {
            double old = g->u[M][j];
            g->u[M][j] = 0.25 * (g->u[M - 1][j] + g->u[M + 1][j] +
                                 g->u[M][j - 1] + g->u[M][j + 1] - h2 * g->f[M][j]);
            double diff = fabs(old - g->u[M][j]);
            if (diff > dmax_local)
                dmax_local = diff;
        }
    }

    return dmax_local;
}