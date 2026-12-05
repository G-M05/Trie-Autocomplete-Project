
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <psapi.h>

#pragma comment(lib, "psapi.lib")

// Maximum number of words and maximum buffer size
#define MAX_WORDS 500000
#define WORD_BUFFER_SIZE 256

// Two-dimensional array used to store dictionary words.
// Each row contains one word.
static char words[MAX_WORDS][WORD_BUFFER_SIZE];

// Keeps track of how many words are currently stored
static int word_count = 0;


// MEMORY MEASUREMENT
// Displays the current and peak RAM usage of the program.
// Windows functions are used for performance benchmarking.

static void print_memory(void)
{
    PROCESS_MEMORY_COUNTERS pmc;

    if (GetProcessMemoryInfo(GetCurrentProcess(),
        &pmc, sizeof(pmc)))
    {
        double current_memory =
            (double)pmc.WorkingSetSize / (1024.0 * 1024.0);

        double peak_memory =
            (double)pmc.PeakWorkingSetSize / (1024.0 * 1024.0);

        printf("Current RAM usage: %.2f MB\n", current_memory);
        printf("Peak RAM usage: %.2f MB\n", peak_memory);
    }
}


// REMOVE NEWLINE CHARACTERS
// Goes through the character array and replaces the newline
// character with a null character to properly end the string.

static void trim_newline(char* text)
{
    int i = 0;

    while (text[i] != '\0')
    {
        if (text[i] == '\n' || text[i] == '\r')
        {
            text[i] = '\0';
            return;
        }

        i++;
    }
}


// WORD COMPARISON
// Compares two words one character at a time.
// Uppercase and lowercase letters are treated the same.
// Returns 1 if the words are equal and 0 otherwise.

static int same_word_ignore_case(const char* first,
    const char* second)
{
    int i = 0;

    while (first[i] != '\0' && second[i] != '\0')
    {
        if (tolower((unsigned char)first[i]) !=
            tolower((unsigned char)second[i]))
        {
            return 0;
        }

        i++;
    }

    // Both words must end at the same position
    // for them to be considered equal.

    if (first[i] == '\0' && second[i] == '\0')
    {
        return 1;
    }
    else
    {
        return 0;
    }
}


// PREFIX COMPARISON
// Checks whether a stored word begins with the given prefix.
// Only the characters belonging to the prefix are compared.
//
// Example:
// Word: apple
// Prefix: app
// Result: Match

static int starts_with_ignore_case(const char* word,
    const char* prefix)
{
    int i = 0;

    while (prefix[i] != '\0')
    {
        // The word cannot match if it ends before the prefix.

        if (word[i] == '\0')
        {
            return 0;
        }

        if (tolower((unsigned char)word[i]) !=
            tolower((unsigned char)prefix[i]))
        {
            return 0;
        }

        i++;
    }

    return 1;
}


// MANUAL WORD INSERTION
// Uses a linear search to check whether a word already exists.
// If the word is not a duplicate and there is enough space,
// it is inserted into the next available array location.

static int insert_word(const char* word)
{
    int loc = 0;

    // Checks that the word only contains letters.
    for (int i = 0; word[i] != '\0'; i++)
    {
        char letter = (char)tolower((unsigned char)word[i]);

        if (letter < 'a' || letter > 'z')
        {
            return 0;
        }
    }

    // Check whether the array is full or the word is empty.

    if (word_count >= MAX_WORDS || word[0] == '\0')
    {
        return 0;
    }

    // Make sure the word fits inside the character array.

    if (strlen(word) >= WORD_BUFFER_SIZE)
    {
        return 0;
    }

    // Search through the stored words to prevent duplicates.

    while (loc < word_count)
    {
        if (same_word_ignore_case(words[loc], word))
        {
            return 0;
        }

        loc++;
    }

    // Insert the word at the next available location.

    strcpy(words[word_count], word);
    word_count++;

    return 1;
}


// DICTIONARY LOADING
// Opens a dictionary file and reads one word at a time.
// Each word is stored directly in the two-dimensional array.
//
// Duplicate checking is skipped during loading because the
// benchmark dictionary is assumed to contain unique words.
// This avoids repeatedly searching the entire array.

static int load_dictionary(const char* filename)
{
    FILE* file;
    char word[WORD_BUFFER_SIZE];
    int loaded = 0;

    // Prevent loading another dictionary into a populated array.

    if (word_count != 0)
    {
        printf("Dictionary already loaded. Restart the program.\n");
        return 0;
    }

    file = fopen(filename, "r");

    if (file == NULL)
    {
        perror("Error opening dictionary");
        return 0;
    }

    // Read each line from the dictionary file.

    while (fgets(word, sizeof(word), file) != NULL)
    {
        trim_newline(word);

        // Stop loading if the array reaches its capacity.

        if (word_count >= MAX_WORDS)
        {
            break;
        }

        // Skip empty lines.

        if (word[0] == '\0')
        {
            continue;
        }

        // Store the word in the next available array location.

        strcpy(words[word_count], word);

        word_count++;
        loaded++;
    }

    fclose(file);

    return loaded;
}


// LINEAR SEARCH - COUNT MATCHES
// Starts at location 0 and searches through the entire array.
// Every stored word is checked against the given prefix.
//
// Unlike a regular linear search, this search does not stop
// after finding the first match because autocomplete must
// find every matching word.
//
// This function does not print anything so that the search
// can be timed without including terminal output.

