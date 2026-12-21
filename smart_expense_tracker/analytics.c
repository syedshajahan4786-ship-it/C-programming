#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "analytics.h"
#include "income.h"
#include "expense.h"
#include "budget.h"
#include "user.h"

static void prev_year_month(const char *ym, char *out_prev) {
    int y = 2026, m = 1;
    if (sscanf(ym, "%d-%d", &y, &m) == 2) {
        m--;
        if (m < 1) {
            m = 12;
            y--;
        }
        snprintf(out_prev, 8, "%04d-%02d", y, m);
    } else {
        strcpy(out_prev, ym);
    }
}

void analytics_compute_month(int user_id, const char *year_month, MonthlyAnalytics *out) {
    memset(out, 0, sizeof(MonthlyAnalytics));
    strncpy(out->year_month, year_month, 7);
    out->year_month[7] = '\0';

    out->monthly_income = income_total_for_month(user_id, year_month);
    out->monthly_expense = expense_total_for_month(user_id, year_month);
    out->monthly_savings = out->monthly_income - out->monthly_expense;

    if (out->monthly_income > 0.0) {
        out->savings_rate_pct = (out->monthly_savings / out->monthly_income) * 100.0;
    } else {
        out->savings_rate_pct = 0.0;
    }

    int y = 2026, m = 1;
    int days = 30;
    if (sscanf(year_month, "%d-%d", &y, &m) == 2) {
        days = days_in_month_calc(y, m);
    }
    out->avg_daily_expense = (days > 0) ? (out->monthly_expense / (double)days) : 0.0;

    out->top_category = EXP_OTHER;
    out->top_category_amount = 0.0;

    for (int c = 0; c < EXPENSE_CAT_COUNT; c++) {
        double c_sum = expense_total_for_month_category(user_id, year_month, (ExpenseCategory)c);
        out->category_totals[c] = c_sum;
        if (c_sum > out->top_category_amount) {
            out->top_category_amount = c_sum;
            out->top_category = (ExpenseCategory)c;
        }
    }
}

void analytics_display_report(int user_id) {
    char ym[8];
    printf("\n\033[1;36m=== FINANCIAL ANALYTICS ===\033[0m\n");
    do {
        printf("Enter Month to Analyze (YYYY-MM): ");
        if (!fgets(ym, sizeof(ym), stdin)) return;
        trim_newline(ym);
        if (!is_valid_month(ym)) {
            printf("\033[1;31m[Error]\033[0m Invalid format. Use YYYY-MM.\n");
        }
    } while (!is_valid_month(ym));

    MonthlyAnalytics a;
    analytics_compute_month(user_id, ym, &a);

    printf("\n+--------------------------------------------------+\n");
    printf("|       FINANCIAL ANALYTICS SUMMARY (%s)        |\n", a.year_month);
    printf("+--------------------------------------------------+\n");
    printf("Total Monthly Income    : %12.2f\n", a.monthly_income);
    printf("Total Monthly Expenses  : %12.2f\n", a.monthly_expense);
    printf("Monthly Savings         : %12.2f\n", a.monthly_savings);
    printf("Savings Rate            : %11.1f%%\n", a.savings_rate_pct);
    printf("Average Daily Expense   : %12.2f\n", a.avg_daily_expense);
    if (a.top_category_amount > 0.0) {
        printf("Highest Spending Cat.   : %s (%.2f)\n",
               expense_category_name(a.top_category), a.top_category_amount);
    } else {
        printf("Highest Spending Cat.   : None (No expenses)\n");
    }

    /* Visual Income vs Expense comparison */
    double max_val = fmax(a.monthly_income, a.monthly_expense);
    int inc_bars = (max_val > 0.0) ? (int)((a.monthly_income / max_val) * 25.0) : 0;
    int exp_bars = (max_val > 0.0) ? (int)((a.monthly_expense / max_val) * 25.0) : 0;

    printf("\n--- Income vs. Expense Comparison ---\n");
    printf("Income  : [");
    for (int i = 0; i < 25; i++) putchar(i < inc_bars ? '+' : ' ');
    printf("] %.2f\n", a.monthly_income);

    printf("Expense : [");
    for (int i = 0; i < 25; i++) putchar(i < exp_bars ? '-' : ' ');
    printf("] %.2f\n", a.monthly_expense);

    printf("\n--- Category-Wise Expenditure (%s) ---\n", a.year_month);
    printf("%-16s | %11s | %7s | Bar\n", "Category", "Spent", "Share");
    printf("-----------------+-------------+---------+-------------------------\n");
    for (int c = 0; c < EXPENSE_CAT_COUNT; c++) {
        double share = (a.monthly_expense > 0.0) ? (a.category_totals[c] / a.monthly_expense) * 100.0 : 0.0;
        int b = (int)(share / 4.0);
        if (b > 25) b = 25;
        printf("%-16s | %11.2f | %6.1f%% | ",
               expense_category_name((ExpenseCategory)c), a.category_totals[c], share);
        for (int k = 0; k < b; k++) putchar('*');
        putchar('\n');
    }
}

