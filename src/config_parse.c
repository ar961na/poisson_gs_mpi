#include "config_parse.h"
#include "cJSON.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/**
 * @brief Безопасно извлекает double из JSON-поля или возвращает значение по умолчанию.
 */
static double get_double_or(cJSON *parent, const char *key, double def)
{
    cJSON *item = cJSON_GetObjectItem(parent, key);
    if (item && cJSON_IsNumber(item))
        return item->valuedouble;
    return def;
}

/**
 * @brief Разбирает один блок граничных условий.
 */
static int parse_boundary(cJSON *item, Config *cfg, int idx)
{
    if (!item)
        return 0;
    cJSON *type = cJSON_GetObjectItem(item, "type");
    if (!type || !cJSON_IsString(type))
        return 0;

    if (strcmp(type->valuestring, "linear") == 0)
    {
        cfg->bc[idx].type = BC_LINEAR;
        cfg->bc[idx].coeff_a = get_double_or(item, "coeff_a", 0.0);
        cfg->bc[idx].coeff_b = get_double_or(item, "coeff_b", 0.0);
    }
    else if (strcmp(type->valuestring, "linear_y") == 0)
    {
        cfg->bc[idx].type = BC_LINEAR_Y;
        cfg->bc[idx].coeff_a = get_double_or(item, "coeff_a", 0.0);
        cfg->bc[idx].coeff_b = get_double_or(item, "coeff_b", 0.0);
    }
    else if (strcmp(type->valuestring, "constant") == 0)
    {
        cfg->bc[idx].type = BC_CONSTANT;
        cfg->bc[idx].coeff_a = get_double_or(item, "value", 0.0);
    }
    return 1;
}

/**
 * @brief Читает JSON-файл и заполняет структуру Config.
 */
int parse_config(const char *filename, Config *cfg)
{
    // --- обнуляем всю структуру ---
    memset(cfg, 0, sizeof(Config));

    FILE *f = fopen(filename, "r");
    if (!f)
        return -1;
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *data = (char *)malloc(len + 1);
    if (!data)
    {
        fclose(f);
        return -1;
    }
    fread(data, 1, len, f);
    data[len] = 0;
    fclose(f);

    cJSON *root = cJSON_Parse(data);
    free(data);
    if (!root)
        return -2;

    // Домен
    cJSON *domain = cJSON_GetObjectItem(root, "domain");
    if (domain)
    {
        cfg->xmin = get_double_or(domain, "xmin", 0.0);
        cfg->xmax = get_double_or(domain, "xmax", 1.0);
        cfg->ymin = get_double_or(domain, "ymin", 0.0);
        cfg->ymax = get_double_or(domain, "ymax", 1.0);
    }

    // Сетка
    cJSON *grid = cJSON_GetObjectItem(root, "grid");
    if (grid)
    {
        cfg->N = (int)get_double_or(grid, "N", 200);
        cfg->eps = get_double_or(grid, "eps", 0.1);
    }

    // Уравнение
    cJSON *eq = cJSON_GetObjectItem(root, "equation");
    if (eq)
    {
        cJSON *rhs_type = cJSON_GetObjectItem(eq, "rhs_type");
        if (rhs_type && cJSON_IsString(rhs_type))
        {
            if (strcmp(rhs_type->valuestring, "zero") == 0)
                cfg->rhs_type = RHS_ZERO;
            else if (strcmp(rhs_type->valuestring, "constant") == 0)
            {
                cfg->rhs_type = RHS_CONSTANT;
                cfg->rhs_value = get_double_or(eq, "value", 0.0);
            }
            else if (strcmp(rhs_type->valuestring, "function") == 0)
            {
                cfg->rhs_type = RHS_FUNCTION;
                cJSON *expr = cJSON_GetObjectItem(eq, "expression");
                if (expr && cJSON_IsString(expr))
                    strncpy(cfg->rhs_expr, expr->valuestring, sizeof(cfg->rhs_expr) - 1);
            }
        }
    }

    // Граничные условия
    cJSON *bnd = cJSON_GetObjectItem(root, "boundaries");
    if (bnd)
    {
        parse_boundary(cJSON_GetObjectItem(bnd, "bottom"), cfg, 0);
        parse_boundary(cJSON_GetObjectItem(bnd, "top"), cfg, 1);
        parse_boundary(cJSON_GetObjectItem(bnd, "left"), cfg, 2);
        parse_boundary(cJSON_GetObjectItem(bnd, "right"), cfg, 3);
    }

    // Начальное приближение
    cJSON *init = cJSON_GetObjectItem(root, "initial");
    if (init)
    {
        cJSON *itype = cJSON_GetObjectItem(init, "type");
        if (itype && cJSON_IsString(itype))
        {
            if (strcmp(itype->valuestring, "random") == 0)
            {
                cfg->initial.is_random = 1;
                cJSON *range = cJSON_GetObjectItem(init, "range");
                if (range && cJSON_IsArray(range) && cJSON_GetArraySize(range) == 2)
                {
                    cfg->initial.a = cJSON_GetArrayItem(range, 0)->valuedouble;
                    cfg->initial.b = cJSON_GetArrayItem(range, 1)->valuedouble;
                }
                else
                {
                    cfg->initial.a = 0.0;
                    cfg->initial.b = 1.0;
                }
            }
            else
            {
                cfg->initial.is_random = 0;
                cfg->initial.value = get_double_or(init, "value", 0.0);
            }
        }
    }

    // Вывод
    cJSON *out = cJSON_GetObjectItem(root, "output");
    if (out)
    {
        cJSON *sf = cJSON_GetObjectItem(out, "solution_file");
        if (sf && cJSON_IsString(sf))
            strncpy(cfg->solution_file, sf->valuestring, sizeof(cfg->solution_file) - 1);
        cfg->save_every = (int)get_double_or(out, "save_every", 0);
    }

    cJSON_Delete(root);
    return 0;
}