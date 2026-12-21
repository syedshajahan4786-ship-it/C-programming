#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "budget.h"

int budget_load_for_month(int user_id, const char *year_month, BudgetPlan *out_plan) {
    memset(out_plan, 0, sizeof(BudgetPlan));
    out_plan->user_id = user_id;
    strncpy(out_plan->year_month, year_month, YM_LEN - 1);
    out_plan->year_month[YM_LEN - 1] = '\0';
    out_plan->monthly_budget = 0.0;
    out_plan->active = 1;

    FILE *fp = fopen(BUDGETS_FILE, "rb");
    if (!fp) return 0;

    BudgetPlan p;
    while (fread(&p, sizeof(BudgetPlan), 1, fp) == 1) {
        if (p.active && p.user_id == user_id && strcmp(p.year_month, year_month) == 0) {
            *out_plan = p;
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

int budget_save_plan(const BudgetPlan *plan) {
    FILE *fp = fopen(BUDGETS_FILE, "rb");
    FILE *tmp = fopen("data/budgets_tmp.dat", "wb");
    if (!tmp) {
        if (fp) fclose(fp);
        return 0;
    }

    int replaced = 0;
    if (fp) {
        BudgetPlan p;
        while (fread(&p, sizeof(BudgetPlan), 1, fp) == 1) {
            if (p.active && p.user_id == plan->user_id && strcmp(p.year_month, plan->year_month) == 0) {
                fwrite(plan, sizeof(BudgetPlan), 1, tmp);
                replaced = 1;
            } else {
                fwrite(&p, sizeof(BudgetPlan), 1, tmp);
            }
        }
        fclose(fp);
    }

    if (!replaced) {
        fwrite(plan, sizeof(BudgetPlan), 1, tmp);
    }

    fclose(tmp);
    remove(BUDGETS_FILE);
    rename("data/budgets_tmp.dat", BUDGETS_FILE);
    return 1;
}

static void prompt_month(char *out_ym) {
    char buf[16];
    do {
        printf("Enter Month (YYYY-MM, e.g., 2026-11): ");
        if (!fgets(buf, sizeof(buf), stdin)) {
            strcpy(out_ym, "2026-11");
            return;
        }
        trim_newline(buf);
        if (!is_valid_month(buf)) {
            printf("\033[1;31m[Error]\033[0m Invalid format. Use YYYY-MM.\n");
        }
    } while (!is_valid_month(buf));
    strncpy(out_ym, buf, YM_LEN - 1);
    out_ym[YM_LEN - 1] = '\0';
}

int budget_set_monthly(int user_id) {
    char ym[YM_LEN];
    double amount = 0.0;

    printf("\n\033[1;36m=== SET MONTHLY BUDGET ===\033[0m\n");
    prompt_month(ym);

    do {
        printf("Enter Monthly Budget Amount (> 0): ");
        if (scanf("%lf", &amount) != 1) {
            printf("\033[1;31m[Error]\033[0m Invalid numeric value.\n");
            clear_stdin_buffer();
            amount = -1.0;
        } else {
            clear_stdin_buffer();
            if (amount <= 0.0) {
                printf("\033[1;31m[Error]\033[0m Budget must be greater than 0.\n");
            }
        }
    } while (amount <= 0.0);

    BudgetPlan plan;
    budget_load_for_month(user_id, ym, &plan);
    plan.monthly_budget = amount;
    plan.active = 1;

    if (budget_save_plan(&plan)) {
        printf("\033[1;32m[Success]\033[0m Monthly budget for %s set to %.2f.\n", ym, amount);
        return 1;
    }
    printf("\033[1;31m[Error]\033[0m Failed to save monthly budget.\n");
    return 0;
}

int budget_set_category(int user_id) {
    char ym[YM_LEN];
    int cat_choice;
    double cat_amt = 0.0;

    printf("\n\033[1;36m=== SET CATEGORY-WISE BUDGET ===\033[0m\n");
    prompt_month(ym);

    expense_print_categories();
    do {
        printf("Select Category (1-%d): ", EXPENSE_CAT_COUNT);
        if (scanf("%d", &cat_choice) != 1) {
            clear_stdin_buffer();
            cat_choice = 0;
        } else {
            clear_stdin_buffer();
        }
    } while (cat_choice < 1 || cat_choice > EXPENSE_CAT_COUNT);

    do {
        printf("Enter budget limit for %s (0 to clear): ", expense_category_name((ExpenseCategory)(cat_choice - 1)));
        if (scanf("%lf", &cat_amt) != 1 || cat_amt < 0.0) {
            printf("\033[1;31m[Error]\033[0m Enter a non-negative amount.\n");
            clear_stdin_buffer();
            cat_amt = -1.0;
        } else {
            clear_stdin_buffer();
        }
    } while (cat_amt < 0.0);

    BudgetPlan plan;
    budget_load_for_month(user_id, ym, &plan);
    plan.category_budget[cat_choice - 1] = cat_amt;
    plan.active = 1;

    if (budget_save_plan(&plan)) {
        printf("\033[1;32m[Success]\033[0m %s budget for %s set to %.2f.\n",
               expense_category_name((ExpenseCategory)(cat_choice - 1)), ym, cat_amt);
        return 1;
    }
    return 0;
}

static void print_util_bar(double pct) {
    int blocks = (int)(pct / 5.0);
    if (blocks < 0) blocks = 0;
    if (blocks > 20) blocks = 20;
    putchar('[');
    for (int i = 0; i < 20; i++) {
        putchar(i < blocks ? '#' : '-');
    }
    printf("] %.1f%%", pct);
}

void budget_check_and_notify(int user_id, const char *year_month, ExpenseCategory changed_cat) {
    BudgetPlan plan;
    if (!budget_load_for_month(user_id, year_month, &plan)) return;

    double spent = expense_total_for_month(user_id, year_month);
    if (plan.monthly_budget > 0.0) {
        double pct = (spent / plan.monthly_budget) * 100.0;
        if (pct > 100.0) {
            printf("\033[1;31m[BUDGET ALERT]\033[0m Monthly budget for %s EXCEEDED! Spent %.2f / %.2f (%.1f%%).\n",
                   year_month, spent, plan.monthly_budget, pct);
        } else if (pct >= 80.0) {
            printf("\033[1;33m[BUDGET WARNING]\033[0m You have used %.1f%% of your %s monthly budget (%.2f / %.2f).\n",
                   pct, year_month, spent, plan.monthly_budget);
        }
    }

    double cat_limit = plan.category_budget[changed_cat];
    if (cat_limit > 0.0) {
        double cat_spent = expense_total_for_month_category(user_id, year_month, changed_cat);
        double cpct = (cat_spent / cat_limit) * 100.0;
        if (cpct > 100.0) {
            printf("\033[1;31m[CATEGORY ALERT]\033[0m %s budget exceeded for %s (%.2f / %.2f, %.1f%%).\n",
                   expense_category_name(changed_cat), year_month, cat_spent, cat_limit, cpct);
        } else if (cpct >= 80.0) {
            printf("\033[1;33m[CATEGORY WARNING]\033[0m %s budget at %.1f%% for %s (%.2f / %.2f).\n",
                   expense_category_name(changed_cat), cpct, year_month, cat_spent, cat_limit);
        }
    }
}

void budget_view_status(int user_id) {
    char ym[YM_LEN];
    printf("\n\033[1;36m=== BUDGET UTILIZATION & ALERTS ===\033[0m\n");
    prompt_month(ym);

    BudgetPlan plan;
    budget_load_for_month(user_id, ym, &plan);

    double m_spent = expense_total_for_month(user_id, ym);
    printf("\nMonth: %s\n", ym);
    printf("Monthly Budget : %.2f\n", plan.monthly_budget);
    printf("Monthly Spent  : %.2f\n", m_spent);
    printf("Remaining      : %.2f\n", plan.monthly_budget - m_spent);

    if (plan.monthly_budget > 0.0) {
        double pct = (m_spent / plan.monthly_budget) * 100.0;
        printf("Utilization    : ");
        print_util_bar(pct);
        putchar('\n');
        if (pct > 100.0) {
            printf("\033[1;31mALERT: Monthly budget exceeded by %.2f!\033[0m\n", m_spent - plan.monthly_budget);
        } else if (pct >= 80.0) {
            printf("\033[1;33mWARNING: Spending has crossed the 80%% threshold!\033[0m\n");
        } else {
            printf("\033[1;32mSTATUS: Within safe budget range.\033[0m\n");
        }
    } else {
        printf("Monthly Budget : Not set yet.\n");
    }

    printf("\n%-15s | %11s | %11s | %11s | %s\n",
           "Category", "Budget", "Spent", "Remaining", "Status");
    printf("----------------+-------------+-------------+-------------+--------------------\n");

    for (int c = 0; c < EXPENSE_CAT_COUNT; c++) {
        double lim = plan.category_budget[c];
        double sp = expense_total_for_month_category(user_id, ym, (ExpenseCategory)c);
        if (lim <= 0.0 && sp <= 0.0) continue;

        double rem = (lim > 0.0) ? (lim - sp) : 0.0;
        const char *status = "No Limit Set";
        if (lim > 0.0) {
            double cpct = (sp / lim) * 100.0;
            if (cpct > 100.0) status = "\033[1;31mEXCEEDED (>100%)\033[0m";
            else if (cpct >= 80.0) status = "\033[1;33mWARNING (>=80%)\033[0m";
            else status = "\033[1;32mOK\033[0m";
        }
        printf("%-15s | %11.2f | %11.2f | %11.2f | %s\n",
               expense_category_name((ExpenseCategory)c), lim, sp, rem, status);
    }
}

double budget_get_monthly_limit(int user_id, const char *year_month) {
    BudgetPlan plan;
    if (budget_load_for_month(user_id, year_month, &plan)) {
        return plan.monthly_budget;
    }
    return 0.0;
}

double budget_get_remaining_monthly(int user_id, const char *year_month) {
    double lim = budget_get_monthly_limit(user_id, year_month);
    double sp = expense_total_for_month(user_id, year_month);
    return lim - sp;
}
