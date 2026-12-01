#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ALPHABET_SIZE 26
#define WORD_BUFFER_SIZE 256

typedef struct TrieNode {
    struct TrieNode *children[ALPHABET_SIZE];
    int is_end_of_word;
} TrieNode;

static TrieNode *create_node(void) {
    TrieNode *node = calloc(1, sizeof(*node));
    if (node == NULL) {
        fprintf(stderr, "Error: unable to allocate memory.\n");
        exit(EXIT_FAILURE);
    }
    return node;
}

static int word_to_index(char character) {
    character = (char)tolower((unsigned char)character);
    if (character < 'a' || character > 'z') {
        return -1;
    }
    return character - 'a';
}

static int insert_word(TrieNode *root, const char *word) {
    TrieNode *current = root;

    for (size_t i = 0; word[i] != '\0'; i++) {
        int index = word_to_index(word[i]);
        if (index < 0) {
            return 0;
        }
        if (current->children[index] == NULL) {
            current->children[index] = create_node();
        }
        current = current->children[index];
    }

    if (current->is_end_of_word) {
        return 0;
    }

    current->is_end_of_word = 1;
    return 1;
}

static TrieNode *find_prefix_node(TrieNode *root, const char *prefix) {
    TrieNode *current = root;

    for (size_t i = 0; prefix[i] != '\0'; i++) {
        int index = word_to_index(prefix[i]);
        if (index < 0 || current->children[index] == NULL) {
            return NULL;
        }
        current = current->children[index];
    }

    return current;
}

static void print_completions(const TrieNode *node, char *word, size_t depth,
                              int *number_found) {
    if (node == NULL) {
        return;
    }

    if (node->is_end_of_word) {
        word[depth] = '\0';
        printf("  %s\n", word);
        (*number_found)++;
    }

    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (node->children[i] != NULL) {
            word[depth] = (char)('a' + i);
            print_completions(node->children[i], word, depth + 1, number_found);
        }
    }
}

static int autocomplete(TrieNode *root, const char *prefix) {
    TrieNode *prefix_node = find_prefix_node(root, prefix);
    if (prefix_node == NULL) {
        return 0;
    }

    char word[WORD_BUFFER_SIZE];
    size_t prefix_length = strlen(prefix);
    if (prefix_length >= sizeof(word)) {
        return 0;
    }
    strcpy(word, prefix);

    int number_found = 0;
    print_completions(prefix_node, word, prefix_length, &number_found);
    return number_found;
}

static int load_dictionary(TrieNode *root, const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        perror("Error opening dictionary");
        return 0;
    }

    char word[WORD_BUFFER_SIZE];
    int loaded = 0;
    while (fgets(word, sizeof(word), file) != NULL) {
        word[strcspn(word, "\r\n")] = '\0';
        if (word[0] != '\0' && insert_word(root, word)) {
            loaded++;
        }
    }

    fclose(file);
    return loaded;
}

static void free_trie(TrieNode *node) {
    if (node == NULL) {
        return;
    }

    for (int i = 0; i < ALPHABET_SIZE; i++) {
        free_trie(node->children[i]);
    }
    free(node);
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
    TrieNode *root = create_node();
    char line[WORD_BUFFER_SIZE];

    printf("Trie Autocomplete\n");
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
            int loaded = load_dictionary(root, argument);
            printf("Loaded %d new word(s).\n", loaded);
        } else if (strcmp(command, "search") == 0) {
            if (argument[0] == '\0') {
                printf("Usage: search <prefix>\n");
                continue;
            }
            printf("Suggestions for '%s':\n", argument);
            int found = autocomplete(root, argument);
            if (found == 0) {
                printf("  No suggestions found.\n");
            }
        } else if (strcmp(command, "insert") == 0) {
            if (argument[0] == '\0') {
                printf("Usage: insert <word>\n");
                continue;
            }
            if (insert_word(root, argument)) {
                printf("Inserted '%s'.\n", argument);
            } else {
                printf("Word was not inserted. Use letters A-Z only, or it already exists.\n");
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
    return 0;
}
