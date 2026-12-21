#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <direct.h>
    #define MAKE_DIR(dir) _mkdir(dir)
#else
    #include <sys/stat.h>
    #include <sys/types.h>
    #define MAKE_DIR(dir) mkdir(dir, 0755)
#endif

#include "user.h"
#include "income.h"
#include "expense.h"
#include "budget.h"
#include "analytics.h"
#include "reports.h"

static void ensure_data_directory(void) {
    MAKE_DIR("data");
}

static void get_current_ym(char *ym_out, size_t len) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    if (tm_info) {
        strftime(ym_out, len, "%Y-%m", tm_info);
    } else {
        snprintf(ym_out, len, "2026-11");
    }
}

static void display_dashboard(const UserProfile *user) {
    char cur_ym[8];
    get_current_ym(cur_ym, sizeof(cur_ym));

    double total_inc = income_total_all(user->id);
    double total_exp = expense_total_all(user->id);
    double cur_bal = total_inc - total_exp;

    double m_budget = budget_get_monthly_limit(user->id, cur_ym);
    double m_spent = expense_total_for_month(user->id, cur_ym);
    double rem_budget = m_budget - m_spent;
    int tx_count = income_count_all(user->id) + expense_count_all(user->id);

    printf("\n\033[1;34m====================================================================\033[0m\n");
    printf("\033[1;37m SMART EXPENSE TRACKER & BUDGET MANAGEMENT SYSTEM (AIDS - C) \033[0m\n");
    printf(" User: \033[1;36m%s (@%s)\033[0m | Active Month: \033[1;36m%s\033[0m\n",
           user->full_name, user->username, cur_ym);
    printf("\033[1;34m====================================================================\033[0m\n");
    printf("  Total Income       : \033[1;32m%12.2f\033[0m   |  Monthly Budget (%s) : %12.2f\n",
           total_inc, cur_ym, m_budget);
    printf("  Total Expenses     : \033[1;33m%12.2f\033[0m   |  Remaining Budget      : %12.2f\n",
           total_exp, rem_budget);
    printf("  Current Balance    : %12.2f   |  Total Transactions    : %12d\n",
           cur_bal, tx_count);
    printf("\033[1;34m====================================================================\033[0m\n");
}

static void income_submenu(int user_id) {
    int ch = -1;
    do {
        printf("\n\033[1;36m--- INCOME MANAGEMENT ---\033[0m\n");
        printf("1. Add Income\n");
        printf("2. View All Income\n");
        printf("3. Filter Income by Category\n");
        printf("4. Edit Income\n");
        printf("5. Delete Income\n");
        printf("0. Back to Main Menu\n");
        printf("Choice: ");
        if (scanf("%d", &ch) != 1) {
            printf("\033[1;31m[Error]\033[0m Invalid input.\n");
            clear_stdin_buffer();
            ch = -1;
            continue;
        }
        clear_stdin_buffer();

        switch (ch) {
            case 1: income_add(user_id); break;
            case 2: income_view_all(user_id); break;
            case 3: income_filter_by_category(user_id); break;
            case 4: income_edit(user_id); break;
            case 5: income_delete(user_id); break;
            case 0: break;
            default: printf("\033[1;31m[Error]\033[0m Choose 0-5.\n");
        }
    } while (ch != 0);
}

static void expense_submenu(int user_id) {
    int ch = -1;
    do {
        printf("\n\033[1;36m--- EXPENSE MANAGEMENT ---\033[0m\n");
        printf("1. Add Expense\n");
        printf("2. View All Expenses\n");
        printf("3. Search Expenses by Keyword\n");
        printf("4. Filter Expenses by Category\n");
        printf("5. Edit Expense\n");
        printf("6. Delete Expense\n");
        printf("0. Back to Main Menu\n");
        printf("Choice: ");
        if (scanf("%d", &ch) != 1) {
            printf("\033[1;31m[Error]\033[0m Invalid input.\n");
            clear_stdin_buffer();
            ch = -1;
            continue;
        }
        clear_stdin_buffer();

        switch (ch) {
            case 1: expense_add(user_id); break;
            case 2: expense_view_all(user_id); break;
            case 3: expense_search_keyword(user_id); break;
            case 4: expense_filter_by_category(user_id); break;
            case 5: expense_edit(user_id); break;
            case 6: expense_delete(user_id); break;
            case 0: break;
            default: printf("\033[1;31m[Error]\033[0m Choose 0-6.\n");
        }
    } while (ch != 0);
}

