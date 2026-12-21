#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "reports.h"
#include "income.h"
#include "expense.h"
#include "budget.h"
#include "analytics.h"

static void get_current_timestamp(char *buf, size_t len) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    if (tm_info) {
        strftime(buf, len, "%Y-%m-%d %H:%M:%S", tm_info);
    } else {
        snprintf(buf, len, "2026-11-29 00:00:00");
    }
}

static void prompt_ym_for_report(char *ym) {
    do {
        printf("Enter Month (YYYY-MM): ");
        if (!fgets(ym, 8, stdin)) {
            strcpy(ym, "2026-11");
            return;
        }
        trim_newline(ym);
        if (!is_valid_month(ym)) {
            printf("\033[1;31m[Error]\033[0m Use YYYY-MM format.\n");
        }
    } while (!is_valid_month(ym));
}

void report_read_saved_summary(const char *filepath) {
    FILE *fp = fopen(filepath, "r");
    if (!fp) {
        printf("\033[1;31m[Error]\033[0m Could not open report file '%s' for reading.\n", filepath);
        return;
    }
    char line[256];
    printf("\n--- Reading Saved Report (%s) via fscanf ---\n", filepath);
    int lines = 0;
    while (lines < 12 && fscanf(fp, " %255[^\n]", line) == 1) {
        printf("  %s\n", line);
        lines++;
    }
    fclose(fp);
}

void report_generate_monthly_financial(const UserProfile *user, const char *ym, int save_file) {
    MonthlyAnalytics a;
    analytics_compute_month(user->id, ym, &a);
    double bud = budget_get_monthly_limit(user->id, ym);
    char ts[32];
    get_current_timestamp(ts, sizeof(ts));

    char fname[128];
    snprintf(fname, sizeof(fname), "data/report_monthly_%s_u%d.txt", ym, user->id);

    FILE *fp = save_file ? fopen(fname, "w") : NULL;

    printf("\n============================================================\n");
    printf("        MONTHLY FINANCIAL REPORT (%s)\n", ym);
    printf("============================================================\n");
    printf("User: %s (%s) | Generated: %s\n", user->full_name, user->username, ts);
    printf("Monthly Income   : %.2f\n", a.monthly_income);
    printf("Monthly Expenses : %.2f\n", a.monthly_expense);
    printf("Monthly Budget   : %.2f\n", bud);
    printf("Remaining Budget : %.2f\n", bud - a.monthly_expense);
    printf("Net Savings      : %.2f (%.1f%%)\n", a.monthly_savings, a.savings_rate_pct);
    printf("Avg Daily Spend  : %.2f\n", a.avg_daily_expense);
    printf("============================================================\n");

    if (fp) {
        fprintf(fp, "MONTHLY FINANCIAL REPORT (%s)\n", ym);
        fprintf(fp, "User: %s (%s)\nGenerated: %s\n", user->full_name, user->username, ts);
        fprintf(fp, "Monthly Income: %.2f\n", a.monthly_income);
        fprintf(fp, "Monthly Expenses: %.2f\n", a.monthly_expense);
        fprintf(fp, "Monthly Budget: %.2f\n", bud);
        fprintf(fp, "Remaining Budget: %.2f\n", bud - a.monthly_expense);
        fprintf(fp, "Net Savings: %.2f (%.1f%%)\n", a.monthly_savings, a.savings_rate_pct);
        fprintf(fp, "Average Daily Expense: %.2f\n", a.avg_daily_expense);
        fclose(fp);
        printf("\033[1;32m[Success]\033[0m Report saved to '%s'.\n", fname);
    }
}

