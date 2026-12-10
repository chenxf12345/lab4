/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    /* 第三阶段：8×8 分块，8 个局部累加器暂存 C 的行片段。
     * sum 数组按 8 个 int 计入限制，加上 a 共 9 个非循环变量。
     */
    int sum[8];
    int a;

    for (int row = 0; row < N; row += 8) {
        for (int col = 0; col < N; col += 8) {
            for (int kk = 0; kk < M; kk += 8) {
                for (int i = row; i < row + 8 && i < N; i++) {
                    /* 第一段从零开始，后续段接着已有部分和累加。 */
                    for (int j = col; j < col + 8 && j < N; j++) {
                        sum[j - col] = (kk == 0) ? 0 : C[i][j];
                    }
                    for (int k = kk; k < kk + 8 && k < M; k++) {
                        a = A[i][k];
                        for (int j = col; j < col + 8 && j < N; j++) {
                            sum[j - col] += a * B[k][j];
                        }
                    }
                    /* 完成一段 k 的累加后才写回 C，避免每次乘加都访问 C。 */
                    for (int j = col; j < col + 8 && j < N; j++) {
                        C[i][j] = sum[j - col];
                    }
                }
            }
        }
    }
}

/* 保留第一阶段的 i-k-j 版本，供实验报告对照。 */
char mul_ikj_desc[] = "Experiment: i-k-j multiply";
void mul_ikj(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    /* 第一阶段优化：i-k-j 循环顺序，固定 A 元素后连续使用。 */
    int a;

    /* C 的初值不确定，累加前必须清零。 */
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            C[i][j] = 0;
        }
    }

    for (int i = 0; i < N; i++) {
        for (int k = 0; k < M; k++) {
            a = A[i][k];
            /* B 和 C 都沿行访问，a 在整段循环中复用。 */
            for (int j = 0; j < N; j++) {
                C[i][j] += a * B[k][j];
            }
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/* 第二阶段：普通 8×8 分块，每次乘加仍直接读写 C。 */
char mul_block_desc[] = "Experiment: simple 8x8 blocking";
void mul_block(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int a;
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            C[i][j] = 0;
        }
    }
    for (int row = 0; row < N; row += 8) {
        for (int col = 0; col < N; col += 8) {
            for (int kk = 0; kk < M; kk += 8) {
                for (int i = row; i < row + 8 && i < N; i++) {
                    for (int k = kk; k < kk + 8 && k < M; k++) {
                        a = A[i][k];
                        for (int j = col; j < col + 8 && j < N; j++) {
                            C[i][j] += a * B[k][j];
                        }
                    }
                }
            }
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
    registerMulFunction(mul_ikj, mul_ikj_desc);
    registerMulFunction(mul_block, mul_block_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
