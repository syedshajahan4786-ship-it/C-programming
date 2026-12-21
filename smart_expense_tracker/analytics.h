#ifndef ANALYTICS_H
#define ANALYTICS_H

#include "expense.h"

typedef struct {
    char year_month[8];
    double monthly_income;
    double monthly_expense;
    double monthly_savings;
    double savings_rate_pct;
    double avg_daily_expense;
    ExpenseCategory top_category;
    double top_category_amount;
    double category_totals[EXPENSE_CAT_COUNT];
} MonthlyAnalytics;

void analytics_compute_month(int user_id, const char *year_month, MonthlyAnalytics *out);
void analytics_display_report(int user_id);
void analytics_smart_insights(int user_id);

#endif
