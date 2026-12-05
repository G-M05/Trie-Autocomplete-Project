
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <psapi.h>

#pragma comment(lib, "psapi.lib")

#define ALPHABET_SIZE 26
#define WORD_BUFFER_SIZE 256

// Each node has 26 child pointers, one for each letter
// of the alphabet, and a flag to mark the end of a word.
typedef struct TrieNode
{
    struct TrieNode* children[ALPHABET_SIZE];
    int is_end_of_word;
} TrieNode;


// Gets the current and peak RAM usage of the program.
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


// Removes the newline at the end of a word read from the file.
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


// Creates a new node with all its children initially empty.
static TrieNode* create_node(void)
{
    TrieNode* node;

    node = calloc(1, sizeof(TrieNode));

    if (node == NULL)
    {
        fprintf(stderr, "Error: unable to allocate memory.\n");
        exit(EXIT_FAILURE);
    }

    return node;
}


// Converts each letter to an index between 0 and 25.
// Lowercase and uppercase letters are treated the same.
static int word_to_index(char character)
{
    character = (char)tolower((unsigned char)character);

    if (character < 'a' || character > 'z')
    {
        return -1;
    }

    return character - 'a';
}


// Inserts a word into the Trie starting from the root.
static int insert_word(TrieNode* root, const char* word)
{
    TrieNode* current = root;
    int i;
    int index;

    // Checks the entire word before creating any nodes.
    for (i = 0; word[i] != '\0'; i++)
    {
        if (word_to_index(word[i]) < 0)
        {
            return 0;
        }
    }

    for (i = 0; word[i] != '\0'; i++)
    {
        index = word_to_index(word[i]);

        // Creates a new node if the letter does not exist.
        if (current->children[index] == NULL)
        {
            current->children[index] = create_node();
        }

        current = current->children[index];
    }

    // Checks if the word already exists.
    if (current->is_end_of_word)
    {
        return 0;
    }

    // Marks the last node as the end of a word.
    current->is_end_of_word = 1;

    return 1;
}



// Goes through the Trie until the end of the prefix is reached.
static TrieNode* find_prefix_node(TrieNode* root,
    const char* prefix)
{
    TrieNode* current = root;
    int i;
    int index;

    for (i = 0; prefix[i] != '\0'; i++)
    {
        index = word_to_index(prefix[i]);

        // If a letter is missing, the prefix does not exist.
        if (index < 0 || current->children[index] == NULL)
        {
            return NULL;
        }

        current = current->children[index];
    }

    return current;
}


// Recursively counts the words that share the given prefix.
// This is done separately from printing for accurate timing.
static int count_completions(const TrieNode* node)
{
    int count = 0;
    int i;

    // Base case for the recursive function.
    if (node == NULL)
    {
        return 0;
    }

    if (node->is_end_of_word)
    {
        count++;
    }

    // Goes through the children and adds their word counts.
    for (i = 0; i < ALPHABET_SIZE; i++)
    {
        if (node->children[i] != NULL)
        {
            count += count_completions(node->children[i]);
        }
    }

    return count;
}


// Recursively goes through the Trie to display matching words.
// Depth keeps track of the current position in the word.
static void print_completions(const TrieNode* node,
    char* word,
    int depth,
    int* number_found)
{
    int i;

    if (node == NULL)
    {
        return;
    }

    // Prints the word whenever the end of a word is reached.
    if (node->is_end_of_word)
    {
        word[depth] = '\0';

        printf("  %s\n", word);

        (*number_found)++;
    }

    // Adds the next letter and continues down the Trie.
    // Going from 0 to 25 displays words in alphabetical order.
    for (i = 0; i < ALPHABET_SIZE; i++)
    {
        if (node->children[i] != NULL)
        {
            word[depth] = (char)('a' + i);

            print_completions(node->children[i],
                word,
                depth + 1,
                number_found);
        }
    }
}


// Finds the prefix and displays all possible completions.
static int autocomplete(TrieNode* root, const char* prefix)
{
    TrieNode* prefix_node;
    char word[WORD_BUFFER_SIZE];

    int prefix_length;
    int number_found = 0;

    prefix_node = find_prefix_node(root, prefix);

    if (prefix_node == NULL)
    {
        return 0;
    }

    prefix_length = (int)strlen(prefix);

    if (prefix_length >= WORD_BUFFER_SIZE)
    {
        return 0;
    }

    // Converts the prefix to lowercase before displaying suggestions.
    for (int i = 0; i < prefix_length; i++)
    {
        word[i] = (char)tolower((unsigned char)prefix[i]);
    }

    word[prefix_length] = '\0';

    print_completions(prefix_node,
        word,
        prefix_length,
        &number_found);

    return number_found;
}


