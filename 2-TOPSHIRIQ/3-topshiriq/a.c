#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main() {
    int rows = 3;
    int cols = 6;

    int **matrix = malloc(rows * sizeof(int *));
    if (matrix == NULL) {
        printf("Xotira ajratishda xatolik!\n");
        return 1;
    }

    for (int i = 0; i < rows; i++) {
        *(matrix + i) = malloc(cols * sizeof(int));
        if (*(matrix + i) == NULL) {
            for (int k = 0; k < i; k++) {
                free(*(matrix + k));
            }
            free(matrix);
            return 1;
        }
    }

    srand(time(NULL));

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            *(*(matrix + i) + j) = rand() % 90 + 10;
        }
    }

    printf("Matritsa (3x6):\n");
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            printf("%5d", *(*(matrix + i) + j));
        }
        printf("\n");
    }

    printf("\nHar bir ustun o'rtachasi:\n");
    for (int j = 0; j < cols; j++) {
        int sum = 0;
        for (int i = 0; i < rows; i++) {
            sum += *(*(matrix + i) + j);
        }
        double avg = (double)sum / rows;
        printf("%d-ustun: yig'indi = %3d, o'rtacha = %.2f\n", j + 1, sum, avg);
    }

    for (int i = 0; i < rows; i++) {
        free(*(matrix + i));
    }
    free(matrix);

    return 0;
}
