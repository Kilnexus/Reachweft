#include <graph-reachability/reachability.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long long g_checks;
static unsigned long long g_graphs;

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_checks;                                                          \
        if (!(cond)) {                                                       \
            fprintf(stderr, "CHECK failed at %s:%d: %s\n", __FILE__,         \
                    __LINE__, #cond);                                        \
            return 1;                                                        \
        }                                                                    \
    } while (0)

/* Per-source BFS on the same adjacency matrix.  The queue is caller-owned;
   it must hold at least n elements.  The BFS records only paths with at least
   one edge, so a diagonal bit is set only for a self-loop or a cycle. */
static void bfs_matrix(const unsigned char *adj, size_t n,
                       unsigned char *out, size_t *queue) {
    memset(out, 0, n * n);
    if (n == 0) return;
    for (size_t source = 0; source < n; ++source) {
        size_t head = 0, tail = 0;
        unsigned char *seen = out + source * n;
        for (size_t j = 0; j < n; ++j) {
            if (adj[source * n + j]) {
                seen[j] = 1;
                queue[tail++] = j;
            }
        }
        while (head < tail) {
            size_t k = queue[head++];
            for (size_t j = 0; j < n; ++j) {
                if (!seen[j] && adj[k * n + j]) {
                    seen[j] = 1;
                    queue[tail++] = j;
                }
            }
        }
    }
}

static int test_exhaustive_0_to_4(void) {
    unsigned char adj[16], got[16], expected[16];
    size_t queue[4];
    unsigned long long total = 0;
    for (size_t n = 0; n <= 4; ++n) {
        uint32_t limit = n == 0 ? 1u : (1u << (n * n));
        for (uint32_t mask = 0; mask < limit; ++mask) {
            memset(adj, 0, sizeof adj);
            for (size_t i = 0; i < n * n; ++i) {
                adj[i] = (unsigned char)((mask >> i) & 1u);
            }
            memcpy(got, adj, sizeof got);
            greach_status st =
                greach_closure(got, n, n * n);
            CHECK(st == GREACH_OK);
            bfs_matrix(adj, n, expected, queue);
            CHECK(memcmp(got, expected, n * n) == 0);
            ++total;
        }
    }
    CHECK(total == 66067ull);
    g_graphs += total;
    printf("exhaustive_0_to_4 graphs=%llu\n", total);
    return 0;
}

static int test_self_loops_and_acyclic(void) {
    /* Self-loop at 0 and 2, plus 0->1 and 1->2. */
    unsigned char cyclic[9] = {
        1, 1, 0,
        0, 0, 1,
        0, 0, 1
    };
    unsigned char expected[9];
    size_t queue[3];
    unsigned char got[9];
    memcpy(got, cyclic, sizeof got);
    CHECK(greach_closure(got, 3, sizeof got) ==
          GREACH_OK);
    bfs_matrix(cyclic, 3, expected, queue);
    CHECK(memcmp(got, expected, sizeof got) == 0);
    CHECK(got[0] == 1 && got[4] == 0 && got[8] == 1);
    CHECK(got[1] == 1 && got[2] == 1 && got[5] == 1);

    /* Acyclic 0->1->2: no diagonal reachability may be invented. */
    unsigned char acyclic[9] = {
        0, 1, 0,
        0, 0, 1,
        0, 0, 0
    };
    memcpy(got, acyclic, sizeof got);
    CHECK(greach_closure(got, 3, sizeof got) ==
          GREACH_OK);
    bfs_matrix(acyclic, 3, expected, queue);
    CHECK(memcmp(got, expected, sizeof got) == 0);
    CHECK(got[2] == 1 && got[4] == 0 && got[6] == 0 && got[8] == 0);
    printf("self_loop_and_acyclic ok\n");
    return 0;
}