// Reads words from the dictionary and inserts them into the Trie.
static int load_dictionary(TrieNode* root,
    const char* filename)
{
    FILE* file;
    char word[WORD_BUFFER_SIZE];

    int loaded = 0;

    file = fopen(filename, "r");

    if (file == NULL)
    {
        perror("Error opening dictionary");
        return 0;
    }

    // Reads one word at a time and keeps track of how many
    // new words were successfully inserted.
    while (fgets(word, sizeof(word), file) != NULL)
    {
        trim_newline(word);

        if (word[0] != '\0')
        {
            if (insert_word(root, word))
            {
                loaded++;
            }
        }
    }

    fclose(file);

    return loaded;
}


// Recursively frees the memory used by the Trie.
// The children are freed before freeing the parent node.
static void free_trie(TrieNode* node)
{
    int i;

    if (node == NULL)
    {
        return;
    }

    for (i = 0; i < ALPHABET_SIZE; i++)
    {
        free_trie(node->children[i]);
    }

    free(node);
}


// Displays the commands available to the user.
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


int main(void)
{
    TrieNode* root = create_node();

    char line[WORD_BUFFER_SIZE];

    // Sets up the timer used to measure loading and search performance.
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);

    printf("Trie Autocomplete\n");
    printf("Type 'help' to see available commands.\n\n");

    // Checks memory usage before loading any words.
    print_memory();
    printf("\n");

    // Keeps accepting commands until the user exits.
    while (1)
    {
        char command[WORD_BUFFER_SIZE];
        char argument[WORD_BUFFER_SIZE];

        printf("> ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL)
        {
            break;
        }

        command[0] = '\0';
        argument[0] = '\0';

        // Separates the user's command from its argument.
        sscanf(line, "%255s %255s", command, argument);

        // Converts the command to lowercase so capitalization
        // does not affect whether a command works.
        for (int i = 0; command[i] != '\0'; i++)
        {
            command[i] = (char)tolower((unsigned char)command[i]);
        }


        // Loads the dictionary and measures how long it takes.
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

            int loaded = load_dictionary(root, argument);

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


        // Searches for words that begin with the given prefix.
        else if (strcmp(command, "search") == 0)
        {
            if (argument[0] == '\0')
            {
                printf("Usage: search <prefix>\n");
                continue;
            }

            LARGE_INTEGER start;
            LARGE_INTEGER end;

            QueryPerformanceCounter(&start);

            TrieNode* prefix_node =
                find_prefix_node(root, argument);

            int found = count_completions(prefix_node);

            // Stops the timer before printing so the terminal
            // output does not affect the search results.
            QueryPerformanceCounter(&end);

            double elapsed =
                (double)(end.QuadPart - start.QuadPart)
                / frequency.QuadPart;

            printf("Suggestions for '%s':\n", argument);

            if (found == 0)
            {
                printf("  No suggestions found.\n");
            }
            else
            {
                autocomplete(root, argument);
            }

            // Displays the results used for our comparison.
            printf("\n");
            printf("Total suggestions: %d\n", found);
            printf("Search time: %.9f seconds\n", elapsed);
            printf("Search time: %.6f milliseconds\n",
                elapsed * 1000.0);

            print_memory();
            printf("\n");
        }


        // Allows the user to manually insert a word.
        else if (strcmp(command, "insert") == 0)
        {
            if (argument[0] == '\0')
            {
                printf("Usage: insert <word>\n");
                continue;
            }

            if (insert_word(root, argument))
            {
                printf("Inserted '%s'.\n", argument);
            }
            else
            {
                printf("Word was not inserted. Use letters A-Z only, or it already exists.\n");
            }
        }


        // Displays the current and peak memory usage.
        else if (strcmp(command, "memory") == 0)
        {
            print_memory();
        }


        else if (strcmp(command, "help") == 0)
        {
            print_help();
        }


        else if (strcmp(command, "exit") == 0 ||
            strcmp(command, "quit") == 0)
        {
            break;
        }


        else if (command[0] != '\0')
        {
            printf("Unknown command. Type 'help' for available commands.\n");
        }
    }

    // Frees the memory allocated for the Trie before exiting.
    free_trie(root);

    printf("Program ended.\n");

    return 0;
}
