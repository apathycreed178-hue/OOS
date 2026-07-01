#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <stdbool.h>
#pragma warning(disable: 4996)

#define MAX_USERS 100
#define MAX_LOGIN 6
#define MAX_CMD 256
#define MAX_ARGS 10

typedef struct {
    char login[MAX_LOGIN + 1];
    int pin;
    int limit;       // -1 означает отсутствие ограничения
    int cmd_count;   // количество выполненных команд в текущем сеансе
} User;

User users[MAX_USERS];
int user_count = 0;
User* current_user = NULL;

/* ---------- Прототипы всех функций ---------- */
User* find_user(const char* login);
int add_user(const char* login, int pin);
int valid_login(const char* login);
int valid_pin(int pin);
void auth_menu();
void shell();

/* ---------- Главная функция ---------- */
int main() {
    // Добавляем тестового пользователя (можно удалить)
    add_user("admin", 1234);

    while (1) {
        auth_menu();
        if (current_user != NULL) {
            shell();
        }
        else {
            break;
        }
    }
    return 0;
}

User* find_user(const char* login) {
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].login, login) == 0) {
            return &users[i];
        }
    }
    return NULL;
}

int add_user(const char* login, int pin) {
    if (find_user(login) != NULL) return 0;
    if (user_count >= MAX_USERS) return 0;
    strcpy(users[user_count].login, login);
    users[user_count].pin = pin;
    users[user_count].limit = -1;
    users[user_count].cmd_count = 0;
    user_count++;
    return 1;
}

int valid_login(const char* login) {
    int len = strlen(login);
    if (len == 0 || len > MAX_LOGIN) return 0;
    for (int i = 0; i < len; i++) {
        if (!isalnum(login[i])) return 0;
    }
    return 1;
}

int valid_pin(int pin) {
    return pin >= 0 && pin <= 100000;
}

void auth_menu() {
    while (1) {
        printf("\n=== Authentication ===\n");
        printf("1. Login\n");
        printf("2. Register\n");
        printf("3. Exit\n");
        printf("Choose option: ");
        int choice;
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n');
            continue;
        }
        getchar(); // убираем '\n'

        if (choice == 3) {
            printf("Exiting...\n");
            exit(0);
        }
        else if (choice == 1) {
            char login[MAX_LOGIN + 1];
            int pin;
            printf("Login: ");
            fgets(login, sizeof(login), stdin);
            login[strcspn(login, "\n")] = '\0';
            printf("PIN: ");
            if (scanf("%d", &pin) != 1) {
                while (getchar() != '\n');
                printf("Invalid PIN.\n");
                continue;
            }
            getchar();
            User* u = find_user(login);
            if (u && u->pin == pin) {
                current_user = u;
                current_user->cmd_count = 0; // новый сеанс
                printf("Login successful. Welcome, %s!\n", login);
                return;
            }
            else {
                printf("Invalid login or PIN.\n");
            }
        }
        else if (choice == 2) {
            char login[MAX_LOGIN + 1];
            int pin;
            printf("New login (max 6 chars, letters and digits): ");
            fgets(login, sizeof(login), stdin);
            login[strcspn(login, "\n")] = '\0';
            if (!valid_login(login)) {
                printf("Invalid login format.\n");
                continue;
            }
            printf("PIN (0-100000): ");
            if (scanf("%d", &pin) != 1) {
                while (getchar() != '\n');
                printf("Invalid PIN.\n");
                continue;
            }
            getchar();
            if (!valid_pin(pin)) {
                printf("PIN out of range.\n");
                continue;
            }
            if (add_user(login, pin)) {
                printf("Registration successful. You can now login.\n");
            }
            else {
                printf("Registration failed (login exists or user limit reached).\n");
            }
        }
        else {
            printf("Invalid choice.\n");
        }
    }
}

