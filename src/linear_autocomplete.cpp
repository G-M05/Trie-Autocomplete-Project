#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>
using namespace std;

#define MaxNumWords 100000
#define BufferingWord_SIZE 256

static char words[MaxNumWords][BufferingWord_SIZE];
static int word_count = 0;

static void trim_newline(char *text) 
{
    text[strcspn(text, "\r\n")] = '\0';
}

// if 2 strings same word
static int same_words(const char *first, const char *second) 
{
    while (*first != '\0' && *second != '\0') 
    {
        if (tolower((unsigned char)*first) != tolower((unsigned char)*second)) {
            return 0;
        }
        first++;
        second++;
    }
    return *first == '\0' && *second == '\0';
}

// check if word starts with inputted prefix 
static int ignoreCase(const char *word, const char *prefix) {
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
    if (word_count >= MaxNumWords || word[0] == '\0') {
        return 0;
    }

    for (int i = 0; i < word_count; i++) 
    {
        if (same_words(words[i], word)) 
        {
            return 0;
        }
    }

    if (strlen(word) >= BufferingWord_SIZE) 
    {
        return 0;
    }

    strcpy(words[word_count], word);
    word_count++;
    return 1;
}

static int load_dictionary(const char *filename) 
{
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        perror("Error opening dictionary");
        return 0;
    }

    char word[BufferingWord_SIZE];
    int loadnum = 0;

    while (fgets(word, sizeof(word), file) != NULL) {
        trim_newline(word);
        if (insert_word(word)) {
            loadnum++;
        }
    }

    fclose(file);
    return loadnum;
}

// uses linear search in loop
static int prefixsearch(const char *prefix) {
    int golden = 0; // how many number finds 

    for (int i = 0; i < word_count; i++) {
        if (ignoreCase(words[i], prefix)) {
            printf("  %s\n", words[i]);
            golden++;
        }
    }

    return golden;
}

// command list
static void print_help(void) {
    cout << "Choose Commands\n" << 
    "  load <filename>   Load words from a text file\n"<<
    "  search <prefix>   Display autocomplete suggestions\n"<<
    "  insert <word>     Manually insert one word \n"<<
    "  help              Display  help menu\n"<<
    "  exit              Quit program\n";
}

int main(void) {
    char line[BufferingWord_SIZE];

    cout << "Linear Autocomplete\n" 
    << "Type 'help' to see available commands.\n\n";

    while (1) {
        char command[BufferingWord_SIZE];
        char argument[BufferingWord_SIZE];

        cout << "> ";

        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        command[0] = '\0';
        argument[0] = '\0';
        sscanf(line, "%255s %255s", command, argument);

        if (strcmp(command, "load") == 0) 
        {
            if (argument[0] == '\0') {
                printf("Usage: load <filename>\n");
                continue;
            }
            printf("Loaded %d new word(s).\n", load_dictionary(argument));
        } 
        else if (strcmp(command, "search") == 0) 
        {
            if (argument[0] == '\0') 
            {
                printf("Usage: search <prefix>\n");
                continue;
            }
            printf("Suggestions for '%s':\n", argument);
            
            if (prefixsearch(argument) == 0) 
            {
                printf("  No suggestions found.\n");
            }
        } 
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
                printf("Word was not inserted. It may already exist or be too long.\n");
            }
        } 
        else if (strcmp(command, "help") == 0) 
        {
            print_help();
        } 
        else if (strcmp(command, "exit") == 0 || strcmp(command, "quit") == 0) 
        {
            break;
        } 
        else if (command[0] != '\0') {
            printf("Unknown command. Type 'help' for available commands.\n");
        }
    }

    printf("Program ended.\n");
    return 0;
}