static int test_disconnected_and_nonzero_bytes(void) {
    /* Two disconnected components, one cycle, isolated vertices, self-loop. */
    unsigned char adj[25];
    unsigned char got[25], expected[25];
    size_t queue[5];
    memset(adj, 0, sizeof adj);
    adj[0 * 5 + 1] = 1;
    adj[1 * 5 + 2] = 1;
    adj[2 * 5 + 1] = 1; /* 1<->2 cycle; 0 reaches 1 and 2 */
    adj[3 * 5 + 3] = 1; /* disconnected self-loop */
    memcpy(got, adj, sizeof got);
    CHECK(greach_closure(got, 5, sizeof got) ==
          GREACH_OK);
    bfs_matrix(adj, 5, expected, queue);
    CHECK(memcmp(got, expected, sizeof got) == 0);
    CHECK(got[0 * 5 + 1] == 1 && got[0 * 5 + 2] == 1);
    CHECK(got[1 * 5 + 1] == 1 && got[1 * 5 + 2] == 1);
    CHECK(got[2 * 5 + 0] == 0 && got[2 * 5 + 3] == 0);
    CHECK(got[3 * 5 + 3] == 1 && got[4 * 5 + 4] == 0);

    /* Nonzero bytes are truth values.  Newly reached pairs are written as 1,
       while pre-existing nonzero direct edges can retain their original byte. */
    unsigned char raw[9] = {
        0, 7, 0,
        0, 0, 255,
        0, 0, 0
    };
    unsigned char raw_expected[9];
    memcpy(got, raw, sizeof raw);
    CHECK(greach_closure(got, 3, sizeof got) ==
          GREACH_OK);
    bfs_matrix(raw, 3, raw_expected, queue);
    for (size_t i = 0; i < 9; ++i) {
        CHECK((got[i] != 0) == (raw_expected[i] != 0));
    }
    CHECK(got[0] == 0 && got[1] == 7 && got[2] == 1);
    CHECK(got[3] == 0 && got[4] == 0 && got[5] == 255);
    CHECK(got[6] == 0 && got[7] == 0 && got[8] == 0);
    printf("disconnected_and_nonzero ok\n");
    return 0;
}

static int test_truth_value_byte_contract(void) {
    /* Existing nonzero edge that the loop does not write: raw 7 stays 7. */
    unsigned char n2[4] = {0, 7, 0, 0};
    unsigned char got2[4];
    memcpy(got2, n2, sizeof got2);
    CHECK(greach_closure(got2, 2, sizeof got2) ==
          GREACH_OK);
    CHECK(memcmp(got2, n2, sizeof n2) == 0);
    CHECK(got2[0] == 0 && got2[1] == 7 && got2[2] == 0 && got2[3] == 0);

    /* A self-loop is truth-preserved but may be normalized to 1 when written:
       n=1 [7] -> [1], n=2 [7,0,0,0] -> [1,0,0,0]. */
    unsigned char n1[1] = {7};
    CHECK(greach_closure(n1, 1, sizeof n1) ==
          GREACH_OK);
    CHECK(n1[0] == 1);
    unsigned char self2[4] = {7, 0, 0, 0};
    CHECK(greach_closure(self2, 2, sizeof self2) ==
          GREACH_OK);
    CHECK(self2[0] == 1 && self2[1] == 0 && self2[2] == 0 && self2[3] == 0);

    /* 0/1 adjacency input produces an exact 0/1 closure. */
    unsigned char ones[9] = {
        0, 1, 0,
        0, 0, 1,
        0, 0, 0
    };
    const unsigned char ones_expected[9] = {
        0, 1, 1,
        0, 0, 1,
        0, 0, 0
    };
    CHECK(greach_closure(ones, 3, sizeof ones) ==
          GREACH_OK);
    CHECK(memcmp(ones, ones_expected, sizeof ones) == 0);
    printf("truth_value_byte_contract ok\n");
    return 0;
}

