#ifndef INCOME_H
#define INCOME_H

#define INCOME_CAT_COUNT 5
#define MAX_DESC_LEN     80
#define DATE_STR_LEN     12
#define INCOME_FILE      "data/income.dat"

typedef enum {
    INC_SALARY = 0,
    INC_ALLOWANCE,
    INC_FREELANCING,
    INC_BUSINESS,
    INC_OTHER
} IncomeCategory;

typedef struct {
    int id;
    int user_id;
    double amount;
    IncomeCategory category;
    char description[MAX_DESC_LEN];
    char date[DATE_STR_LEN]; // YYYY-MM-DD
    int active;
} IncomeRecord;

const char *income_category_name(IncomeCategory cat);
void income_print_categories(void);

int income_add(int user_id);
void income_view_all(int user_id);
void income_filter_by_category(int user_id);
int income_edit(int user_id);
int income_delete(int user_id);

double income_total_all(int user_id);
double income_total_for_month(int user_id, const char *year_month);
int income_count_all(int user_id);
int income_load_for_user(int user_id, IncomeRecord **out_arr, int *out_count);

#endif