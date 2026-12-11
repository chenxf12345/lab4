/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
/*
 * trans.c - 矩阵转置：B = A 的转置。
 *
 * 每个转置函数都必须采用以下形式的函数原型：
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * 评测通过统计缓存缺失次数来评价转置函数的性能。
 * 模拟缓存容量为 1KB，采用直接映射，缓存块大小为 32 字节。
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
/*
 * transpose_submit - 这是 Part B 用于评分的转置函数。
 * 不要修改描述字符串 "Transpose submission"，
 * 因为评测驱动程序通过该字符串识别需要评分的转置函数。
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    /* 8 个暂存变量；循环变量只用于遍历。 */
    int t0, t1, t2, t3, t4, t5, t6, t7;

    if (M == 32 && N == 32) {
        for (int row = 0; row < N; row += 8) {
            for (int col = 0; col < M; col += 8) {
                for (int i = row; i < row + 8; i++) {
                    /* 先读完一段 A，避免写 B 时反复赶走未读完的 A 块。 */
                    t0 = A[i][col];
                    t1 = A[i][col + 1];
                    t2 = A[i][col + 2];
                    t3 = A[i][col + 3];
                    t4 = A[i][col + 4];
                    t5 = A[i][col + 5];
                    t6 = A[i][col + 6];
                    t7 = A[i][col + 7];
                    B[col][i] = t0;
                    B[col + 1][i] = t1;
                    B[col + 2][i] = t2;
                    B[col + 3][i] = t3;
                    B[col + 4][i] = t4;
                    B[col + 5][i] = t5;
                    B[col + 6][i] = t6;
                    B[col + 7][i] = t7;
                }
            }
        }
    } else if (M == 64 && N == 64) {
        for (int row = 0; row < N; row += 8) {
            for (int col = 0; col < M; col += 8) {
                /* 上半部分：a 转置到最终位置，b 暂存在 B 的右上。 */
                for (int i = row; i < row + 4; i++) {
                    t0 = A[i][col];
                    t1 = A[i][col + 1];
                    t2 = A[i][col + 2];
                    t3 = A[i][col + 3];
                    t4 = A[i][col + 4];
                    t5 = A[i][col + 5];
                    t6 = A[i][col + 6];
                    t7 = A[i][col + 7];
                    B[col][i] = t0;
                    B[col + 1][i] = t1;
                    B[col + 2][i] = t2;
                    B[col + 3][i] = t3;
                    B[col][i + 4] = t4;
                    B[col + 1][i + 4] = t5;
                    B[col + 2][i + 4] = t6;
                    B[col + 3][i + 4] = t7;
                }

                /* 先读出暂存值，再用 c 覆盖右上，把暂存的 b 搬到左下。 */
                for (int j = col; j < col + 4; j++) {
                    t0 = B[j][row + 4];
                    t1 = B[j][row + 5];
                    t2 = B[j][row + 6];
                    t3 = B[j][row + 7];
                    t4 = A[row + 4][j];
                    t5 = A[row + 5][j];
                    t6 = A[row + 6][j];
                    t7 = A[row + 7][j];
                    B[j][row + 4] = t4;
                    B[j][row + 5] = t5;
                    B[j][row + 6] = t6;
                    B[j][row + 7] = t7;
                    B[j + 4][row] = t0;
                    B[j + 4][row + 1] = t1;
                    B[j + 4][row + 2] = t2;
                    B[j + 4][row + 3] = t3;
                }

                /* 最后完成 d 的转置。 */
                for (int i = row + 4; i < row + 8; i++) {
                    t0 = A[i][col + 4];
                    t1 = A[i][col + 5];
                    t2 = A[i][col + 6];
                    t3 = A[i][col + 7];
                    B[col + 4][i] = t0;
                    B[col + 5][i] = t1;
                    B[col + 6][i] = t2;
                    B[col + 7][i] = t3;
                }
            }
        }
    } else {
        /* 不规则尺寸采用 16×16 分块，并检查边界。
         * 块内固定 j、递增 i，让 B[j][i] 沿行连续写入。
         * A 的读取虽跨行，分块仍让相邻列的复用集中发生。
         */
        for (int row = 0; row < N; row += 16) {
            for (int col = 0; col < M; col += 16) {
                for (int j = col; j < col + 16 && j < M; j++) {
                    for (int i = row; i < row + 16 && i < N; i++) {
                        B[j][i] = A[i][j];
                    }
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
 * 你可以在下面定义其他转置函数。
 * 模板已经提供了一个简单的转置函数，帮助你入门。
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
/*
 * trans - 一个简单的基准转置函数，没有针对缓存进行优化。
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
/*
 * registerFunctions - 将你的转置函数注册到评测驱动程序中。
 * 运行时，驱动程序会评测每个已注册的函数，并汇总它们的性能。
 * 这样可以方便地试验和比较不同的转置策略。
 */
void registerFunctions()
{
    /* Register your solution function */
    /* 注册你提交用于评分的转置函数。 */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    /* 注册其他用于试验或比较的转置函数。 */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
/*
 * is_transpose - 这个辅助函数检查 B 是否为 A 的转置。
 * 原注释建议在转置函数返回前调用它来检查结果是否正确。
 * 注意：本次实验的正式提交要求禁止在转置函数中调用辅助函数，
 * 因此提交实现应遵循实验要求，通过评测程序检查正确性。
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

