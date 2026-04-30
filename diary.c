#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_LINE_LEN 512
#define MAX_MORSE_LEN 4096

#define RESET "\033[0m"
#define TITLE "\033[1;36m"
#define MENU "\033[1;33m"
#define OK "\033[1;32m"
#define ERR "\033[1;31m"
#define INFO "\033[1;35m"

typedef struct {
    char character;
    char code[10];
} Morse;

typedef struct {
    char text[MAX_LINE_LEN];
} Entry;

Morse table[] = {
    {'A', ".-"}, {'B', "-..."}, {'C', "-.-."}, {'D', "-.."},
    {'E', "."}, {'F', "..-."}, {'G', "--."}, {'H', "...."},
    {'I', ".."}, {'J', ".---"}, {'K', "-.-"}, {'L', ".-.."},
    {'M', "--"}, {'N', "-."}, {'O', "---"}, {'P', ".--."},
    {'Q', "--.-"}, {'R', ".-."}, {'S', "..."}, {'T', "-"},
    {'U', "..-"}, {'V', "...-"}, {'W', ".--"}, {'X', "-..-"},
    {'Y', "-.--"}, {'Z', "--.."},
    {'0', "-----"}, {'1', ".----"}, {'2', "..---"}, {'3', "...--"},
    {'4', "....-"}, {'5', "....."}, {'6', "-...."}, {'7', "--..."},
    {'8', "---.."}, {'9', "----."},
    {'.', ".-.-.-"}, {',', "--..--"}, {'?', "..--.."}, {'!', "-.-.--"},
    {'-', "-....-"}, {'/', "-..-."}, {'(', "-.--."}, {')', "-.--.-"},
    {':', "---..."}, {';', "-.-.-."}
};

int tableSize = sizeof(table) / sizeof(table[0]);

void enable_colors() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;

    if (GetConsoleMode(hOut, &mode)) {
        mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, mode);
    }
#endif
}

void clear_screen() {
    system("cls||clear");
}

void pause_screen() {
    char temp[16];
    printf("\nPress Enter to continue...");
    fgets(temp, sizeof(temp), stdin);
}

void trim_newline(char *s) {
    s[strcspn(s, "\n")] = '\0';
}

int is_blank(const char *s) {
    while (*s) {
        if (!isspace((unsigned char)*s)) {
            return 0;
        }
        s++;
    }
    return 1;
}

const char *to_morse(char c) {
    for (int i = 0; i < tableSize; i++) {
        if (table[i].character == c) {
            return table[i].code;
        }
    }
    return NULL;
}

char from_morse(const char *code) {
    for (int i = 0; i < tableSize; i++) {
        if (strcmp(table[i].code, code) == 0) {
            return table[i].character;
        }
    }
    return '?';
}

void to_lower_string(char *s) {
    for (int i = 0; s[i]; i++) {
        s[i] = (char)tolower((unsigned char)s[i]);
    }
}

int contains_case_insensitive(const char *text, const char *key) {
    char a[MAX_LINE_LEN];
    char b[MAX_LINE_LEN];

    strncpy(a, text, sizeof(a) - 1);
    a[sizeof(a) - 1] = '\0';

    strncpy(b, key, sizeof(b) - 1);
    b[sizeof(b) - 1] = '\0';

    to_lower_string(a);
    to_lower_string(b);

    return strstr(a, b) != NULL;
}

int encode_text(const char *input, char *output) {
    output[0] = '\0';
    int first_letter = 1;

    for (int i = 0; input[i]; i++) {
        char c = (char)toupper((unsigned char)input[i]);

        if (c == ' ') {
            strcat(output, "       ");
            first_letter = 1;
            continue;
        }

        const char *morse = to_morse(c);

        if (morse == NULL) {
            return 0;
        }

        if (!first_letter) {
            strcat(output, "   ");
        }

        strcat(output, morse);
        first_letter = 0;
    }

    return 1;
}

void decode_text(const char *input, char *output) {
    char temp[16];
    int t = 0;
    int o = 0;
    int spaces = 0;

    for (int i = 0;; i++) {
        char c = input[i];

        if (c == '.' || c == '-') {
            if (spaces >= 3 && t > 0) {
                temp[t] = '\0';
                output[o++] = from_morse(temp);
                t = 0;

                if (spaces >= 7) {
                    output[o++] = ' ';
                }
            }

            spaces = 0;
            temp[t++] = c;
        } else if (c == ' ') {
            spaces++;
        } else {
            if (t > 0) {
                temp[t] = '\0';
                output[o++] = from_morse(temp);
            }
            break;
        }
    }

    output[o] = '\0';
}

int read_int_in_range(const char *prompt, int min, int max) {
    char buffer[64];
    char *end;
    long value;

    while (1) {
        printf("%s", prompt);

        if (!fgets(buffer, sizeof(buffer), stdin)) {
            clearerr(stdin);
            continue;
        }

        trim_newline(buffer);

        if (strlen(buffer) == 0) {
            printf(ERR "Invalid input. Expected a number between %d and %d.\n" RESET, min, max);
            continue;
        }

        value = strtol(buffer, &end, 10);

        if (*end != '\0') {
            printf(ERR "Invalid input. Expected a whole number between %d and %d.\n" RESET, min, max);
            continue;
        }

        if (value < min || value > max) {
            printf(ERR "Invalid choice. Enter a number between %d and %d.\n" RESET, min, max);
            continue;
        }

        return (int)value;
    }
}