static int test_large_sparse(void) {
    const size_t n = 257;
    const size_t bytes = n * n;
    unsigned char *adj = (unsigned char *)calloc(bytes, 1);
    unsigned char *got = (unsigned char *)malloc(bytes);
    unsigned char *expected = (unsigned char *)malloc(bytes);
    size_t *queue = (size_t *)malloc(n * sizeof(size_t));
    int failed = 0;
    CHECK(adj && got && expected && queue);
    if (!adj || !got || !expected || !queue) {
        free(adj); free(got); free(expected); free(queue);
        return 1;
    }
    /* Component A: 0 -> 1 -> ... -> 127, then 127 -> 0 (one cycle). */
    for (size_t i = 0; i < 127; ++i) adj[i * n + (i + 1)] = 1;
    adj[127 * n + 0] = 1;
    /* Component B: 130 -> ... -> 199, then 199 -> 130 (independent). */
    for (size_t i = 130; i < 199; ++i) adj[i * n + (i + 1)] = 1;
    adj[199 * n + 130] = 1;
    /* A one-way bridge from A to an otherwise isolated vertex and a
       self-loop on another isolated vertex. */
    adj[0 * n + 200] = 1;
    adj[250 * n + 250] = 1;

    memcpy(got, adj, bytes);
    CHECK(greach_closure(got, n, bytes) ==
          GREACH_OK);
    bfs_matrix(adj, n, expected, queue);
    CHECK(memcmp(got, expected, bytes) == 0);
    CHECK(got[0 * n + 127] == 1 && got[0 * n + 200] == 1);
    CHECK(got[0 * n + 130] == 0 && got[0 * n + 249] == 0);
    CHECK(got[130 * n + 199] == 1 && got[130 * n + 0] == 0);
    CHECK(got[250 * n + 250] == 1 && got[256 * n + 256] == 0);
    free(adj); free(got); free(expected); free(queue);
    printf("large_sparse n=%zu bytes=%zu\n", n, bytes);
    return failed;
}

static int test_safety_and_capacity(void) {
    unsigned char buf[32];
    unsigned char before[32];
    unsigned char small[12];
    size_t out = 12345;
    memset(buf, 0xA5, sizeof buf);
    memcpy(before, buf, sizeof before);

    CHECK(greach_required_bytes(0, &out) ==
          GREACH_OK);
    CHECK(out == 0);
    CHECK(greach_required_bytes(4, &out) ==
          GREACH_OK);
    CHECK(out == 16);
    CHECK(greach_required_bytes(2, NULL) ==
          GREACH_ERROR_INVALID_ARGUMENT);
    CHECK(greach_required_bytes(SIZE_MAX, &out) ==
          GREACH_ERROR_SIZE_OVERFLOW);
    CHECK(greach_required_bytes(SIZE_MAX / 2 + 1, &out) ==
          GREACH_ERROR_SIZE_OVERFLOW);
    CHECK(out == 16); /* unchanged on failed required_bytes */

    /* n*n overflow must be rejected before any matrix access/write. */
    CHECK(greach_closure(buf, SIZE_MAX, sizeof buf) ==
          GREACH_ERROR_SIZE_OVERFLOW);
    CHECK(greach_closure(buf, SIZE_MAX / 2 + 1, sizeof buf) ==
          GREACH_ERROR_SIZE_OVERFLOW);
    CHECK(memcmp(buf, before, sizeof buf) == 0);

    /* NULL pointers with n>0 are invalid, not an acyclic result. */
    CHECK(greach_closure(NULL, 1, 1) ==
          GREACH_ERROR_INVALID_ARGUMENT);
    CHECK(greach_closure(NULL, 4, 16) ==
          GREACH_ERROR_INVALID_ARGUMENT);
    CHECK(greach_closure(NULL, 0, 0) == GREACH_OK);
    CHECK(memcmp(buf, before, sizeof buf) == 0);

    /* Insufficient capacity is rejected before modifying the matrix. */
    CHECK(greach_closure(buf, 3, 8) ==
          GREACH_ERROR_BUFFER_TOO_SMALL);
    CHECK(greach_closure(buf, 4, 15) ==
          GREACH_ERROR_BUFFER_TOO_SMALL);
    CHECK(greach_closure(buf, 1, 0) ==
          GREACH_ERROR_BUFFER_TOO_SMALL);
    CHECK(memcmp(buf, before, sizeof buf) == 0);

    /* n=0 is a successful no-op even when a non-NULL buffer is supplied. */
    CHECK(greach_closure(buf, 0, 0) == GREACH_OK);
    CHECK(memcmp(buf, before, sizeof buf) == 0);

    /* Extra capacity beyond n*n is allowed and trailing bytes stay untouched. */
    memset(small, 0x5A, sizeof small);
    small[0] = 0; small[1] = 1; small[2] = 0; small[3] = 0;
    CHECK(greach_closure(small, 2, sizeof small) ==
          GREACH_OK);
    CHECK(small[0] == 0 && small[1] == 1 && small[2] == 0 && small[3] == 0);
    for (size_t i = 4; i < sizeof small; ++i) CHECK(small[i] == 0x5A);

    CHECK(greach_status_name(GREACH_OK) != NULL);
    CHECK(greach_status_name(
              GREACH_ERROR_INVALID_ARGUMENT) != NULL);
    CHECK(greach_status_name(
              GREACH_ERROR_SIZE_OVERFLOW) != NULL);
    CHECK(greach_status_name(
              GREACH_ERROR_BUFFER_TOO_SMALL) != NULL);
    printf("safety_and_capacity ok\n");
    return 0;
}

