#include <graph-reachability/reachability.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int checks = 0;
static int failures = 0;

#define CHECK(test) do {                                                       \
    ++checks;                                                                  \
    if (!(test)) {                                                             \
        ++failures;                                                            \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #test);       \
    }                                                                          \
} while (0)

int main(void)
{
    size_t bytes = 999;
    unsigned char chain[9] = {0, 1, 0, 0, 0, 1, 0, 0, 0};
    unsigned char self[4] = {1, 0, 0, 0};
    unsigned char cycle[4] = {0, 1, 1, 0};
    unsigned char raw2[4] = {0, 7, 0, 0};
    unsigned char raw1[1] = {7};
    unsigned char small[9] = {0, 1, 0, 0, 0, 1, 0, 0, 0};
    const unsigned char before[9] = {0, 1, 0, 0, 0, 1, 0, 0, 0};
    unsigned char extra[3] = {0, 9, 9};

    /* Required capacity is n*n with overflow checking. */
    CHECK(greach_required_bytes(0, &bytes) == GREACH_OK && bytes == 0);
    CHECK(greach_required_bytes(4, &bytes) == GREACH_OK && bytes == 16);
    bytes = 999;
    CHECK(greach_required_bytes(2, NULL) == GREACH_ERROR_INVALID_ARGUMENT);
    CHECK(greach_required_bytes(SIZE_MAX, &bytes) == GREACH_ERROR_SIZE_OVERFLOW);
    CHECK(bytes == 999);

    /* A 0->1->2 chain gains 0->2; diagonals stay zero (non-empty paths only). */
    CHECK(greach_closure(chain, 3, sizeof chain) == GREACH_OK);
    CHECK(chain[2] == 1 && chain[0] == 0 && chain[4] == 0 && chain[8] == 0);

    /* Self-loops and cycles make diagonals nonzero; raw nonzero bytes are
       interpreted by truth value, not normalized when the loop does not
       write them. */
    CHECK(greach_closure(self, 2, sizeof self) == GREACH_OK);
    CHECK(self[0] != 0 && self[1] == 0 && self[2] == 0 && self[3] == 0);
    CHECK(greach_closure(cycle, 2, sizeof cycle) == GREACH_OK);
    CHECK(cycle[0] != 0 && cycle[1] != 0 && cycle[2] != 0 && cycle[3] != 0);
    CHECK(greach_closure(raw2, 2, sizeof raw2) == GREACH_OK);
    CHECK(raw2[0] == 0 && raw2[1] == 7 && raw2[2] == 0 && raw2[3] == 0);
    CHECK(greach_closure(raw1, 1, sizeof raw1) == GREACH_OK);
    CHECK(raw1[0] == 1);

    /* Failure precedence: size overflow before null matrix before capacity. */
    CHECK(greach_closure(NULL, 0, 0) == GREACH_OK);
    CHECK(greach_closure(NULL, 1, 0) == GREACH_ERROR_INVALID_ARGUMENT);
    CHECK(greach_closure(NULL, 2, 0) == GREACH_ERROR_INVALID_ARGUMENT);
    CHECK(greach_closure(NULL, SIZE_MAX, 0) == GREACH_ERROR_SIZE_OVERFLOW);
    CHECK(greach_closure(NULL, SIZE_MAX / 2 + 1, 0) == GREACH_ERROR_SIZE_OVERFLOW);

    /* Insufficient capacity leaves every byte of the matrix untouched. */
    CHECK(greach_closure(small, 3, 8) == GREACH_ERROR_BUFFER_TOO_SMALL);
    CHECK(memcmp(small, before, sizeof small) == 0);

    /* Extra capacity is allowed; bytes outside n*n are not touched. */
    CHECK(greach_closure(extra, 1, sizeof extra) == GREACH_OK);
    CHECK(extra[0] == 0 && extra[1] == 9 && extra[2] == 9);

    /* Stable status names. */
    CHECK(strcmp(greach_status_name(GREACH_OK), "OK") == 0);
    CHECK(strcmp(greach_status_name(GREACH_ERROR_INVALID_ARGUMENT),
                 "INVALID_ARGUMENT") == 0);
    CHECK(strcmp(greach_status_name(GREACH_ERROR_SIZE_OVERFLOW),
                 "SIZE_OVERFLOW") == 0);
    CHECK(strcmp(greach_status_name(GREACH_ERROR_BUFFER_TOO_SMALL),
                 "BUFFER_TOO_SMALL") == 0);
    CHECK(strcmp(greach_status_name((greach_status)99), "UNKNOWN") == 0);

    printf("GRAPH_CONSUMER version=0.1.0 checks=%d failures=%d\n", checks, failures);
    return failures ? 1 : 0;
}