void report_generate_income(const UserProfile *user, int save_file) {
    IncomeRecord *arr = NULL;
    int count = 0;
    income_load_for_user(user->id, &arr, &count);

    char fname[128];
    snprintf(fname, sizeof(fname), "data/report_income_u%d.txt", user->id);
    FILE *fp = save_file ? fopen(fname, "w") : NULL;

    printf("\n=== INCOME REPORT (%s) ===\n", user->username);
    if (fp) fprintf(fp, "INCOME REPORT - User: %s\nID,Date,Category,Description,Amount\n", user->username);

    double total = 0.0;
    for (int i = 0; i < count; i++) {
        printf("#%d | %s | %-12s | %-25s | %.2f\n",
               arr[i].id, arr[i].date, income_category_name(arr[i].category),
               arr[i].description, arr[i].amount);
        if (fp) {
            fprintf(fp, "%d,%s,%s,\"%s\",%.2f\n",
                    arr[i].id, arr[i].date, income_category_name(arr[i].category),
                    arr[i].description, arr[i].amount);
        }
        total += arr[i].amount;
    }
    printf("Total Income Records: %d | Total Amount: %.2f\n", count, total);
    if (fp) {
        fprintf(fp, "TOTAL,, , ,%.2f\n", total);
        fclose(fp);
        printf("\033[1;32m[Success]\033[0m Saved income report to '%s'.\n", fname);
    }
    free(arr);
}

void report_generate_expense(const UserProfile *user, int save_file) {
    ExpenseRecord *arr = NULL;
    int count = 0;
    expense_load_for_user(user->id, &arr, &count);

    char fname[128];
    snprintf(fname, sizeof(fname), "data/report_expense_u%d.txt", user->id);
    FILE *fp = save_file ? fopen(fname, "w") : NULL;

    printf("\n=== EXPENSE REPORT (%s) ===\n", user->username);
    if (fp) fprintf(fp, "EXPENSE REPORT - User: %s\nID,Date,Category,Description,Amount\n", user->username);

    double total = 0.0;
    for (int i = 0; i < count; i++) {
        printf("#%d | %s | %-14s | %-25s | %.2f\n",
               arr[i].id, arr[i].date, expense_category_name(arr[i].category),
               arr[i].description, arr[i].amount);
        if (fp) {
            fprintf(fp, "%d,%s,%s,\"%s\",%.2f\n",
                    arr[i].id, arr[i].date, expense_category_name(arr[i].category),
                    arr[i].description, arr[i].amount);
        }
        total += arr[i].amount;
    }
    printf("Total Expense Records: %d | Total Amount: %.2f\n", count, total);
    if (fp) {
        fprintf(fp, "TOTAL,, , ,%.2f\n", total);
        fclose(fp);
        printf("\033[1;32m[Success]\033[0m Saved expense report to '%s'.\n", fname);
    }
    free(arr);
}

void report_generate_budget_utilization(const UserProfile *user, const char *ym, int save_file) {
    BudgetPlan plan;
    budget_load_for_month(user->id, ym, &plan);
    double spent = expense_total_for_month(user->id, ym);
    double util = (plan.monthly_budget > 0.0) ? (spent / plan.monthly_budget) * 100.0 : 0.0;

    char fname[128];
    snprintf(fname, sizeof(fname), "data/report_budget_%s_u%d.txt", ym, user->id);
    FILE *fp = save_file ? fopen(fname, "w") : NULL;

    printf("\n=== BUDGET UTILIZATION REPORT (%s) ===\n", ym);
    printf("Monthly Budget : %.2f\n", plan.monthly_budget);
    printf("Actual Spent   : %.2f\n", spent);
    printf("Remaining      : %.2f\n", plan.monthly_budget - spent);
    printf("Utilization    : %.1f%%\n", util);

    if (fp) {
        fprintf(fp, "BUDGET UTILIZATION REPORT (%s)\n", ym);
        fprintf(fp, "Monthly Budget: %.2f\n", plan.monthly_budget);
        fprintf(fp, "Actual Spent: %.2f\n", spent);
        fprintf(fp, "Remaining: %.2f\n", plan.monthly_budget - spent);
        fprintf(fp, "Utilization: %.1f%%\n", util);
        for (int c = 0; c < EXPENSE_CAT_COUNT; c++) {
            double cspent = expense_total_for_month_category(user->id, ym, (ExpenseCategory)c);
            fprintf(fp, "Category %s: Budget=%.2f, Spent=%.2f\n",
                    expense_category_name((ExpenseCategory)c), plan.category_budget[c], cspent);
        }
        fclose(fp);
        printf("\033[1;32m[Success]\033[0m Saved budget report to '%s'.\n", fname);
    }
}

