#ifndef BUDGET_H
#define BUDGET_H

#include "expense.h"

#define BUDGETS_FILE "data/budgets.dat"
#define YM_LEN       8

typedef struct {
    int user_id;
    char year_month[YM_LEN]; // "YYYY-MM"
    double monthly_budget;
    double category_budget[EXPENSE_CAT_COUNT]; // 0.0 means unset
    int active;
} BudgetPlan;

int budget_load_for_month(int user_id, const char *year_month, BudgetPlan *out_plan);
int budget_save_plan(const BudgetPlan *plan);

int budget_set_monthly(int user_id);
int budget_set_category(int user_id);
void budget_view_status(int user_id);
void budget_check_and_notify(int user_id, const char *year_month, ExpenseCategory changed_cat);

double budget_get_monthly_limit(int user_id, const char *year_month);
double budget_get_remaining_monthly(int user_id, const char *year_month);

#endif
