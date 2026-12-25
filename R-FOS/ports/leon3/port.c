/* Cooperative flat-register task context port for QEMU leon3_generic.
 * This is an emulator development port: tasks switch only when they call a
 * kernel park/yield operation.  It is not a pre-emptive LEON4/GR740 port. */
#include "private.h"
#include "leon3.h"
#include <stddef.h>

extern void *memset(void *dst, int value, size_t count);

#define RF_TASK_STACK_BYTES 8192u
#define RF_INITIAL_SAVE_AREA 64u

typedef struct {
    uint32_t sp;     /* offset 0 */
    uint32_t pc;     /* offset 4: resume target */
    uint32_t o7;     /* offset 8 */
    uint32_t pad;    /* offset 12 */
    uint32_t l[8];   /* offset 16 */
    uint32_t i[8];   /* offset 48 */
} rf_switch_ctx;

_Static_assert(sizeof(rf_switch_ctx) == 80u, "switch context size");
_Static_assert(offsetof(rf_switch_ctx, sp) == 0u, "sp offset");
_Static_assert(offsetof(rf_switch_ctx, pc) == 4u, "pc offset");
_Static_assert(offsetof(rf_switch_ctx, o7) == 8u, "o7 offset");
_Static_assert(offsetof(rf_switch_ctx, l) == 16u, "l offset");
_Static_assert(offsetof(rf_switch_ctx, i) == 48u, "i offset");

extern void rf_leon3_switch(rf_switch_ctx *from, rf_switch_ctx *to);
extern void rf_leon3_task_returned(void);

static rf_switch_ctx scheduler_ctx;
static rf_switch_ctx task_ctx[RF_TASKS];
static uint32_t task_stacks[RF_TASKS][RF_TASK_STACK_BYTES / 4u] __attribute__((aligned(8)));
static bool active;
static bool created[RF_TASKS];
static unsigned current_task = RF_TASKS;

bool port_begin(void) {
    if (active) {
        return false;
    }
    for (unsigned i = 0; i < RF_TASKS; ++i) {
        created[i] = false;
    }
    current_task = RF_TASKS;
    active = true;
    return true;
}

bool port_end(void) {
    if (!active) {
        return false;
    }
    for (unsigned i = 0; i < RF_TASKS; ++i) {
        if (created[i]) {
            return false;
        }
    }
    active = false;
    return true;
}

bool port_create(unsigned index, void (*start)(void)) {
    if (!active || index >= RF_TASKS || !start || created[index]) {
        return false;
    }
    uint8_t *base = (uint8_t *)task_stacks[index];
    memset(base, 0, RF_TASK_STACK_BYTES);
    uint32_t sp = (uint32_t)(uintptr_t)(base + RF_TASK_STACK_BYTES - RF_INITIAL_SAVE_AREA);
    uint32_t entry = (uint32_t)(uintptr_t)start;
    task_ctx[index] = (rf_switch_ctx){0};
    task_ctx[index].sp = sp;
    task_ctx[index].pc = entry;
    /* A normal flat C callee returns to o7+8; point abnormal return at a trap. */
    task_ctx[index].o7 = (uint32_t)(uintptr_t)rf_leon3_task_returned - 8u;
    created[index] = true;
    return true;
}

void port_delete(unsigned index) {
    if (index < RF_TASKS) {
        created[index] = false;
        task_ctx[index] = (rf_switch_ctx){0};
    }
}

void port_enter(unsigned index) {
    if (!active || index >= RF_TASKS || !created[index]) {
        /* Core only dispatches created slots; invalid entry is a port fault. */
        rf_console_puts("\n[FATAL] port_enter invalid slot\n");
        for (;;) {
        }
    }
    current_task = index;
    rf_leon3_switch(&scheduler_ctx, &task_ctx[index]);
    current_task = RF_TASKS;
}

void port_leave(void) {
    if (!active || current_task >= RF_TASKS || !created[current_task]) {
        rf_console_puts("\n[FATAL] port_leave without task\n");
        for (;;) {
        }
    }
    rf_leon3_switch(&task_ctx[current_task], &scheduler_ctx);
}
