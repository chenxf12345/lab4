/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

/* 每轮从空缓存开始：装入 count 个不同块，再检查是否全部保留。
 * 只判断是否全部命中，不根据缺失次数推算容量。
 */
static int all_fit(int count, uint32_t stride)
{
    cache_flush();
    for (int i = 0; i < count; i++)
        cache_load((uint32_t)i * stride);
    for (int i = 0; i < count; i++) {
        if (!cache_load((uint32_t)i * stride))
            return 0;
    }
    return 1;
}

/* 重建同一前缀，每次只探测一个块，避免回读缺失引发连锁替换。
 * 装满 0..E-1，命中 0，再装入新块 E：LRU 换出 1，FIFO 换出 0。
 */
static int policy_probe(int E, uint32_t stride, int probe)
{
    cache_flush();
    for (int i = 0; i < E; i++)
        cache_load((uint32_t)i * stride);
    cache_load(0);
    cache_load((uint32_t)E * stride);
    return cache_load((uint32_t)probe * stride);
}

void solve(void)
{
    int b;
    int s;
    int E;
    int policy = POLICY_LRU;
    int write_allocate;
    /* 题目给定 b+s <= 7+9=16，因此这些地址必定同组、不同 tag。 */
    const uint32_t same_set_stride = UINT32_C(1) << 16;

    /* B=2^b。每个候选都清空，再比较地址 0 与偏移 2^b。 */
    for (b = 3; b <= 7; b++) {
        cache_flush();
        cache_load(0);
        if (!cache_load(UINT32_C(1) << b))
            break;
    }

    /* 同组的 E 个块恰好放得下，E+1 个块一定不能全部保留。 */
    for (E = 1; E <= 16; E++) {
        if (!all_fit(E + 1, same_set_stride))
            break;
    }

    /* 按用户提出的总容量法测组数：连续块会依次分配到不同组。
     * 对候选 S=2^s，装入 E*S+1 个连续块。
     * 若候选 S 小于真实组数，仍放得下；第一次放不下时即为真实 s。
     * s 是位数，S 才是组数；report 接收小写 s。
     */
    for (s = 1; s <= 9; s++) {
        if (!all_fit(E * (1 << s) + 1, UINT32_C(1) << b))
            break;
    }

    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0);

    if (E > 1) {
        int could_lru = 1;
        int could_fifo = 1;
        /* RANDOM 可能偶然模仿确定性策略，重复独立重建并检查两个块。
         * flush 不重置随机数发生器。有限次测试只能降低随机误判概率。
         */
        for (int trial = 0; trial < 32; trial++) {
            int hit0 = policy_probe(E, same_set_stride, 0);
            int hit1 = policy_probe(E, same_set_stride, 1);
            if (hit0 != 1 || hit1 != 0)
                could_lru = 0;
            if (hit0 != 0 || hit1 != 1)
                could_fifo = 0;
            if (!could_lru && !could_fifo)
                break;
        }
        if (could_lru)
            policy = POLICY_LRU;
        else if (could_fifo)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    report(b, s, E, policy, write_allocate);
}
