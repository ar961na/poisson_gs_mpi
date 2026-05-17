#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "grid.h"
#include "gauss_seidel.h"
#include "random_init.h"
#include "config_parse.h"
#include "tinyexpr.h"

/**
 * @brief Вычисляет значение граничной функции в точке с координатой coord.
 */
static double bc_value(const Config *cfg, int side, double coord)
{
    BCType t = cfg->bc[side].type;
    if (t == BC_LINEAR || t == BC_LINEAR_Y)
        return cfg->bc[side].coeff_a * coord + cfg->bc[side].coeff_b;
    else
        return cfg->bc[side].coeff_a; // константа
}

int main(int argc, char *argv[])
{
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (argc < 2)
    {
        if (rank == 0)
            fprintf(stderr, "Использование: %s config.json\n", argv[0]);
        MPI_Finalize();
        return 1;
    }

    Config cfg;
    if (parse_config(argv[1], &cfg) != 0)
    {
        if (rank == 0)
            fprintf(stderr, "Ошибка чтения конфигурационного файла\n");
        MPI_Finalize();
        return 1;
    }

    int N = cfg.N;
    double h = 1.0 / (N + 1);

    int *rows_per_proc = (int *)calloc(size, sizeof(int));
    int base = N / size, rem = N % size;
    for (int i = 0; i < size; i++)
        rows_per_proc[i] = base + (i < rem ? 1 : 0);
    int local_rows = rows_per_proc[rank];

    Grid *grid = create_grid(N, local_rows);
    grid->start_row = 0;
    for (int i = 0; i < rank; i++)
        grid->start_row += rows_per_proc[i];
    grid->h = h;

    // ---------- Правая часть f ----------
    if (cfg.rhs_type == RHS_ZERO)
    {
        for (int i = 0; i <= local_rows + 1; i++)
            for (int j = 0; j <= N + 1; j++)
                grid->f[i][j] = 0.0;
    }
    else if (cfg.rhs_type == RHS_CONSTANT)
    {
        for (int i = 0; i <= local_rows + 1; i++)
            for (int j = 0; j <= N + 1; j++)
                grid->f[i][j] = cfg.rhs_value;
    }
    else if (cfg.rhs_type == RHS_FUNCTION)
    {
        double x_var, y_var;
        te_variable vars[] = {{"x", &x_var}, {"y", &y_var}};
        int err;
        te_expr *expr = te_compile(cfg.rhs_expr, vars, 2, &err);
        if (!expr)
        {
            if (rank == 0)
                fprintf(stderr, "Parse error at %d in expression '%s'\n", err, cfg.rhs_expr);
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        for (int i = 1; i <= local_rows; i++)
        {
            y_var = cfg.ymin + (grid->start_row + i) * h;
            for (int j = 1; j <= N; j++)
            {
                x_var = cfg.xmin + j * h;
                grid->f[i][j] = te_eval(expr);
            }
        }
        te_free(expr);
    }

    // ---------- Граничные условия ----------
    if (rank == 0)
    {
        for (int j = 0; j <= N + 1; j++)
        {
            double x = cfg.xmin + j * h;
            grid->u[0][j] = bc_value(&cfg, 0, x);
        }
    }
    if (rank == size - 1)
    {
        for (int j = 0; j <= N + 1; j++)
        {
            double x = cfg.xmin + j * h;
            grid->u[local_rows + 1][j] = bc_value(&cfg, 1, x);
        }
    }
    for (int i = 1; i <= local_rows; i++)
    {
        double y = cfg.ymin + (grid->start_row + i) * h;
        grid->u[i][0] = bc_value(&cfg, 2, y);
        grid->u[i][N + 1] = bc_value(&cfg, 3, y);
    }

    // ---------- Начальное приближение ----------
    if (cfg.initial.is_random)
        init_random_u(grid, rank, cfg.initial.a, cfg.initial.b);
    else
        init_constant_u(grid, cfg.initial.value);

    // ---------- Основной цикл ----------
    MPI_Barrier(MPI_COMM_WORLD);
    double t_start = MPI_Wtime();

    int iter = 0;
    double dmax_global;
    do
    {
        double dmax_local = gauss_seidel_iteration(grid, rank, size);
        MPI_Allreduce(&dmax_local, &dmax_global, 1, MPI_DOUBLE, MPI_MAX, MPI_COMM_WORLD);
        iter++;
    } while (dmax_global > cfg.eps);

    double t_end = MPI_Wtime();

    // ---------- Сохранение решения ----------
    if (cfg.solution_file[0])
    {
        if (rank == 0)
        {
            FILE *fout = fopen(cfg.solution_file, "w");
            if (!fout)
            {
                fprintf(stderr, "Warning: cannot open solution file '%s' – skipping.\n", cfg.solution_file);
            }
            else
            {
                double *row = (double *)malloc((N + 2) * sizeof(double));
                if (!row)
                {
                    fprintf(stderr, "Memory allocation failed\n");
                    fclose(fout);
                }
                else
                {
                    // Нижняя граница
                    for (int j = 0; j < N + 2; j++)
                        fprintf(fout, "%f ", grid->u[0][j]);
                    fprintf(fout, "\n");
                    // Принимаем строки от всех процессов
                    for (int p = 0; p < size; p++)
                    {
                        int r = rows_per_proc[p];
                        if (p == 0)
                        {
                            for (int i = 1; i <= r; i++)
                            {
                                memcpy(row, grid->u[i], (N + 2) * sizeof(double));
                                for (int j = 0; j < N + 2; j++)
                                    fprintf(fout, "%f ", row[j]);
                                fprintf(fout, "\n");
                            }
                        }
                        else
                        {
                            for (int i = 1; i <= r; i++)
                            {
                                MPI_Recv(row, N + 2, MPI_DOUBLE, p, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                                for (int j = 0; j < N + 2; j++)
                                    fprintf(fout, "%f ", row[j]);
                                fprintf(fout, "\n");
                            }
                        }
                    }
                    // Верхняя граница
                    if (size == 1)
                    {
                        memcpy(row, grid->u[local_rows + 1], (N + 2) * sizeof(double));
                    }
                    else
                    {
                        MPI_Recv(row, N + 2, MPI_DOUBLE, size - 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
                    }
                    for (int j = 0; j < N + 2; j++)
                        fprintf(fout, "%f ", row[j]);
                    fprintf(fout, "\n");
                    free(row);
                    fclose(fout);
                    printf("Solution saved to %s\n", cfg.solution_file);
                }
            }
        }
        else
        {
            for (int i = 1; i <= local_rows; i++)
                MPI_Send(grid->u[i], N + 2, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD);
            if (rank == size - 1)
                MPI_Send(grid->u[local_rows + 1], N + 2, MPI_DOUBLE, 0, 0, MPI_COMM_WORLD);
        }
    }

    if (rank == 0)
    {
        printf("Grid: %d x %d, eps=%g, processes=%d\n", N, N, cfg.eps, size);
        printf("Iterations: %d\n", iter);
        printf("Time: %.4f sec\n", t_end - t_start);
    }

    free_grid(grid);
    free(rows_per_proc);
    MPI_Finalize();
    return 0;
}