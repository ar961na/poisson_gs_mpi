/**
 * @file random_init.h
 * @brief Инициализация начального приближения (равномерное случайное или константа).
 */

#ifndef RANDOM_INIT_H
#define RANDOM_INIT_H

#include "grid.h"

/**
 * @brief Заполняет внутренние узлы сетки случайными числами в диапазоне [a, b].
 *
 * Использует генератор GSL с уникальным seed для каждого процесса.
 *
 * @param g Локальная сетка.
 * @param rank Ранг MPI-процесса (для формирования seed).
 * @param a Левая граница диапазона.
 * @param b Правая граница диапазона.
 */
void init_random_u(Grid *g, int rank, double a, double b);

/**
 * @brief Инициализирует внутренние узлы сетки константным значением.
 *
 * @param g Локальная сетка.
 * @param val Значение, которое получают все узлы.
 */
void init_constant_u(Grid *g, double val);

#endif