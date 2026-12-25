/* R-FOS LEON3/QEMU development image linker script.
 * QEMU leon3_generic loads the ELF into RAM at 0x40000000 and jumps to the
 * ELF entry.  Addresses are fixed by the QEMU machine model, NOT by a GR740
 * board manual; this image is not for real hardware.
 */
OUTPUT_FORMAT("elf32-sparc", "elf32-sparc", "elf32-sparc")
OUTPUT_ARCH(sparc)
ENTRY(_start)

MEMORY
{
  RAM (rwx) : ORIGIN = 0x40000000, LENGTH = 16M
}

SECTIONS
{
  .text : {
    KEEP(*(.text.startup))
    *(.text .text.*)
    *(.rodata .rodata.*)
  } > RAM

  .data : ALIGN(8) {
    __data_start = .;
    *(.data .data.*)
    *(.sdata .sdata.*)
    *(.sdata2 .sdata2.*)
    __data_end = .;
  } > RAM

  .trap_table ALIGN(4096) : {
    __rf_trap_table = .;
    KEEP(*(.trap_table))
    __rf_trap_table_end = .;
  } > RAM

  .bss (NOLOAD) : ALIGN(8) {
    __bss_start = .;
    *(.bss .bss.*)
    *(.sbss .sbss.*)
    *(COMMON)
    . = ALIGN(8);
    __bss_end = .;
  } > RAM

  __image_end = .;

  /DISCARD/ : {
    *(.eh_frame*)
    *(.comment)
    *(.note*)
  }
}
