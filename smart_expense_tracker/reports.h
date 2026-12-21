#ifndef REPORTS_H
#define REPORTS_H

#include "user.h"

void reports_menu(const UserProfile *user);
void report_generate_monthly_financial(const UserProfile *user, const char *ym, int save_file);
void report_generate_income(const UserProfile *user, int save_file);
void report_generate_expense(const UserProfile *user, int save_file);
void report_generate_budget_utilization(const UserProfile *user, const char *ym, int save_file);
void report_generate_savings(const UserProfile *user, const char *ym, int save_file);
void report_read_saved_summary(const char *filepath);

#endif
