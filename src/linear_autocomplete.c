
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>
#include <psapi.h>

#pragma comment(lib, "psapi.lib")

#define MAX_WORDS 500000
#define WORD_BUFFER_SIZE 256

static char words[MAX_WORDS][WORD_BUFFER_SIZE];
static int word_count = 0;

// Display current and peak memory usage
static void print_memory(void) {
    PROCESS_MEMORY_COUNTERS pmc;

    if (GetProcessMemoryInfo(GetCurrentProcess(),
        &pmc, sizeof(pmc))) {

        double current_memory =
            (double)pmc.WorkingSetSize / (1024.0 * 1024.0);

        double peak_memory =
            (double)pmc.PeakWorkingSetSize / (1024.0 * 1024.0);

        printf("Current RAM usage: %.2f MB\n", current_memory);
        printf("Peak RAM usage: %.2f MB\n", peak_memory);
    }
}

// Remove newline characters
static void trim_newline(char* text) {
    text[strcspn(text, "\r\n")] = '\0';
}

// Compare two words without case sensitivity
static int same_word_ignore_case(const char* first,
    const char* second) {

    while (*first != '\0' && *second != '\0') {

        if (tolower((unsigned char)*first) !=
            tolower((unsigned char)*second)) {
            return 0;
        }

        first++;
        second++;
    }

    return *first == '\0' && *second == '\0';
}

// Check whether a word begins with a prefix
static int starts_with_ignore_case(const char* word,
    const char* prefix) {

    while (*prefix != '\0') {

        if (*word == '\0' ||
            tolower((unsigned char)*word) !=
            tolower((unsigned char)*prefix)) {
            return 0;
        }

        word++;
        prefix++;
    }

    return 1;
}

// Insert a word and prevent duplicates
static int insert_word(const char* word) {

    if (word_count >= MAX_WORDS || word[0] == '\0') {
        return 0;
    }

    // Check all previously stored words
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

// Load words from a dictionary file

static int load_dictionary(const char* filename) {
    if (word_count != 0) {
        printf("Dictionary already loaded. Restart the program.\n");
        return 0;
    }

    FILE* file = fopen(filename, "r");

    if (file == NULL) {
        perror("Error opening dictionary");
        return 0;
    }

    char word[WORD_BUFFER_SIZE];
    int loaded = 0;

    while (fgets(word, sizeof(word), file) != NULL) {
        trim_newline(word);

        if (word_count >= MAX_WORDS) {
            break;
        }

        if (word[0] == '\0') {
            continue;
        }

        // Store words directly without duplicate checking
        strcpy(words[word_count], word);
        word_count++;
        loaded++;
    }

    fclose(file);
    return loaded;
}


// Count matching words without printing them
static int count_matches(const char* prefix) {

    int number_found = 0;

    for (int i = 0; i < word_count; i++) {

        if (starts_with_ignore_case(words[i], prefix)) {
            number_found++;
        }
    }

    return number_found;
}

// Search and display matching words
static int search_prefix(const char* prefix) {

    int number_found = 0;

    // Linear search checks every stored word
    for (int i = 0; i < word_count; i++) {

        if (starts_with_ignore_case(words[i], prefix)) {

            printf("  %s\n", words[i]);
            number_found++;
        }
    }

    return number_found;
}

// Display available commands
static void print_help(void) {

    printf("Commands:\n");
    printf("  load <filename>   Load words from a text file\n");
    printf("  search <prefix>   Display autocomplete suggestions\n");
    printf("  insert <word>     Insert one word manually\n");
    printf("  memory            Display memory usage\n");
    printf("  help              Display this help menu\n");
    printf("  exit              Quit the program\n");
}

int main(void) {

    char line[WORD_BUFFER_SIZE];

    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);

    printf("Linear Autocomplete\n");
    printf("Type 'help' to see available commands.\n\n");

    print_memory();
    printf("\n");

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
        // Make commands case-insensitive
        for (int i = 0; command[i] != '\0'; i++) {
            command[i] = (char)tolower((unsigned char)command[i]);
        }

        // Load dictionary
        if (strcmp(command, "load") == 0) {

            if (argument[0] == '\0') {
                printf("Usage: load <filename>\n");
                continue;
            }

            printf("Loading dictionary...\n");
            fflush(stdout);

            // Start loading timer
            clock_t start = clock();

            int loaded = load_dictionary(argument);

            // Stop loading timer
            clock_t end = clock();

            double elapsed =
                (double)(end - start) / CLOCKS_PER_SEC;

            printf("Loaded %d new word(s).\n", loaded);
            printf("Loading time: %.6f seconds\n", elapsed);

            print_memory();
            printf("\n");

            // Search for a prefix
        }
        else if (strcmp(command, "search") == 0) {

            if (argument[0] == '\0') {
                printf("Usage: search <prefix>\n");
                continue;
            }

            LARGE_INTEGER start;
            LARGE_INTEGER end;

            // Start high-resolution search timer
            QueryPerformanceCounter(&start);

            int found = count_matches(argument);

            // Stop timer before printing suggestions
            QueryPerformanceCounter(&end);

            double elapsed =
                (double)(end.QuadPart - start.QuadPart)
                / frequency.QuadPart;

            printf("Suggestions for '%s':\n", argument);

            if (found == 0) {

                printf("  No suggestions found.\n");

            }
            else {

                search_prefix(argument);
            }

            printf("\n");
            printf("Total suggestions: %d\n", found);
            printf("Search time: %.9f seconds\n", elapsed);
            printf("Search time: %.6f milliseconds\n",
                elapsed * 1000.0);

            print_memory();
            printf("\n");

            // Manually insert a word
        }
        else if (strcmp(command, "insert") == 0) {

            if (argument[0] == '\0') {
                printf("Usage: insert <word>\n");
                continue;
            }

            if (insert_word(argument)) {

                printf("Inserted '%s'.\n", argument);

            }
            else {

                printf("Word was not inserted. It may already exist or be too long.\n");
            }

            // Display memory usage
        }
        else if (strcmp(command, "memory") == 0) {

            print_memory();

            // Display help menu
        }
        else if (strcmp(command, "help") == 0) {

            print_help();

            // Exit program
        }
        else if (strcmp(command, "exit") == 0 ||
            strcmp(command, "quit") == 0) {

            break;

        }
        else if (command[0] != '\0') {

            printf("Unknown command. Type 'help' for available commands.\n");
        }
    }

    printf("Program ended.\n");

    return 0;
}