static int test_failure_precedence(void) {
    unsigned char buf[16];
    unsigned char before[16];
    memset(buf, 0x5A, sizeof buf);
    memcpy(before, buf, sizeof before);

    /* required_bytes rejects a NULL output before checking n*n overflow. */
    CHECK(greach_required_bytes(SIZE_MAX, NULL) ==
          GREACH_ERROR_INVALID_ARGUMENT);
    CHECK(greach_required_bytes(4, NULL) ==
          GREACH_ERROR_INVALID_ARGUMENT);

    /* Overflow is checked before the NULL matrix: n=2^32 on 64-bit size_t. */
#if SIZE_MAX > 0xFFFFFFFFu
    CHECK(greach_closure(NULL, (size_t)1 << 32, 0) ==
          GREACH_ERROR_SIZE_OVERFLOW);
#endif
    CHECK(greach_closure(NULL, SIZE_MAX, 0) ==
          GREACH_ERROR_SIZE_OVERFLOW);
    CHECK(greach_closure(buf, SIZE_MAX, 0) ==
          GREACH_ERROR_SIZE_OVERFLOW);
    CHECK(memcmp(buf, before, sizeof buf) == 0);

    /* NULL matrix is checked before capacity: n=1/2 with zero capacity is
       INVALID_ARGUMENT, not BUFFER_TOO_SMALL. */
    CHECK(greach_closure(NULL, 1, 0) ==
          GREACH_ERROR_INVALID_ARGUMENT);
    CHECK(greach_closure(NULL, 2, 0) ==
          GREACH_ERROR_INVALID_ARGUMENT);
    CHECK(greach_closure(NULL, 2, 4) ==
          GREACH_ERROR_INVALID_ARGUMENT);
    CHECK(greach_closure(NULL, 0, 0) == GREACH_OK);

    /* A non-NULL matrix with insufficient capacity fails without writing. */
    CHECK(greach_closure(buf, 4, 15) ==
          GREACH_ERROR_BUFFER_TOO_SMALL);
    CHECK(memcmp(buf, before, sizeof buf) == 0);
    printf("failure_precedence ok\n");
    return 0;
}

int main(void) {
    int rc = 0;
    rc |= test_exhaustive_0_to_4();
    rc |= test_self_loops_and_acyclic();
    rc |= test_disconnected_and_nonzero_bytes();
    rc |= test_truth_value_byte_contract();
    rc |= test_large_sparse();
    rc |= test_safety_and_capacity();
    rc |= test_failure_precedence();
    if (rc != 0) {
        fprintf(stderr, "FAILED checks=%llu graphs=%llu\n", g_checks, g_graphs);
        return 1;
    }
    printf("PASS checks=%llu exhaustive_graphs=%llu\n", g_checks, g_graphs);
    return 0;
}
