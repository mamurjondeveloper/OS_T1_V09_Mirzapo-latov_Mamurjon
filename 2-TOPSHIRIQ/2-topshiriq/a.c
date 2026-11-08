#include <stdio.h>
#include <stdlib.h>

void reverse_word(char *start, char *end) {
    while (start < end) {
        char temp = *start;
        *start = *end;
        *end = temp;
        start++;
        end--;
    }
}

void reverse_each_word(char *str) {
    char *word_start = NULL;
    char *curr = str;

    while (*curr != '\0') {
        if (*curr != ' ' && *curr != '\t' && word_start == NULL) {
            word_start = curr;
        } else if ((*curr == ' ' || *curr == '\t') && word_start != NULL) {
            reverse_word(word_start, curr - 1);
            word_start = NULL;
        }
        curr++;
    }

    if (word_start != NULL) {
        reverse_word(word_start, curr - 1);
    }
}

int main() {
    size_t capacity = 256;
    char *str = malloc(capacity * sizeof(char));
    if (str == NULL) {
        printf("Xotira ajratishda xatolik!\n");
        return 1;
    }

    if (fgets(str, (int)capacity, stdin) == NULL) {
        free(str);
        return 1;
    }

    char *ptr = str;
    while (*ptr != '\0') {
        if (*ptr == '\n') {
            *ptr = '\0';
            break;
        }
        ptr++;
    }

    size_t len = ptr - str;
    char *temp = realloc(str, (len + 1) * sizeof(char));
    if (temp != NULL) {
        str = temp;
    }

    printf("Dastlabki satr: %s\n", str);
    reverse_each_word(str);
    printf("Natijaviy satr: %s\n", str);

    free(str);
    return 0;
}