void report_generate_savings(const UserProfile *user, const char *ym, int save_file) {
    MonthlyAnalytics a;
    analytics_compute_month(user->id, ym, &a);

    char fname[128];
    snprintf(fname, sizeof(fname), "data/report_savings_%s_u%d.txt", ym, user->id);
    FILE *fp = save_file ? fopen(fname, "w") : NULL;

    printf("\n=== SAVINGS REPORT (%s) ===\n", ym);
    printf("Income       : %.2f\n", a.monthly_income);
    printf("Expenses     : %.2f\n", a.monthly_expense);
    printf("Net Savings  : %.2f\n", a.monthly_savings);
    printf("Savings Rate : %.1f%%\n", a.savings_rate_pct);

    if (fp) {
        fprintf(fp, "SAVINGS REPORT (%s)\n", ym);
        fprintf(fp, "Income: %.2f\n", a.monthly_income);
        fprintf(fp, "Expenses: %.2f\n", a.monthly_expense);
        fprintf(fp, "Net Savings: %.2f\n", a.monthly_savings);
        fprintf(fp, "Savings Rate: %.1f%%\n", a.savings_rate_pct);
        fclose(fp);
        printf("\033[1;32m[Success]\033[0m Saved savings report to '%s'.\n", fname);
    }
}

void reports_menu(const UserProfile *user) {
    int ch = -1;
    char ym[8];
    char save_ans[8];
    int save_file = 0;

    do {
        printf("\n\033[1;36m=== REPORT GENERATION MODULE ===\033[0m\n");
        printf("1. Monthly Financial Report\n");
        printf("2. Income Report\n");
        printf("3. Expense Report\n");
        printf("4. Budget Utilisation Report\n");
        printf("5. Savings Report\n");
        printf("6. Inspect Saved Monthly Report File (via fscanf)\n");
        printf("0. Back to Main Menu\n");
        printf("Enter choice: ");

        if (scanf("%d", &ch) != 1) {
            printf("\033[1;31m[Error]\033[0m Invalid input.\n");
            clear_stdin_buffer();
            ch = -1;
            continue;
        }
        clear_stdin_buffer();

        if (ch >= 1 && ch <= 5) {
            printf("Save report to file in data/? (y/n): ");
            save_file = 0;
            if (fgets(save_ans, sizeof(save_ans), stdin) && (save_ans[0] == 'y' || save_ans[0] == 'Y')) {
                save_file = 1;
            }
        }

        switch (ch) {
            case 1:
                prompt_ym_for_report(ym);
                report_generate_monthly_financial(user, ym, save_file);
                break;
            case 2:
                report_generate_income(user, save_file);
                break;
            case 3:
                report_generate_expense(user, save_file);
                break;
            case 4:
                prompt_ym_for_report(ym);
                report_generate_budget_utilization(user, ym, save_file);
                break;
            case 5:
                prompt_ym_for_report(ym);
                report_generate_savings(user, ym, save_file);
                break;
            case 6: {
                char path[160];
                prompt_ym_for_report(ym);
                snprintf(path, sizeof(path), "data/report_monthly_%s_u%d.txt", ym, user->id);
                report_read_saved_summary(path);
                break;
            }
            case 0:
                break;
            default:
                printf("\033[1;31m[Error]\033[0m Select between 0 and 6.\n");
        }
    } while (ch != 0);
}
