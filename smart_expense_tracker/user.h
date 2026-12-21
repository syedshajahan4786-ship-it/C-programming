#ifndef USER_H
#define USER_H

#define MAX_USERNAME 32
#define MAX_PASSWORD 32
#define MAX_FULLNAME 64
#define MAX_EMAIL    64
#define USERS_FILE   "data/users.dat"

typedef struct {
    int id;
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
    char full_name[MAX_FULLNAME];
    char email[MAX_EMAIL];
    int active;
} UserProfile;

void clear_stdin_buffer(void);
void trim_newline(char *str);
int is_valid_date(const char *date_str);
int is_valid_month(const char *ym_str);
int days_in_month_calc(int year, int month);

int user_register(UserProfile *out_user);
int user_login(UserProfile *out_user);
int user_edit_profile(UserProfile *current_user);
int user_get_count(void);

#endif
