#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>
using namespace std;

#define maxlettersize 26
#define BufferingWord_SIZE 256

typedef struct TrieNode 
{
    struct TrieNode *children[maxlettersize];
    int endofword;    // is it end of the word? prolly - sugarBRON
} TrieNode;

typedef enum {  // results
    insertGOOD,
    insertDUPE,
    insertBAD,
    insertNoMemory
} 
InsertResult;

static TrieNode *create_node(void) 
{    // create node
    return (TrieNode *)calloc(1, sizeof(TrieNode));
}

static int word_to_index(char character) 
{ 
    character = (char)tolower((unsigned char)character);
        if (character < 'a' || character > 'z') 
        {
            return -1;
        }
    return character - 'a';
}

static InsertResult insert_word(TrieNode *root, const char *word) { // add word to node
    if (word[0] == '\0') 
    {
        return insertBAD;
    }

    // validate whole word first. if bad character no orphan nodes 
    for (size_t i = 0; word[i] != '\0'; i++) 
    {
        if (word_to_index(word[i]) < 0) 
        {
            return insertBAD;
        }
    }

    TrieNode *current = root;
    for (size_t i = 0; word[i] != '\0'; i++) 
    {
        int index = word_to_index(word[i]);
        if (current->children[index] == NULL) 
        {
            current->children[index] = create_node();
            if (current->children[index] == NULL) 
            {
                return insertNoMemory;
            }
        }
        current = current->children[index];
    }

    if (current->endofword) 
    {
        return insertDUPE;
    }

    current->endofword = 1;
    return insertGOOD;
}

// trie "LOOKING FOR" prefix and returns node where prefix is done
static TrieNode *LF_prefix_NODE(TrieNode *root, const char *prefix) { // trie follow prefix and returns node where prefix is done
    TrieNode *current = root;

    for (size_t i = 0; prefix[i] != '\0'; i++) 
    {
        int index = word_to_index(prefix[i]);
        if (index < 0 || current->children[index] == NULL) 
        {
            return NULL;
        }
        current = current->children[index];
        }

    return current;
}

// print words under given node.
static void print_complete(const TrieNode *node, char *word, size_t depth, 
                              int *number_found) {
    if (node == NULL) {
        return;
    }

    if (node->endofword) 
    {
        word[depth] = '\0';
        printf("  %s\n", word);
        (*number_found)++;
    }

    for (int i = 0; i < maxlettersize; i++) {
        if (node->children[i] != NULL) {
            word[depth] = (char)('a' + i);
            print_complete(node->children[i], word, depth + 1, number_found);
        }
    }
}

// search and find complete.
static int autocomplete(TrieNode *root, const char *prefix) {
    TrieNode *prefix_node = LF_prefix_NODE(root, prefix);
        if (prefix_node == NULL) {
            return 0;
        }

    char word[BufferingWord_SIZE];
    size_t prefix_length = strlen(prefix);

    if (prefix_length >= sizeof(word)) {
        return 0;
    }

    strcpy(word, prefix);

    int number_found = 0;
    print_complete(prefix_node, word, prefix_length, &number_found);
    return number_found;
}

// load from txt file.
static int load_dictionary(TrieNode *root, const char *filename) {
    FILE *file = fopen(filename, "r");
        if (file == NULL) {
            perror("Error opening dictionary");
            return 0;
    }

    char word[BufferingWord_SIZE];
    int loaded = 0;

    while (fgets(word, sizeof(word), file) != NULL) {
        word[strcspn(word, "\r\n")] = '\0';
         if (word[0] == '\0') {
    continue;
}


InsertResult result = insert_word(root, word);
if (result == insertGOOD) {
    loaded++;
}
 else if (result == insertNoMemory) {
    fclose(file);
    return -1;
}
    }

    fclose(file);
    return loaded;
}

//free trie recursively
static void free_trie(TrieNode *node) {
    if (node == NULL) {
        return;
    }

    for (int i = 0; i < maxlettersize; i++) {
        free_trie(node->children[i]);
    }
    free(node);
}

// command lits
static void print_help(void) {
    cout << "Choose Commands\n" << 
    "  load <filename>   Load words from a text file\n"<<
    "  search <prefix>   Display autocomplete suggestions\n"<<
    "  insert <word>     Manually insert one word \n"<<
    "  help              Display  help menu\n"<<
    "  exit              Quit program\n";
}


int main(void) {
    TrieNode *root = create_node();

 if (root == NULL) {
        fprintf(stderr, "Error: unable to allocate memory.\n");
        return EXIT_FAILURE;
        }

    int exit_status = EXIT_SUCCESS;
    char line[BufferingWord_SIZE];
    printf("Trie Autocomplete\n");
    printf("Type 'help' to see available commands.\n\n");

    while (1) {
        char command[BufferingWord_SIZE];
        char argument[BufferingWord_SIZE];
        printf("> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
        { 
            break;
        }

        command[0] = '\0';
        argument[0] = '\0';
        sscanf(line, "%255s %255s", command, argument);

        if (strcmp(command, "load") == 0) {
            if (argument[0] == '\0') 
            {
                printf("Usage: load <filename>\n");
                continue;
            }
           int loaded = load_dictionary(root, argument);
if (loaded < 0) 
{
    fprintf(stderr, "Error: unable to allocate memory.\n");
    exit_status = EXIT_FAILURE;
    break;
}
printf("Loaded %d new word(s).\n", loaded);

        } else if (strcmp(command, "search") == 0) 
        {
            if (argument[0] == '\0') 
            {
                printf("Usage: search <prefix>\n");
                continue;
            }

            printf("Suggestions for '%s':\n", argument);
            int found = autocomplete(root, argument);

            if (found == 0) 
            {
                printf("  No suggestions found.\n");
            }
        } else if (strcmp(command, "insert") == 0) 
        {
            if (argument[0] == '\0') {
                printf("Usage: insert <word>\n");
                continue;
            }

    InsertResult result = insert_word(root, argument);
    if (result == insertGOOD) {
            printf("Inserted '%s'.\n", argument);
    
        } 
        else if (result == insertDUPE) {
            printf("'%s' already exists.\n", argument);
        } 
        else if (result == insertBAD) {
            printf("Use letters A-Z only.\n");
     } 
     // insert memory, last out of 4
     else { 
            fprintf(stderr, "Error: unable to allocate memory.\n");
            exit_status = EXIT_FAILURE;
            break;
        }
        } else if (strcmp(command, "help") == 0) {
            print_help();
        } else if (strcmp(command, "exit") == 0 || strcmp(command, "quit") == 0) {
            break;
        } else if (command[0] != '\0') {
            printf("Unknown command. Type 'help' for available commands.\n");
        }
    }

    free_trie(root);
    printf("Program ended.\n");
    return exit_status;
}
