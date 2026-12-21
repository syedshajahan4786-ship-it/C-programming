#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "income.h"


static const char *INCOME_CATS[INCOME_CAT_COUNT] = {
    "Salary",
    "Allowance",
    "Freelancing",
    "Business",
    "Other"
};

const char *income_category_name(IncomeCategory cat) {
    if (cat < 0 || cat >= INCOME_CAT_COUNT) return "Other";
    return INCOME_CATS[cat];
}

void income_print_categories(void) {
    for (int i = 0; i < INCOME_CAT_COUNT; i++) {
        printf("  %d. %s\n", i + 1, INCOME_CATS[i]);
    }
}

static int prompt_income_category(void) {
    int c;
    printf("Select Income Category:\n");
    income_print_categories();
    do {
        printf("Choice (1-%d): ", INCOME_CAT_COUNT);
        if (scanf("%d", &c) != 1) {
            printf("\033[1;31m[Error]\033[0m Invalid input.\n");
            clear_stdin_buffer();
            c = 0;
        } else {
            clear_stdin_buffer();
            if (c < 1 || c > INCOME_CAT_COUNT) {
                printf("\033[1;31m[Error]\033[0m Choose between 1 and %d.\n", INCOME_CAT_COUNT);
            }
        }
    } while (c < 1 || c > INCOME_CAT_COUNT);
    return c - 1;
}

static double prompt_positive_amount(const char *label) {
    double amt = 0.0;
    do {
        printf("%s: ", label);
        if (scanf("%lf", &amt) != 1) {
            printf("\033[1;31m[Error]\033[0m Please enter a numeric amount.\n");
            clear_stdin_buffer();
            amt = -1.0;
        } else {
            clear_stdin_buffer();
            if (amt <= 0.0 || amt > 1e12) {
                printf("\033[1;31m[Error]\033[0m Amount must be greater than 0 and reasonable.\n");
                amt = -1.0;
            }
        }
    } while (amt <= 0.0);
    return amt;
}

static void prompt_valid_date(char *out_date) {
    char buf[32];
    do {
        printf("Date (YYYY-MM-DD): ");
        if (!fgets(buf, sizeof(buf), stdin)) {
            strcpy(out_date, "2026-01-01");
            return;
        }
        trim_newline(buf);
        if (!is_valid_date(buf)) {
            printf("\033[1;31m[Error]\033[0m Invalid date. Use YYYY-MM-DD (e.g., 2026-11-29).\n");
        }
    } while (!is_valid_date(buf));
    strncpy(out_date, buf, DATE_STR_LEN - 1);
    out_date[DATE_STR_LEN - 1] = '\0';
}

static int next_income_id(void) {
    FILE *fp = fopen(INCOME_FILE, "rb");
    if (!fp) return 1;
    IncomeRecord rec;
    int max_id = 0;
    while (fread(&rec, sizeof(IncomeRecord), 1, fp) == 1) {
        if (rec.id > max_id) max_id = rec.id;
    }
    fclose(fp);
    return max_id + 1;
}

int income_load_for_user(int user_id, IncomeRecord **out_arr, int *out_count) {
    *out_arr = NULL;
    *out_count = 0;

    FILE *fp = fopen(INCOME_FILE, "rb");
    if (!fp) return 1; // Missing file is valid on first run

    IncomeRecord rec;
    int cap = 0, cnt = 0;
    while (fread(&rec, sizeof(IncomeRecord), 1, fp) == 1) {
        if (rec.active && rec.user_id == user_id) {
            if (cnt >= cap) {
                int new_cap = (cap == 0) ? 16 : cap * 2;
                IncomeRecord *tmp = realloc(*out_arr, (size_t)new_cap * sizeof(IncomeRecord));
                if (!tmp) {
                    free(*out_arr);
                    *out_arr = NULL;
                    fclose(fp);
                    return 0;
                }
                *out_arr = tmp;
                cap = new_cap;
            }
            (*out_arr)[cnt++] = rec;
        }
    }
    fclose(fp);
    *out_count = cnt;
    return 1;
}

