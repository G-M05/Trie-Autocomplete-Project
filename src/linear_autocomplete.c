#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_WORDS 100000
#define WORD_BUFFER_SIZE 256

static char words[MAX_WORDS][WORD_BUFFER_SIZE];
static int word_count = 0;

static void trim_newline(char *text) {
    text[strcspn(text, "\r\n")] = '\0';
}

static int same_word_ignore_case(const char *first, const char *second) {
    while (*first != '\0' && *second != '\0') {
        if (tolower((unsigned char)*first) != tolower((unsigned char)*second)) {
            return 0;
        }
        first++;
        second++;
    }
    return *first == '\0' && *second == '\0';
}

static int starts_with_ignore_case(const char *word, const char *prefix) {
    while (*prefix != '\0') {
        if (*word == '\0' ||
            tolower((unsigned char)*word) != tolower((unsigned char)*prefix)) {
            return 0;
        }
        word++;
        prefix++;
    }
    return 1;
}

static int insert_word(const char *word) {
    if (word_count >= MAX_WORDS || word[0] == '\0') {
        return 0;
    }

    for (int i = 0; i < word_count; i++) {
        if (same_word_ignore_case(words[i], word)) {
            return 0;
        }
    }

    if (strlen(word) >= WORD_BUFFER_SIZE) {
        return 0;
    }

    strcpy(words[word_count], word);
    word_count++;
    return 1;
}

static int load_dictionary(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        perror("Error opening dictionary");
        return 0;
    }

    char word[WORD_BUFFER_SIZE];
    int loaded = 0;

    while (fgets(word, sizeof(word), file) != NULL) {
        trim_newline(word);
        if (insert_word(word)) {
            loaded++;
        }
    }

    fclose(file);
    return loaded;
}

static int search_prefix(const char *prefix) {
    int number_found = 0;

    /* Linear search: every stored word may need to be checked. */
    for (int i = 0; i < word_count; i++) {
        if (starts_with_ignore_case(words[i], prefix)) {
            printf("  %s\n", words[i]);
            number_found++;
        }
    }

    return number_found;
}

static void print_help(void) {
    printf("Commands:\n");
    printf("  load <filename>   Load words from a text file\n");
    printf("  search <prefix>   Display autocomplete suggestions\n");
    printf("  insert <word>     Insert one word manually\n");
    printf("  help              Display this help menu\n");
    printf("  exit              Quit the program\n");
}

int main(void) {
    char line[WORD_BUFFER_SIZE];

    printf("Linear Autocomplete\n");
    printf("Type 'help' to see available commands.\n\n");

    while (1) {
        char command[WORD_BUFFER_SIZE];
        char argument[WORD_BUFFER_SIZE];

        printf("> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        command[0] = '\0';
        argument[0] = '\0';
        sscanf(line, "%255s %255s", command, argument);

        if (strcmp(command, "load") == 0) {
            if (argument[0] == '\0') {
                printf("Usage: load <filename>\n");
                continue;
            }
            printf("Loaded %d new word(s).\n", load_dictionary(argument));
        } else if (strcmp(command, "search") == 0) {
            if (argument[0] == '\0') {
                printf("Usage: search <prefix>\n");
                continue;
            }
            printf("Suggestions for '%s':\n", argument);
            if (search_prefix(argument) == 0) {
                printf("  No suggestions found.\n");
            }
        } else if (strcmp(command, "insert") == 0) {
            if (argument[0] == '\0') {
                printf("Usage: insert <word>\n");
                continue;
            }
            if (insert_word(argument)) {
                printf("Inserted '%s'.\n", argument);
            } else {
                printf("Word was not inserted. It may already exist or be too long.\n");
            }
        } else if (strcmp(command, "help") == 0) {
            print_help();
        } else if (strcmp(command, "exit") == 0 || strcmp(command, "quit") == 0) {
            break;
        } else if (command[0] != '\0') {
            printf("Unknown command. Type 'help' for available commands.\n");
        }
    }

    printf("Program ended.\n");
    return 0;
}