static void budget_submenu(int user_id) {
    int ch = -1;
    do {
        printf("\n\033[1;36m--- BUDGET MANAGEMENT ---\033[0m\n");
        printf("1. Set Monthly Budget\n");
        printf("2. Set Category-Wise Budget\n");
        printf("3. View Budget Utilization & Alerts\n");
        printf("0. Back to Main Menu\n");
        printf("Choice: ");
        if (scanf("%d", &ch) != 1) {
            printf("\033[1;31m[Error]\033[0m Invalid input.\n");
            clear_stdin_buffer();
            ch = -1;
            continue;
        }
        clear_stdin_buffer();

        switch (ch) {
            case 1: budget_set_monthly(user_id); break;
            case 2: budget_set_category(user_id); break;
            case 3: budget_view_status(user_id); break;
            case 0: break;
            default: printf("\033[1;31m[Error]\033[0m Choose 0-3.\n");
        }
    } while (ch != 0);
}

int main(void) {
    ensure_data_directory();

    UserProfile active_user;
    memset(&active_user, 0, sizeof(UserProfile));
    int logged_in = 0;

    while (!logged_in) {
        int auth_choice = -1;
        printf("\n\033[1;36m============================================================\033[0m\n");
        printf("   SMART EXPENSE TRACKER & BUDGET MANAGEMENT SYSTEM (C)\n");
        printf("   Saveetha Engineering University - Dept. of AIDS\n");
        printf("\033[1;36m============================================================\033[0m\n");
        printf("1. Login\n");
        printf("2. Register New User\n");
        printf("0. Exit Application\n");
        printf("Select option: ");

        if (scanf("%d", &auth_choice) != 1) {
            printf("\033[1;31m[Error]\033[0m Please enter a valid number.\n");
            clear_stdin_buffer();
            continue;
        }
        clear_stdin_buffer();

        if (auth_choice == 1) {
            if (user_login(&active_user)) {
                logged_in = 1;
            }
        } else if (auth_choice == 2) {
            if (user_register(&active_user)) {
                logged_in = 1;
            }
        } else if (auth_choice == 0) {
            printf("Goodbye!\n");
            return 0;
        } else {
            printf("\033[1;31m[Error]\033[0m Invalid option.\n");
        }
    }

    int main_choice = -1;
    do {
        display_dashboard(&active_user);
        printf(" 1. Income Management          2. Expense Management\n");
        printf(" 3. Budget Management          4. Financial Analytics\n");
        printf(" 5. Smart Insights             6. Transaction History\n");
        printf(" 7. Report Generation          8. User Profile Settings\n");
        printf(" 0. Logout & Exit\n");
        printf("--------------------------------------------------------------------\n");
        printf("Enter your choice: ");

        if (scanf("%d", &main_choice) != 1) {
            printf("\033[1;31m[Error]\033[0m Invalid input. Enter a number (0-8).\n");
            clear_stdin_buffer();
            main_choice = -1;
            continue;
        }
        clear_stdin_buffer();

        switch (main_choice) {
            case 1:
                income_submenu(active_user.id);
                break;
            case 2:
                expense_submenu(active_user.id);
                break;
            case 3:
                budget_submenu(active_user.id);
                break;
            case 4:
                analytics_display_report(active_user.id);
                break;
            case 5:
                analytics_smart_insights(active_user.id);
                break;
            case 6:
                expense_transaction_history(active_user.id);
                break;
            case 7:
                reports_menu(&active_user);
                break;
            case 8:
                user_edit_profile(&active_user);
                break;
            case 0:
                printf("\n\033[1;32mSession ended. All records saved in data/.\033[0m\n");
                break;
            default:
                printf("\033[1;31m[Error]\033[0m Invalid choice. Select 0 to 8.\n");
        }
    } while (main_choice != 0);

    return 0;
}