int income_add(int user_id) {
    IncomeRecord rec;
    memset(&rec, 0, sizeof(IncomeRecord));
    rec.id = next_income_id();
    rec.user_id = user_id;
    rec.active = 1;

    printf("\n\033[1;36m=== ADD INCOME RECORD ===\033[0m\n");
    rec.amount = prompt_positive_amount("Enter Income Amount");
    rec.category = (IncomeCategory)prompt_income_category();

    do {
        printf("Description/Source: ");
        if (!fgets(rec.description, MAX_DESC_LEN, stdin)) return 0;
        trim_newline(rec.description);
        if (strlen(rec.description) == 0) {
            printf("\033[1;31m[Error]\033[0m Description cannot be empty.\n");
        }
    } while (strlen(rec.description) == 0);

    prompt_valid_date(rec.date);

    FILE *fp = fopen(INCOME_FILE, "ab");
    if (!fp) {
        perror("\033[1;31m[Error]\033[0m Failed to open income.dat");
        return 0;
    }

    if (fwrite(&rec, sizeof(IncomeRecord), 1, fp) != 1) {
        perror("\033[1;31m[Error]\033[0m Failed to save income record");
        fclose(fp);
        return 0;
    }
    fclose(fp);

    printf("\033[1;32m[Success]\033[0m Income #%d (%.2f - %s) recorded.\n",
           rec.id, rec.amount, income_category_name(rec.category));
    return 1;
}

static void print_income_table(const IncomeRecord *arr, int count) {
    printf("\n%-5s | %-10s | %-12s | %-28s | %12s\n",
           "ID", "Date", "Category", "Description", "Amount");
    printf("------+------------+--------------+------------------------------+--------------\n");
    double total = 0.0;
    for (int i = 0; i < count; i++) {
        printf("%-5d | %-10s | %-12s | %-28.28s | %12.2f\n",
               arr[i].id, arr[i].date, income_category_name(arr[i].category),
               arr[i].description, arr[i].amount);
        total += arr[i].amount;
    }
    printf("------+------------+--------------+------------------------------+--------------\n");
    printf("Total Income Records: %d | Sum: %.2f\n", count, total);
}

void income_view_all(int user_id) {
    IncomeRecord *arr = NULL;
    int count = 0;
    if (!income_load_for_user(user_id, &arr, &count)) {
        printf("\033[1;31m[Error]\033[0m Memory allocation error.\n");
        return;
    }
    printf("\n\033[1;36m=== ALL INCOME RECORDS ===\033[0m\n");
    if (count == 0) {
        printf("No income records found.\n");
    } else {
        print_income_table(arr, count);
    }
    free(arr);
}

void income_filter_by_category(int user_id) {
    IncomeCategory cat = (IncomeCategory)prompt_income_category();
    IncomeRecord *arr = NULL;
    int count = 0;
    if (!income_load_for_user(user_id, &arr, &count)) return;

    IncomeRecord *filtered = NULL;
    int fcount = 0;
    for (int i = 0; i < count; i++) {
        if (arr[i].category == cat) {
            IncomeRecord *tmp = realloc(filtered, (size_t)(fcount + 1) * sizeof(IncomeRecord));
            if (tmp) {
                filtered = tmp;
                filtered[fcount++] = arr[i];
            }
        }
    }

    printf("\n\033[1;36m=== INCOME FILTERED BY: %s ===\033[0m\n", income_category_name(cat));
    if (fcount == 0) {
        printf("No income records found for category '%s'.\n", income_category_name(cat));
    } else {
        print_income_table(filtered, fcount);
    }

    free(filtered);
    free(arr);
}