void analytics_smart_insights(int user_id) {
    char ym[8];
    printf("\n\033[1;36m=== SMART FINANCIAL INSIGHTS ===\033[0m\n");
    do {
        printf("Enter Target Month (YYYY-MM): ");
        if (!fgets(ym, sizeof(ym), stdin)) return;
        trim_newline(ym);
        if (!is_valid_month(ym)) {
            printf("\033[1;31m[Error]\033[0m Invalid format. Use YYYY-MM.\n");
        }
    } while (!is_valid_month(ym));

    MonthlyAnalytics cur;
    analytics_compute_month(user_id, ym, &cur);

    char prev_ym[8];
    prev_year_month(ym, prev_ym);
    MonthlyAnalytics prev;
    analytics_compute_month(user_id, prev_ym, &prev);

    double budget_lim = budget_get_monthly_limit(user_id, ym);

    printf("\nData-Driven Insights for %s:\n", ym);
    int insight_num = 1;

    if (cur.monthly_expense == 0.0 && cur.monthly_income == 0.0) {
        printf("  %d. No income or expense transactions recorded in %s.\n", insight_num++, ym);
        return;
    }

    if (cur.top_category_amount > 0.0 && cur.monthly_expense > 0.0) {
        double top_share = (cur.top_category_amount / cur.monthly_expense) * 100.0;
        printf("  %d. Highest spending category is '%s' at %.2f (%.1f%% of monthly expenses).\n",
               insight_num++, expense_category_name(cur.top_category),
               cur.top_category_amount, top_share);
    }

    printf("  %d. Average daily expenditure in %s is %.2f per day.\n",
           insight_num++, ym, cur.avg_daily_expense);

    if (prev.monthly_expense > 0.0) {
        double diff = cur.monthly_expense - prev.monthly_expense;
        double pct_change = (diff / prev.monthly_expense) * 100.0;
        if (diff > 0.0) {
            printf("  %d. \033[1;33mMonthly spending increased by %.2f (+%.1f%%)\033[0m compared to %s (%.2f).\n",
                   insight_num++, diff, pct_change, prev_ym, prev.monthly_expense);
        } else if (diff < 0.0) {
            printf("  %d. \033[1;32mMonthly spending decreased by %.2f (%.1f%%)\033[0m compared to %s (%.2f).\n",
                   insight_num++, fabs(diff), pct_change, prev_ym, prev.monthly_expense);
        } else {
            printf("  %d. Monthly spending is unchanged compared to %s (%.2f).\n",
                   insight_num++, prev_ym, prev.monthly_expense);
        }
    }

    if (cur.monthly_income > 0.0) {
        if (cur.monthly_savings >= 0.0) {
            printf("  %d. Net savings for %s: %.2f (%.1f%% of monthly income).\n",
                   insight_num++, ym, cur.monthly_savings, cur.savings_rate_pct);
        } else {
            printf("  %d. \033[1;31mDeficit alert:\033[0m Expenses exceed income by %.2f in %s.\n",
                   insight_num++, fabs(cur.monthly_savings), ym);
        }
    }

    if (budget_lim > 0.0) {
        double util = (cur.monthly_expense / budget_lim) * 100.0;
        if (util > 100.0) {
            printf("  %d. \033[1;31mBudget exceeded warning:\033[0m Spent %.2f against a %.2f budget (%.1f%% utilized).\n",
                   insight_num++, cur.monthly_expense, budget_lim, util);
        } else if (util >= 80.0) {
            printf("  %d. \033[1;33mHigh budget utilization:\033[0m %.1f%% of monthly budget used (%.2f remaining).\n",
                   insight_num++, util, budget_lim - cur.monthly_expense);
        } else {
            printf("  %d. Budget utilization is healthy at %.1f%% (%.2f remaining).\n",
                   insight_num++, util, budget_lim - cur.monthly_expense);
        }
    }
}