void read_line_validated(const char *prompt, char *buffer, int size) {
    while (1) {
        printf("%s", prompt);

        if (!fgets(buffer, size, stdin)) {
            clearerr(stdin);
            continue;
        }

        trim_newline(buffer);

        if (is_blank(buffer)) {
            printf(ERR "Input cannot be empty. Expected text content.\n" RESET);
            continue;
        }

        return;
    }
}

void ensure_file_exists(const char *file_name) {
    FILE *f = fopen(file_name, "r");

    if (f) {
        fclose(f);
        return;
    }

    f = fopen(file_name, "w");

    if (!f) {
        return;
    }

    char morse[MAX_MORSE_LEN];

    if (encode_text("HELLO WORLD", morse)) {
        fprintf(f, "%s\n", morse);
    }

    if (encode_text("MY SECRET DIARY", morse)) {
        fprintf(f, "%s\n", morse);
    }

    if (encode_text("C PROJECT IN MORSE", morse)) {
        fprintf(f, "%s\n", morse);
    }

    fclose(f);
}

void print_app_header(const char *file_name) {
    printf(TITLE "=== MORSE DIARY APP ===\n" RESET);
    printf(INFO "Entries are stored in Morse code\n" RESET);
    printf("File: " MENU "%s\n" RESET, file_name);
    printf("========================================\n\n");
}

void add_entry(const char *file_name) {
    char text[MAX_LINE_LEN];
    char morse[MAX_MORSE_LEN];

    clear_screen();
    print_app_header(file_name);
    printf(TITLE "=== ADD ENTRY ===\n\n" RESET);

    read_line_validated("Entry text (letters, digits, spaces, . , ? ! - / ( ) : ;): ", text, sizeof(text));

    if (!encode_text(text, morse)) {
        printf(ERR "\nUnsupported character detected.\n" RESET);
        printf("Allowed: letters, digits, spaces, . , ? ! - / ( ) : ;\n");
        pause_screen();
        return;
    }

    FILE *f = fopen(file_name, "a");

    if (!f) {
        printf(ERR "\nFile error. Could not open file for writing.\n" RESET);
        pause_screen();
        return;
    }

    fprintf(f, "%s\n", morse);
    fclose(f);

    printf(OK "\nEntry saved successfully.\n" RESET);
    pause_screen();
}

void view_entries(const char *file_name) {
    char line[MAX_MORSE_LEN];
    Entry entry;
    int index = 1;
    int has_entries = 0;

    clear_screen();
    print_app_header(file_name);
    printf(TITLE "=== VIEW ENTRIES ===\n\n" RESET);

    FILE *f = fopen(file_name, "r");

    if (!f) {
        printf(ERR "File error. Could not open file for reading.\n" RESET);
        pause_screen();
        return;
    }

    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);

        if (strlen(line) == 0) {
            continue;
        }

        decode_text(line, entry.text);
        printf(MENU "%d." RESET " %s\n", index++, entry.text);
        has_entries = 1;
    }

    fclose(f);

    if (!has_entries) {
        printf(ERR "No entries found.\n" RESET);
    }

    pause_screen();
}

void search_entries(const char *file_name) {
    char line[MAX_MORSE_LEN];
    Entry entry;
    char keyword[MAX_LINE_LEN];
    int found = 0;
    int index = 1;

    clear_screen();
    print_app_header(file_name);
    printf(TITLE "=== SEARCH ENTRIES ===\n\n" RESET);

    read_line_validated("Keyword to search for: ", keyword, sizeof(keyword));

    FILE *f = fopen(file_name, "r");

    if (!f) {
        printf(ERR "\nFile error. Could not open file for reading.\n" RESET);
        pause_screen();
        return;
    }

    while (fgets(line, sizeof(line), f)) {
        trim_newline(line);

        if (strlen(line) == 0) {
            continue;
        }

        decode_text(line, entry.text);

        if (contains_case_insensitive(entry.text, keyword)) {
            printf(MENU "%d." RESET " %s\n", index, entry.text);
            found = 1;
        }

        index++;
    }

    fclose(f);

    if (!found) {
        printf(ERR "\nNo matching entries found.\n" RESET);
    }

    pause_screen();
}

void entries_submenu(const char *file_name) {
    int choice;

    do {
        clear_screen();
        print_app_header(file_name);
        printf(TITLE "=== ENTRIES MENU ===\n\n" RESET);
        printf(MENU "1." RESET " Add new diary entry\n");
        printf(MENU "2." RESET " View all diary entries\n");
        printf(MENU "3." RESET " Search diary entries by word\n");
        printf(MENU "0." RESET " Back\n\n");

        choice = read_int_in_range("Your choice (0-3): ", 0, 3);

        if (choice == 1) {
            add_entry(file_name);
        } else if (choice == 2) {
            view_entries(file_name);
        } else if (choice == 3) {
            search_entries(file_name);
        }

    } while (choice != 0);

    clear_screen();
}

int main() {
    enable_colors();

    const char *file_name = "diary.txt";
    int choice;

    ensure_file_exists(file_name);

    do {
        clear_screen();
        print_app_header(file_name);
        printf(TITLE "=== MAIN MENU ===\n\n" RESET);
        printf(MENU "1." RESET " Entries menu\n");
        printf(MENU "0." RESET " Exit\n\n");

        choice = read_int_in_range("Your choice (0-1): ", 0, 1);

        if (choice == 1) {
            entries_submenu(file_name);
        }

    } while (choice != 0);

    clear_screen();
    printf(OK "Application closed.\n" RESET);

    return 0;
}
