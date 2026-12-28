/* SPDX-License-Identifier: Apache-2.0 */
ENTRY(_start)
MEMORY { iram (rwx): ORIGIN = 0x40090000, LENGTH = 0x4000
         dram (rw):  ORIGIN = 0x3FFAF000, LENGTH = 0x1000 }
SECTIONS {
 .iram : { *(.vec) *(.literal.start .text.start) *(.literal .literal.* .text .text.*) } > iram
 .dram : { *(.rodata .rodata.* .data .data.* .bss .bss.* COMMON) . = ALIGN(16); . += 0x800; _stack0 = .; LONG(0) } > dram
 /DISCARD/ : { *(.xt.* .comment .xtensa.info .got* .note* .eh_frame) }
}