int income_edit(int user_id) {
    int target_id;
    printf("\nEnter Income ID to edit: ");
    if (scanf("%d", &target_id) != 1) {
        printf("\033[1;31m[Error]\033[0m Invalid ID.\n");
        clear_stdin_buffer();
        return 0;
    }
    clear_stdin_buffer();

    FILE *fp = fopen(INCOME_FILE, "rb");
    if (!fp) {
        printf("\033[1;31m[Error]\033[0m No income file found.\n");
        return 0;
    }
    FILE *tmp = fopen("data/income_tmp.dat", "wb");
    if (!tmp) {
        fclose(fp);
        return 0;
    }

    IncomeRecord rec;
    int found = 0;
    while (fread(&rec, sizeof(IncomeRecord), 1, fp) == 1) {
        if (rec.active && rec.user_id == user_id && rec.id == target_id) {
            found = 1;
            printf("Editing Income #%d (Current: %.2f, %s, %s, %s)\n",
                   rec.id, rec.amount, income_category_name(rec.category),
                   rec.date, rec.description);

            char choice[8];
            printf("Update amount? (y/n): ");
            if (fgets(choice, sizeof(choice), stdin) && (choice[0] == 'y' || choice[0] == 'Y')) {
                rec.amount = prompt_positive_amount("New Amount");
            }

            printf("Update category? (y/n): ");
            if (fgets(choice, sizeof(choice), stdin) && (choice[0] == 'y' || choice[0] == 'Y')) {
                rec.category = (IncomeCategory)prompt_income_category();
            }

            printf("Update description? (y/n): ");
            if (fgets(choice, sizeof(choice), stdin) && (choice[0] == 'y' || choice[0] == 'Y')) {
                char desc[MAX_DESC_LEN];
                do {
                    printf("New Description: ");
                    if (!fgets(desc, sizeof(desc), stdin)) break;
                    trim_newline(desc);
                } while (strlen(desc) == 0);
                if (strlen(desc) > 0) strcpy(rec.description, desc);
            }

            printf("Update date? (y/n): ");
            if (fgets(choice, sizeof(choice), stdin) && (choice[0] == 'y' || choice[0] == 'Y')) {
                prompt_valid_date(rec.date);
            }
        }
        fwrite(&rec, sizeof(IncomeRecord), 1, tmp);
    }

    fclose(fp);
    fclose(tmp);

    if (found) {
        remove(INCOME_FILE);
        rename("data/income_tmp.dat", INCOME_FILE);
        printf("\033[1;32m[Success]\033[0m Income #%d updated.\n", target_id);
        return 1;
    } else {
        remove("data/income_tmp.dat");
        printf("\033[1;31m[Error]\033[0m Income ID #%d not found for your account.\n", target_id);
        return 0;
    }
}

int income_delete(int user_id) {
    int target_id;
    printf("\nEnter Income ID to delete: ");
    if (scanf("%d", &target_id) != 1) {
        printf("\033[1;31m[Error]\033[0m Invalid ID.\n");
        clear_stdin_buffer();
        return 0;
    }
    clear_stdin_buffer();

    FILE *fp = fopen(INCOME_FILE, "rb");
    if (!fp) {
        printf("\033[1;31m[Error]\033[0m No income records found.\n");
        return 0;
    }
    FILE *tmp = fopen("data/income_tmp.dat", "wb");
    if (!tmp) {
        fclose(fp);
        return 0;
    }

    IncomeRecord rec;
    int found = 0;
    while (fread(&rec, sizeof(IncomeRecord), 1, fp) == 1) {
        if (rec.active && rec.user_id == user_id && rec.id == target_id) {
            found = 1;
            printf("Deleted Income #%d: %s (%.2f)\n", rec.id, rec.description, rec.amount);
        } else {
            fwrite(&rec, sizeof(IncomeRecord), 1, tmp);
        }
    }

    fclose(fp);
    fclose(tmp);

    if (found) {
        remove(INCOME_FILE);
        rename("data/income_tmp.dat", INCOME_FILE);
        return 1;
    } else {
        remove("data/income_tmp.dat");
        printf("\033[1;31m[Error]\033[0m Income ID #%d not found.\n", target_id);
        return 0;
    }
}

double income_total_all(int user_id) {
    IncomeRecord *arr = NULL;
    int count = 0;
    double total = 0.0;
    if (income_load_for_user(user_id, &arr, &count)) {
        for (int i = 0; i < count; i++) total += arr[i].amount;
        free(arr);
    }
    return total;
}

double income_total_for_month(int user_id, const char *year_month) {
    if (!year_month || strlen(year_month) < 7) return 0.0;
    IncomeRecord *arr = NULL;
    int count = 0;
    double total = 0.0;
    if (income_load_for_user(user_id, &arr, &count)) {
        for (int i = 0; i < count; i++) {
            if (strncmp(arr[i].date, year_month, 7) == 0) {
                total += arr[i].amount;
            }
        }
        free(arr);
    }
    return total;
}

int income_count_all(int user_id) {
    IncomeRecord *arr = NULL;
    int count = 0;
    if (!income_load_for_user(user_id, &arr, &count)) return 0;
    free(arr);
    return count;
}