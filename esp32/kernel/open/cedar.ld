/* SPDX-License-Identifier: GPL-2.0-only
 * Joins the driver, CedarMAC and cedarphy into one object (ld -r).
 * Kernel data lives in SRAM0, which only takes 32-bit accesses, and flash constants have the same
 * limit. Everything the radio code reads by byte or by DMA therefore goes to ordinary RAM.
 * The addresses are chip ROM functions. */
phy_get_romfuncs = 0x40004100;
ets_delay_us = 0x40008534;
__divdf3 = 0x40002954;
__extendsfdf2 = 0x40002c34;
__truncdfsf2 = 0x40002b90;
__floatunsidf = 0x4000c938;
SECTIONS
{
  .wifi_iram.text 0 : ALIGN(4) { *(.wifi_iram.text) }
  /* Only printk formats and stage names in cache-on Linux code. Leave
   * byte tables, shared literals and all radio objects in ordinary RAM. */
  .rodata 0 : ALIGN(4) {
    *cedar_linux.o(.rodata.*.str1.1)
    *synap_ag.o(.rodata.cedar_key_result.str1.1 .rodata.ip_geldi.str1.1)
  }
  .wifi_dram.rodata 0 : ALIGN(16) { *(.rodata .rodata.* .sdata2 .sdata2.*) }
  .wifi_dram.data 0 : ALIGN(16) { *(.data .data.* .sdata .sdata.*) }
  .wifi_dram.bss 0 (NOLOAD) : ALIGN(16) { *(.bss .bss.* .sbss .sbss.* COMMON) }
  .text 0 : ALIGN(4) { *(.literal .text .literal.* .text.*) }
}
