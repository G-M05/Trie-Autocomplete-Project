#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <psapi.h>

#pragma comment(lib, "psapi.lib")

#define WORD_BUFFER_SIZE 256


// Each node stores a letter, an end-of-word flag, and two pointers.
// The child pointer points to the first child of the node.
// The sibling pointer connects children of the same parent.
typedef struct TrieNode
{
    char letter;
    int is_end_of_word;
    struct TrieNode* child;
    struct TrieNode* sibling;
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


// Creates a new node with no children or siblings.
static TrieNode* create_node(char letter)
{
    TrieNode* node;

    node = calloc(1, sizeof(TrieNode));

    if (node == NULL)
    {
        fprintf(stderr, "Error: unable to allocate memory.\n");
        exit(EXIT_FAILURE);
    }

    node->letter = letter;

    return node;
}


// Converts a character to lowercase and checks if it is a letter.
static char to_letter(char character)
{
    character = (char)tolower((unsigned char)character);

    if (character < 'a' || character > 'z')
    {
        return 0;
    }

    return character;
}


// Searches the linked list of children for a matching letter.
static TrieNode* find_child(const TrieNode* parent, char letter)
{
    TrieNode* current = parent->child;

    // Moves through the list until the letter is reached or passed.
    while (current != NULL && current->letter < letter)
    {
        current = current->sibling;
    }

    if (current != NULL && current->letter == letter)
    {
        return current;
    }

    return NULL;
}


// Finds an existing child or creates a new one if needed.
// Children are kept in alphabetical order.
static TrieNode* get_or_create_child(TrieNode* parent, char letter)
{
    TrieNode* previous = NULL;
    TrieNode* current = parent->child;
    TrieNode* new_node;

    // Finds where the letter belongs in the linked list.
    while (current != NULL && current->letter < letter)
    {
        previous = current;
        current = current->sibling;
    }

    // Uses the existing node if the letter is already there.
    if (current != NULL && current->letter == letter)
    {
        return current;
    }

    // Creates a new node and connects it to the next node.
    new_node = create_node(letter);
    new_node->sibling = current;

    // Updates the first child if the node belongs at the beginning.
    if (previous == NULL)
    {
        parent->child = new_node;
    }
    else
    {
        // Connects the previous node to the new node.
        previous->sibling = new_node;
    }

    return new_node;
}


// Inserts a word into the Trie starting from the root.
static int insert_word(TrieNode* root, const char* word)
{
    TrieNode* current = root;
    int i;

    // Checks the entire word before creating any nodes.
    for (i = 0; word[i] != '\0'; i++)
    {
        if (to_letter(word[i]) == 0)
        {
            return 0;
        }
    }

    // Goes through each letter and creates nodes as needed.
    for (i = 0; word[i] != '\0'; i++)
    {
        current = get_or_create_child(current, to_letter(word[i]));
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
    char letter;

    for (i = 0; prefix[i] != '\0'; i++)
    {
        letter = to_letter(prefix[i]);

        // Checks if the character is a valid letter.
        if (letter == 0)
        {
            return NULL;
        }

        // Searches the linked list for the matching child.
        current = find_child(current, letter);

        // If a letter is missing, the prefix does not exist.
        if (current == NULL)
        {
            return NULL;
        }
    }

    return current;
}


// Recursively counts the words that share the given prefix.
// This is done separately from printing for accurate timing.
static int count_completions(const TrieNode* node)
{
    int count = 0;
    const TrieNode* child;

    // Base case for the recursive function.
    if (node == NULL)
    {
        return 0;
    }

    if (node->is_end_of_word)
    {
        count++;
    }

    // Goes through the linked list and adds the word counts.
    child = node->child;

    while (child != NULL)
    {
        count += count_completions(child);

        child = child->sibling;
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
    const TrieNode* child;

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

    // Goes through each child in alphabetical order.
    child = node->child;

    while (child != NULL)
    {
        word[depth] = child->letter;

        print_completions(child,
            word,
            depth + 1,
            number_found);

        child = child->sibling;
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
    TrieNode* child;
    TrieNode* next;

    if (node == NULL)
    {
        return;
    }

    child = node->child;

    while (child != NULL)
    {
        // Saves the next sibling before freeing the current child.
        next = child->sibling;

        free_trie(child);

        child = next;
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
    // The root is the starting node and does not represent a letter.
    TrieNode* root = create_node(0);

    char line[WORD_BUFFER_SIZE];

    // Sets up the timer used to measure search performance.
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);

    printf("Linked-List Trie Autocomplete\n");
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