static int count_matches(const char* prefix)
{
    int number_found = 0;
    int loc = 0;

    while (loc < word_count)
    {
        if (starts_with_ignore_case(words[loc], prefix))
        {
            number_found++;
        }

        loc++;
    }

    return number_found;
}


// LINEAR SEARCH - DISPLAY MATCHES
// Performs the same linear search but displays each matching
// word to the user.
//
// This function runs after the search timer has stopped.

static int search_prefix(const char* prefix)
{
    int number_found = 0;
    int loc = 0;

    while (loc < word_count)
    {
        if (starts_with_ignore_case(words[loc], prefix))
        {
            printf("  %s\n", words[loc]);

            number_found++;
        }

        loc++;
    }

    return number_found;
}


// HELP MENU
// Displays the commands that the user can enter.

static void print_help(void)
{
    printf("Commands:\n");
    printf("  load <filename>   Load words from a text file\n");
    printf("  search <prefix>   Display autocomplete suggestions\n");
    printf("  insert <word>     Insert one word manually\n");
    printf("  memory            Display memory usage\n");
    printf("  help              Display this help menu\n");
    printf("  exit              Quit the program\n");
}


// MAIN PROGRAM
// Receives commands from the user and calls the appropriate
// function depending on the command entered.

int main(void)
{
    char line[WORD_BUFFER_SIZE];

    // Initialize the high-resolution timer used for benchmarking.

    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);

    printf("Linear Autocomplete\n");
    printf("Type 'help' to see available commands.\n\n");

    // Display memory usage before loading the dictionary.

    print_memory();
    printf("\n");

    // Continue accepting commands until the user exits.

    while (1)
    {
        char command[WORD_BUFFER_SIZE];
        char argument[WORD_BUFFER_SIZE];

        printf("> ");
        fflush(stdout);

        // Read the command entered by the user.

        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            break;
        }

        command[0] = '\0';
        argument[0] = '\0';

        // Separate the command from its argument.
        // Example: search apple
        // Command: search
        // Argument: apple

        sscanf(line, "%255s %255s", command, argument);

        // Convert the command to lowercase so that commands
        // such as search, Search, and SEARCH all work.

        for (int i = 0; command[i] != '\0'; i++)
        {
            command[i] = (char)tolower((unsigned char)command[i]);
        }


        // LOAD COMMAND
        // Loads the dictionary and measures the loading time
        // and memory usage.

        if (strcmp(command, "load") == 0)
        {
            if (argument[0] == '\0')
            {
                printf("Usage: load <filename>\n");
                continue;
            }

            printf("Loading dictionary...\n");
            fflush(stdout);

            LARGE_INTEGER start;
            LARGE_INTEGER end;

            // Start the high-resolution dictionary loading timer.

            QueryPerformanceCounter(&start);

            int loaded = load_dictionary(argument);

            // Stop the dictionary loading timer.

            QueryPerformanceCounter(&end);

            double elapsed =
                (double)(end.QuadPart - start.QuadPart)
                / frequency.QuadPart;

            printf("Loaded %d new word(s).\n", loaded);
            printf("Loading time: %.6f seconds\n", elapsed);

            print_memory();
            printf("\n");
        }


        // SEARCH COMMAND
        // Measures how long the linear search takes to find
        // all words that begin with the requested prefix.

        else if (strcmp(command, "search") == 0)
        {
            if (argument[0] == '\0')
            {
                printf("Usage: search <prefix>\n");
                continue;
            }

            LARGE_INTEGER start;
            LARGE_INTEGER end;

            // Start the high-resolution search timer.

            QueryPerformanceCounter(&start);

            int found = count_matches(argument);

            // Stop the timer before displaying the suggestions
            // so that printing does not affect the search time.

            QueryPerformanceCounter(&end);

            double elapsed =
                (double)(end.QuadPart - start.QuadPart)
                / frequency.QuadPart;

            // Display the autocomplete suggestions.

            printf("Suggestions for '%s':\n", argument);

            if (found == 0)
            {
                printf("  No suggestions found.\n");
            }
            else
            {
                search_prefix(argument);
            }

            // Display the performance results.

            printf("\n");
            printf("Total suggestions: %d\n", found);
            printf("Search time: %.9f seconds\n", elapsed);
            printf("Search time: %.6f milliseconds\n",
                elapsed * 1000.0);

            print_memory();
            printf("\n");
        }


        // INSERT COMMAND
        // Allows the user to manually add a new word.

        else if (strcmp(command, "insert") == 0)
        {
            if (argument[0] == '\0')
            {
                printf("Usage: insert <word>\n");
                continue;
            }

            if (insert_word(argument))
            {
                printf("Inserted '%s'.\n", argument);
            }
            else
            {
                printf("Word was not inserted. Use letters A-Z only, or the word already exists, is too long, or the array is full.\n");
            }
        }


        // MEMORY COMMAND
        // Displays the current and peak RAM usage.

        else if (strcmp(command, "memory") == 0)
        {
            print_memory();
        }


        // HELP COMMAND
        // Displays the available commands.

        else if (strcmp(command, "help") == 0)
        {
            print_help();
        }


        // EXIT COMMAND
        // Breaks out of the loop and ends the program.

        else if (strcmp(command, "exit") == 0 ||
            strcmp(command, "quit") == 0)
        {
            break;
        }


        // INVALID COMMAND
        // Displays an error if the command is not recognized.

        else if (command[0] != '\0')
        {
            printf("Unknown command. Type 'help' for available commands.\n");
        }
    }

    printf("Program ended.\n");

    return 0;
}
