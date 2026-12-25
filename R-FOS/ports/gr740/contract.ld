/* Draft GNU ld integration contract for a future SPARC BSP.
 * Include AFTER a board-owned script defining the four R-FOS interface
 * symbols. This file cannot locate or boot an image by itself. */
OUTPUT_ARCH(sparc)
ASSERT(DEFINED(__rf_reset_entry), "BSP must supply the reset entry")
ASSERT(DEFINED(__rf_trap_table), "BSP must supply the trap table")
ASSERT(DEFINED(__rf_stack_limit), "Missing lower stack bound")
ASSERT(DEFINED(__rf_stack_top), "Missing upper stack bound")
ASSERT(__rf_stack_limit < __rf_stack_top, "Invalid stack extent")
