#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "user.h"

void clear_stdin_buffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* discard remaining characters */
    }
}

void trim_newline(char *str) {
    if (!str) return;
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}

static int is_leap(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int days_in_month_calc(int year, int month) {
    static const int mdays[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 30;
    if (month == 2 && is_leap(year)) return 29;
    return mdays[month];
}

int is_valid_date(const char *date_str) {
    int y, m, d;
    if (!date_str || strlen(date_str) != 10) return 0;
    if (date_str[4] != '-' || date_str[7] != '-') return 0;

    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (!isdigit((unsigned char)date_str[i])) return 0;
    }

    if (sscanf(date_str, "%d-%d-%d", &y, &m, &d) != 3) return 0;
    if (y < 1900 || y > 2100) return 0;
    if (m < 1 || m > 12) return 0;
    int max_d = days_in_month_calc(y, m);
    if (d < 1 || d > max_d) return 0;
    return 1;
}

int is_valid_month(const char *ym_str) {
    int y, m;
    if (!ym_str || strlen(ym_str) != 7) return 0;
    if (ym_str[4] != '-') return 0;
    for (int i = 0; i < 7; i++) {
        if (i == 4) continue;
        if (!isdigit((unsigned char)ym_str[i])) return 0;
    }
    if (sscanf(ym_str, "%d-%d", &y, &m) != 2) return 0;
    return (y >= 1900 && y <= 2100 && m >= 1 && m <= 12);
}

static int validate_username(const char *u) {
    size_t len = strlen(u);
    if (len < 3 || len >= MAX_USERNAME) return 0;
    for (size_t i = 0; i < len; i++) {
        if (!isalnum((unsigned char)u[i]) && u[i] != '_') return 0;
    }
    return 1;
}

static int validate_password(const char *p) {
    size_t len = strlen(p);
    int has_alpha = 0, has_digit = 0;
    if (len < 6 || len >= MAX_PASSWORD) return 0;
    for (size_t i = 0; i < len; i++) {
        if (isspace((unsigned char)p[i])) return 0;
        if (isalpha((unsigned char)p[i])) has_alpha = 1;
        if (isdigit((unsigned char)p[i])) has_digit = 1;
    }
    return (has_alpha && has_digit);
}

static int validate_email(const char *email) {
    const char *at = strchr(email, '@');
    if (!at || at == email) return 0;
    const char *dot = strchr(at + 1, '.');
    if (!dot || dot == at + 1 || *(dot + 1) == '\0') return 0;
    if (strchr(email, ' ') != NULL) return 0;
    return 1;
}

static int username_exists(const char *username) {
    FILE *fp = fopen(USERS_FILE, "rb");
    if (!fp) return 0;
    UserProfile u;
    while (fread(&u, sizeof(UserProfile), 1, fp) == 1) {
        if (u.active && strcmp(u.username, username) == 0) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

static int next_user_id(void) {
    FILE *fp = fopen(USERS_FILE, "rb");
    if (!fp) return 1;
    UserProfile u;
    int max_id = 0;
    while (fread(&u, sizeof(UserProfile), 1, fp) == 1) {
        if (u.id > max_id) max_id = u.id;
    }
    fclose(fp);
    return max_id + 1;
}

int user_get_count(void) {
    FILE *fp = fopen(USERS_FILE, "rb");
    if (!fp) return 0;
    UserProfile u;
    int count = 0;
    while (fread(&u, sizeof(UserProfile), 1, fp) == 1) {
        if (u.active) count++;
    }
    fclose(fp);
    return count;
}

int user_register(UserProfile *out_user) {
    UserProfile u;
    memset(&u, 0, sizeof(UserProfile));
    u.id = next_user_id();
    u.active = 1;

    printf("\n\033[1;36m=== USER REGISTRATION ===\033[0m\n");

    do {
        printf("Full Name: ");
        if (!fgets(u.full_name, MAX_FULLNAME, stdin)) return 0;
        trim_newline(u.full_name);
        if (strlen(u.full_name) < 2) {
            printf("\033[1;31m[Error]\033[0m Full name must be at least 2 characters.\n");
        }
    } while (strlen(u.full_name) < 2);

    do {
        printf("Email Address: ");
        if (!fgets(u.email, MAX_EMAIL, stdin)) return 0;
        trim_newline(u.email);
        if (!validate_email(u.email)) {
            printf("\033[1;31m[Error]\033[0m Enter a valid email address (e.g., name@domain.com).\n");
        }
    } while (!validate_email(u.email));

    do {
        printf("Username (3-31 chars, letters/digits/underscore): ");
        if (!fgets(u.username, MAX_USERNAME, stdin)) return 0;
        trim_newline(u.username);
        if (!validate_username(u.username)) {
            printf("\033[1;31m[Error]\033[0m Invalid username format.\n");
        } else if (username_exists(u.username)) {
            printf("\033[1;31m[Error]\033[0m Username already exists. Choose another.\n");
        } else {
            break;
        }
    } while (1);

    do {
        printf("Password (min 6 chars, at least 1 letter & 1 digit, no spaces): ");
        if (!fgets(u.password, MAX_PASSWORD, stdin)) return 0;
        trim_newline(u.password);
        if (!validate_password(u.password)) {
            printf("\033[1;31m[Error]\033[0m Password must be 6+ chars with letters and numbers.\n");
        }
    } while (!validate_password(u.password));

    FILE *fp = fopen(USERS_FILE, "ab");
    if (!fp) {
        perror("\033[1;31m[Error]\033[0m Unable to open users.dat for writing");
        return 0;
    }

    if (fwrite(&u, sizeof(UserProfile), 1, fp) != 1) {
        perror("\033[1;31m[Error]\033[0m Failed to write user record");
        fclose(fp);
        return 0;
    }
    fclose(fp);

    if (out_user) *out_user = u;
    printf("\033[1;32m[Success]\033[0m User '%s' registered successfully (User ID: %d).\n",
           u.username, u.id);
    return 1;
}

int user_login(UserProfile *out_user) {
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];

    printf("\n\033[1;36m=== USER LOGIN ===\033[0m\n");
    printf("Username: ");
    if (!fgets(username, MAX_USERNAME, stdin)) return 0;
    trim_newline(username);

    printf("Password: ");
    if (!fgets(password, MAX_PASSWORD, stdin)) return 0;
    trim_newline(password);

    FILE *fp = fopen(USERS_FILE, "rb");
    if (!fp) {
        printf("\033[1;31m[Error]\033[0m No user database found. Please register first.\n");
        return 0;
    }

    UserProfile u;
    while (fread(&u, sizeof(UserProfile), 1, fp) == 1) {
        if (u.active && strcmp(u.username, username) == 0 && strcmp(u.password, password) == 0) {
            fclose(fp);
            if (out_user) *out_user = u;
            printf("\033[1;32m[Success]\033[0m Welcome back, %s!\n", u.full_name);
            return 1;
        }
    }

    fclose(fp);
    printf("\033[1;31m[Error]\033[0m Invalid username or password.\n");
    return 0;
}

int user_edit_profile(UserProfile *current_user) {
    if (!current_user) return 0;

    printf("\n\033[1;36m=== USER PROFILE MANAGEMENT ===\033[0m\n");
    printf("User ID   : %d\n", current_user->id);
    printf("Username  : %s (cannot be changed)\n", current_user->username);
    printf("Full Name : %s\n", current_user->full_name);
    printf("Email     : %s\n", current_user->email);

    char buf[MAX_FULLNAME];
    printf("\nEnter new Full Name (or press Enter to keep '%s'): ", current_user->full_name);
    if (!fgets(buf, sizeof(buf), stdin)) return 0;
    trim_newline(buf);
    if (strlen(buf) > 0) {
        if (strlen(buf) < 2) {
            printf("\033[1;31m[Error]\033[0m Name too short; keeping existing name.\n");
        } else {
            strncpy(current_user->full_name, buf, MAX_FULLNAME - 1);
            current_user->full_name[MAX_FULLNAME - 1] = '\0';
        }
    }

    char email_buf[MAX_EMAIL];
    printf("Enter new Email (or press Enter to keep '%s'): ", current_user->email);
    if (!fgets(email_buf, sizeof(email_buf), stdin)) return 0;
    trim_newline(email_buf);
    if (strlen(email_buf) > 0) {
        if (!validate_email(email_buf)) {
            printf("\033[1;31m[Error]\033[0m Invalid email; keeping existing email.\n");
        } else {
            strncpy(current_user->email, email_buf, MAX_EMAIL - 1);
            current_user->email[MAX_EMAIL - 1] = '\0';
        }
    }

    char pass_buf[MAX_PASSWORD];
    printf("Enter new Password (min 6 chars, letter+digit, or press Enter to keep current): ");
    if (!fgets(pass_buf, sizeof(pass_buf), stdin)) return 0;
    trim_newline(pass_buf);
    if (strlen(pass_buf) > 0) {
        if (!validate_password(pass_buf)) {
            printf("\033[1;31m[Error]\033[0m Weak password; keeping existing password.\n");
        } else {
            strncpy(current_user->password, pass_buf, MAX_PASSWORD - 1);
            current_user->password[MAX_PASSWORD - 1] = '\0';
        }
    }

    FILE *fp = fopen(USERS_FILE, "rb");
    FILE *tmp = fopen("data/users_tmp.dat", "wb");
    if (!fp || !tmp) {
        if (fp) fclose(fp);
        if (tmp) fclose(tmp);
        printf("\033[1;31m[Error]\033[0m Unable to update user record on disk.\n");
        return 0;
    }

    UserProfile u;
    int updated = 0;
    while (fread(&u, sizeof(UserProfile), 1, fp) == 1) {
        if (u.id == current_user->id) {
            fwrite(current_user, sizeof(UserProfile), 1, tmp);
            updated = 1;
        } else {
            fwrite(&u, sizeof(UserProfile), 1, tmp);
        }
    }

    fclose(fp);
    fclose(tmp);

    if (updated) {
        remove(USERS_FILE);
        rename("data/users_tmp.dat", USERS_FILE);
        printf("\033[1;32m[Success]\033[0m Profile updated and saved.\n");
        return 1;
    } else {
        remove("data/users_tmp.dat");
        printf("\033[1;31m[Error]\033[0m User record not found.\n");
        return 0;
    }
}
