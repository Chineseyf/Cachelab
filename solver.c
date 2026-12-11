/*
 * solver.c - Infer the mystery cache's settings through its probe API.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

static int all_resident(uint32_t stride, int count)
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

static int eviction_victim(uint32_t stride, int ways)
{
    cache_flush();
    for (int i = 0; i < ways; i++)
        cache_load((uint32_t)i * stride);

    cache_load(0);
    cache_load((uint32_t)ways * stride);

    /* Before the first miss, no readback can evict another line. */
    for (int i = 0; i < ways; i++) {
        if (!cache_load((uint32_t)i * stride))
            return i;
    }
    return -1;
}

static int find_policy(uint32_t stride, int ways)
{
    if (ways == 1)
        return POLICY_LRU;

    int victim = eviction_victim(stride, ways);
    if (victim != 0 && victim != 1)
        return POLICY_RANDOM;

    for (int trial = 1; trial < 128; trial++) {
        if (eviction_victim(stride, ways) != victim)
            return POLICY_RANDOM;
    }
    return victim == 0 ? POLICY_FIFO : POLICY_LRU;
}

void solve(void)
{
    int b = 0;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* A stride that skips all nine possible index bits stays in one set. */
    uint32_t stride = 1u << (b + 9);
    int ways = 1;
    while (ways < 16 && all_resident(stride, ways + 1))
        ways++;

    /* A shorter stride spreads these ways + 1 blocks across multiple sets. */
    int s = 1;
    while (s < 9 && all_resident(1u << (b + s), ways + 1))
        s++;

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);

    int policy = find_policy(1u << (b + s), ways);
    report(b, s, ways, policy, write_allocate);
}
