/* Single-thread host adapter. OS stacks are simulation resources only. */
#define WIN32_LEAN_AND_MEAN
#include "private.h"
#include <windows.h>
static void *main_fiber;
static void *fibers[RF_TASKS];
static void (*bootstrap)(void);
static VOID WINAPI trampoline(void *arg) {
    (void)arg;
    bootstrap();
    /* Task completion always switches back to the dispatcher. */
    for (;;) {
        port_leave();
    }
}
bool port_begin(void) {
    if (IsThreadAFiber()) {
        return false;
    }
    main_fiber = ConvertThreadToFiberEx(NULL, FIBER_FLAG_FLOAT_SWITCH);
    return main_fiber != NULL;
}
bool port_end(void) {
    if (!ConvertFiberToThread()) {
        return false;
    }
    main_fiber = NULL;
    return true;
}
bool port_create(unsigned index, void (*start)(void)) {
    bootstrap = start;
    fibers[index] = CreateFiberEx(0, 0, FIBER_FLAG_FLOAT_SWITCH, trampoline, NULL);
    return fibers[index] != NULL;
}
void port_delete(unsigned index) {
    if (fibers[index]) {
        DeleteFiber(fibers[index]);
    }
    fibers[index] = NULL;
}
void port_enter(unsigned index) {
    SwitchToFiber(fibers[index]);
}
void port_leave(void) {
    SwitchToFiber(main_fiber);
}