void shell() {
    char line[MAX_CMD];
    while (1) {
        printf("shell> ");
        if (fgets(line, sizeof(line), stdin) == NULL) break;
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;

        // Разбор аргументов
        char* args[MAX_ARGS];
        int argc = 0;
        char* token = strtok(line, " ");
        while (token != NULL && argc < MAX_ARGS) {
            args[argc++] = token;
            token = strtok(NULL, " ");
        }
        if (argc == 0) continue;

        // Проверка лимита команд (кроме Logout)
        if (current_user->limit != -1 && current_user->cmd_count >= current_user->limit) {
            if (strcmp(args[0], "Logout") != 0) {
                printf("Command limit exceeded. You cannot execute more commands.\n");
                continue;
            }
        }

        // Обработка команд
        if (strcmp(args[0], "Time") == 0) {
            time_t t = time(NULL);
            struct tm* tm = localtime(&t);
            printf("%02d:%02d:%02d\n", tm->tm_hour, tm->tm_min, tm->tm_sec);
            current_user->cmd_count++;
        }
        else if (strcmp(args[0], "Date") == 0) {
            time_t t = time(NULL);
            struct tm* tm = localtime(&t);
            printf("%02d:%02d:%04d\n", tm->tm_mday, tm->tm_mon + 1, tm->tm_year + 1900);
            current_user->cmd_count++;
        }
        else if (strcmp(args[0], "Howmuch") == 0) {
            if (argc != 4) {
                printf("Usage: Howmuch \"dd:MM:yyyy hh:mm:ss\" flag\n");
                continue;
            }
            char date_str[20], time_str[20];
            strcpy(date_str, args[1]);
            strcpy(time_str, args[2]);
            char flag[3];
            strcpy(flag, args[3]);

            int d, m, y, h, min, s;
            if (sscanf(date_str, "%d:%d:%d", &d, &m, &y) != 3 ||
                sscanf(time_str, "%d:%d:%d", &h, &min, &s) != 3) {
                printf("Invalid datetime format.\n");
                continue;
            }
            if (d < 1 || d > 31 || m < 1 || m > 12 || y < 0 ||
                h < 0 || h > 23 || min < 0 || min > 59 || s < 0 || s > 59) {
                printf("Invalid datetime values.\n");
                continue;
            }

            struct tm tm_input = { 0 };
            tm_input.tm_mday = d;
            tm_input.tm_mon = m - 1;
            tm_input.tm_year = y - 1900;
            tm_input.tm_hour = h;
            tm_input.tm_min = min;
            tm_input.tm_sec = s;
            tm_input.tm_isdst = -1;
            time_t t_input = mktime(&tm_input);
            if (t_input == -1) {
                printf("Invalid datetime (conversion error).\n");
                continue;
            }
            time_t now = time(NULL);
            double diff = difftime(now, t_input);
            if (diff < 0) {
                printf("The specified datetime is in the future.\n");
                continue;
            }

            if (strcmp(flag, "-s") == 0) {
                printf("%.0f seconds\n", diff);
            }
            else if (strcmp(flag, "-m") == 0) {
                printf("%.0f minutes\n", diff / 60);
            }
            else if (strcmp(flag, "-h") == 0) {
                printf("%.0f hours\n", diff / 3600);
            }
            else if (strcmp(flag, "-y") == 0) {
                printf("%.0f years\n", diff / (3600 * 24 * 365.25));
            }
            else {
                printf("Invalid flag. Use -s, -m, -h, -y\n");
                continue;
            }
            current_user->cmd_count++;
        }
        else if (strcmp(args[0], "Logout") == 0) {
            printf("Logging out...\n");
            current_user = NULL;
            return;
        }
        else if (strcmp(args[0], "Sanctions") == 0) {
            if (argc != 2) {
                printf("Usage: Sanctions <username>\n");
                continue;
            }
            char* target_login = args[1];
            User* target = find_user(target_login);
            if (!target) {
                printf("User %s not found.\n", target_login);
                continue;
            }
            printf("Enter confirmation value 52 to impose limit (max 52 commands per session): ");
            int confirm;
            if (scanf("%d", &confirm) != 1) {
                while (getchar() != '\n');
                printf("Invalid input.\n");
                continue;
            }
            getchar(); // убираем '\n'
            if (confirm == 52) {
                target->limit = 52;
                target->cmd_count = 0;
                printf("Sanctions applied to %s. Max 52 commands per session.\n", target_login);
            }
            else {
                printf("Confirmation failed. Sanctions not applied.\n");
            }
            current_user->cmd_count++;
        }
        else {
            printf("Unknown command. Available: Time, Date, Howmuch, Logout, Sanctions\n");
        }
    }
}