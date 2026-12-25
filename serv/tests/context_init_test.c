#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail_allocation;
static unsigned int wakeup_count;
static uint32_t count_seen_at_wakeup;

static void *test_realloc(void *ptr, size_t size);

#define SLOT0_ORIGIN 0x1000
#define SLOT1_ORIGIN 0x2000
#ifndef MSG_CONFIRM
#define MSG_CONFIRM 0
#endif
#define realloc test_realloc
#include "../serv.c"
#undef realloc

static void *test_realloc(void *ptr, size_t size)
{
    if (fail_allocation) {
        return NULL;
    }

    void *result = malloc(size);
    assert(result != NULL);
    memset(result, 0xA5, size);
    free(ptr);
    return result;
}

void wakeup_controller(void)
{
    wakeup_count++;
    count_seen_at_wakeup = pico_count;
}

void log_err(const char *fmt, ...)
{
    (void)fmt;
}

void log_info(const char *fmt, ...)
{
    (void)fmt;
}

static int all_zero(const void *data, size_t size)
{
    const uint8_t *bytes = data;

    for (size_t i = 0; i < size; i++) {
        if (bytes[i] != 0) {
            return 0;
        }
    }
    return 1;
}

static void reset_state(void)
{
    free(pico_ctxs);
    pico_ctxs = NULL;
    pico_count = 0;
    fail_allocation = 0;
    wakeup_count = 0;
    count_seen_at_wakeup = 0;
}

static void test_context_is_initialized(void)
{
    reset_state();

    assert(add_to_ctxs(42) == 0);

    assert(pico_ctxs != NULL);
    assert(pico_count == 1);
    assert(wakeup_count == 1);
    assert(count_seen_at_wakeup == 1);

    const pico_ctx_t *ctx = &pico_ctxs[0];
    assert(ctx->fd == 42);
    assert(ctx->cur_slot_id == 0xFF);
    assert(ctx->intern_state == INIT);
    assert(ctx->role == ROLE_UNKNOWN);
    assert(ctx->packet_callback == NULL);
    assert(ctx->is_connected == 0);
    assert(ctx->pico_id == 0);
    assert(ctx->slot_to_update == 0);
    assert(ctx->trigger_water_time_ms == 0);
    assert(all_zero(ctx->pico_name, sizeof(ctx->pico_name)));
    assert(all_zero(&ctx->watering_ctx, sizeof(ctx->watering_ctx)));
    assert(all_zero(&ctx->out_buf, sizeof(ctx->out_buf)));
    assert(all_zero(ctx->recv_buf, sizeof(ctx->recv_buf)));

    pthread_mutex_destroy(&pico_ctxs[0].pico_mut);
}

static void test_allocation_failure_preserves_state(void)
{
    reset_state();
    fail_allocation = 1;

    assert(add_to_ctxs(42) == -1);

    assert(pico_ctxs == NULL);
    assert(pico_count == 0);
    assert(wakeup_count == 0);
}

int main(void)
{
    test_context_is_initialized();
    test_allocation_failure_preserves_state();
    reset_state();
    puts("context initialization tests passed");
    return 0;
}
