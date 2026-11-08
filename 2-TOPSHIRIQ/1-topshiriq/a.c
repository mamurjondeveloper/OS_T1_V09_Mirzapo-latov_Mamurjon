#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main() {
    int n = 18;
    int *p = malloc(n * sizeof(int));
    if (p == NULL) {
        printf("Xotira ajratishda xatolik!\n");
        return 1;
    }

    srand(time(NULL));

    for (int i = 0; i < n; i++) {
        *(p + i) = rand() % 101 - 50;
    }

    printf("Dastlabki massiv:\n");
    for (int i = 0; i < n; i++) {
        printf("%d ", *(p + i));
    }
    printf("\n\n");

    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (*(p + j) > *(p + j + 1)) {
                int temp = *(p + j);
                *(p + j) = *(p + j + 1);
                *(p + j + 1) = temp;
            }
        }
    }

    printf("Saralangan massiv:\n");
    for (int i = 0; i < n; i++) {
        printf("%d ", *(p + i));
    }
    printf("\n");

    free(p);
    return 0;
}
