/* inih -- regression tests for heap-allocation failures
 * SPDX-License-Identifier: BSD-3-Clause
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
#include "../ini.h"

#if INI_USE_STACK || !INI_CUSTOM_ALLOCATOR || !INI_ALLOW_REALLOC
#error This test requires the heap, custom allocators and realloc support.
#endif

static int fail_malloc, fail_realloc_at;
static int realloc_calls, live_blocks, callbacks;

static void expect(int condition, const char* message)
{
    if (!condition) {
        fprintf(stderr, "allocator failure test: %s\n", message);
        exit(1);
    }
}

void* ini_malloc(size_t size)
{
    void* result;
    if (fail_malloc)
        return NULL;
    result = malloc(size);
    if (result)
        live_blocks++;
    return result;
}

void ini_free(void* ptr)
{
    if (ptr) {
        live_blocks--;
        expect(live_blocks >= 0, "more frees than allocations");
    }
    free(ptr);
}

void* ini_realloc(void* ptr, size_t size)
{
    realloc_calls++;
    if (realloc_calls == fail_realloc_at)
        return NULL;
    return realloc(ptr, size);
}

static int handler(void* user, const char* section,
                   const char* name, const char* value)
{
    (void)user;
    expect(strcmp(section, "section") == 0, "unexpected section");
    expect(strcmp(name, "key") == 0, "unexpected key");
    expect(strcmp(value, "0123456789012345678901234567890123456789") == 0,
           "incomplete value reached the handler");
    callbacks++;
    return 1;
}

static void parse_case(const char* name, int malloc_failure,
                       int realloc_failure, int expected_error,
                       int expected_callbacks, int expected_reallocs)
{
    static const char input[] =
        "[section]\nkey=0123456789012345678901234567890123456789\n";
    int result;
    expect(live_blocks == 0, "previous parse leaked its buffer");
    fail_malloc = malloc_failure;
    fail_realloc_at = realloc_failure;
    realloc_calls = callbacks = 0;
    result = ini_parse_string(input, handler, NULL);
    expect(result == expected_error, "wrong parse result");
    expect(callbacks == expected_callbacks, "unexpected handler call");
    expect(realloc_calls == expected_reallocs, "wrong growth path");
    expect(live_blocks == 0, "parse buffer was not freed");
    printf("%s: result=%d callbacks=%d reallocs=%d live=%d\n",
           name, result, callbacks, realloc_calls, live_blocks);
}

int main(void)
{
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    parse_case("initial_malloc_failure", 1, 0, -2, 0, 0);
    parse_case("first_realloc_failure", 0, 1, -2, 0, 1);
    parse_case("second_realloc_failure", 0, 2, -2, 0, 2);
    parse_case("success_after_failures", 0, 0, 0, 1, 2);
    return 0;
}
