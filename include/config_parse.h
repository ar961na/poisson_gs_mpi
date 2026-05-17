/**
 * @file config_parse.h
 * @brief Парсинг JSON-конфигурации задачи.
 */

#ifndef CONFIG_PARSE_H
#define CONFIG_PARSE_H

/** Тип правой части */
typedef enum
{
    RHS_ZERO,
    RHS_CONSTANT,
    RHS_FUNCTION
} RHSType;

/** Тип граничного условия (линейное по x, линейное по y, константа) */
typedef enum
{
    BC_LINEAR,
    BC_LINEAR_Y,
    BC_CONSTANT
} BCType;

/**
 * @struct Config
 * @brief Все параметры задачи, считанные из JSON-файла.
 */
typedef struct
{
    double xmin, xmax, ymin, ymax; ///< Границы области
    int N;                         ///< Размер сетки
    double eps;                    ///< Требуемая точность

    RHSType rhs_type;   ///< Тип правой части
    double rhs_value;   ///< Константное значение (если RHS_CONSTANT)
    char rhs_expr[256]; ///< Строка с выражением для правой части (если RHS_FUNCTION)

    struct
    {
        BCType type;             ///< Тип граничного условия
        double coeff_a, coeff_b; ///< Коэффициенты для линейных условий
    } bc[4];                     ///< Индексы: 0-низ, 1-верх, 2-лево, 3-право

    struct
    {
        int is_random; ///< 1 – случайное начальное приближение
        double a, b;   ///< Диапазон для случайного
        double value;  ///< Константное значение (если не random)
    } initial;

    char solution_file[256]; ///< Имя файла для записи решения
    int save_every;          ///< Частота сохранения (0 – только в конце)
} Config;

/**
 * @brief Парсит JSON-файл с конфигурацией.
 * @param filename Путь к JSON-файлу.
 * @param cfg Указатель на структуру для заполнения.
 * @return 0 при успехе, -1 при ошибке чтения, -2 при ошибке разбора.
 */
int parse_config(const char *filename, Config *cfg);

#endif