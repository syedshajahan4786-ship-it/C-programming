#ifndef EXPENSE_H
#define EXPENSE_H

#include "income.h"

#define EXPENSE_CAT_COUNT 9
#define EXPENSE_FILE      "data/expenses.dat"

typedef enum {
    EXP_FOOD = 0,
    EXP_TRANSPORTATION,
    EXP_EDUCATION,
    EXP_SHOPPING,
    EXP_ENTERTAINMENT,
    EXP_HEALTHCARE,
    EXP_ACCOMMODATION,
    EXP_BILLS,
    EXP_OTHER
} ExpenseCategory;

typedef struct {
    int id;
    int user_id;
    double amount;
    ExpenseCategory category;
    char description[MAX_DESC_LEN];
    char date[DATE_STR_LEN]; // YYYY-MM-DD
    int active;
} ExpenseRecord;

typedef struct {
    int id;
    char date[DATE_STR_LEN];
    char type[10]; // "INCOME" or "EXPENSE"
    char category[32];
    char description[MAX_DESC_LEN];
    double amount;
} TransactionItem;

const char *expense_category_name(ExpenseCategory cat);
void expense_print_categories(void);

int expense_add(int user_id);
void expense_view_all(int user_id);
void expense_search_keyword(int user_id);
void expense_filter_by_category(int user_id);
int expense_edit(int user_id);
int expense_delete(int user_id);

void expense_transaction_history(int user_id);

double expense_total_all(int user_id);
double expense_total_for_month(int user_id, const char *year_month);
double expense_total_for_month_category(int user_id, const char *year_month, ExpenseCategory cat);
int expense_count_all(int user_id);
int expense_load_for_user(int user_id, ExpenseRecord **out_arr, int *out_count);

#endif
