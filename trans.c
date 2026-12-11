/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int values[8];

    if (M == 64 && N == 64) {
        for (int row = 0; row < N; row += 8) {
            for (int col = 0; col < M; col += 8) {
                /* Write the upper-left quadrant and stage the upper-right in B. */
                for (int i = 0; i < 4; i++) {
                    for (int j = 0; j < 8; j++)
                        values[j] = A[row + i][col + j];
                    for (int j = 0; j < 4; j++)
                        B[col + j][row + i] = values[j];
                    for (int j = 0; j < 4; j++)
                        B[col + j][row + i + 4] = values[j + 4];
                }

                /* Move the staged values before overwriting them with the lower-left. */
                for (int j = 0; j < 4; j++) {
                    for (int i = 0; i < 4; i++)
                        values[i] = A[row + i + 4][col + j];
                    for (int i = 0; i < 4; i++)
                        values[i + 4] = B[col + j][row + i + 4];
                    for (int i = 0; i < 4; i++)
                        B[col + j][row + i + 4] = values[i];
                    for (int i = 0; i < 4; i++)
                        B[col + j + 4][row + i] = values[i + 4];
                }

                for (int i = 4; i < 8; i++) {
                    for (int j = 4; j < 8; j++)
                        values[j] = A[row + i][col + j];
                    for (int j = 4; j < 8; j++)
                        B[col + j][row + i] = values[j];
                }
            }
        }
    } else if (M == 32 && N == 32) {
        for (int row = 0; row < N; row += 8) {
            for (int col = 0; col < M; col += 8) {
                for (int i = row; i < row + 8; i++) {
                    for (int j = 0; j < 8; j++)
                        values[j] = A[i][col + j];
                    for (int j = 0; j < 8; j++)
                        B[col + j][i] = values[j];
                }
            }
        }
    } else {
        for (int row = 0; row < N; row += 16) {
            for (int col = 0; col < M; col += 4) {
                for (int i = row; i < row + 16 && i < N; i++) {
                    for (int j = col; j < col + 4 && j < M; j++)
                        B[j][i] = A[i][j];
                }
            }
        }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}

