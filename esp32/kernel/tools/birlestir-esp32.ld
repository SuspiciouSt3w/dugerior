/* SPDX-License-Identifier: Apache-2.0 */
/* Reduce the classic ESP32 Wi-Fi/PHY libraries to one object with ld -r --gc-sections.
 * Minimal settings disable all *_IRAM_OPT. VARSAYILAN=1 enables the marked lines.
 * Rules from esp_wifi/linker.lf and esp_phy/linker.lf in IDF v6.1.1.
 * .wifi_iram.text   SRAM0 (0x40094800-0x400A0000), word access only
 * .wifi_dram.*      normal RAM (0x3FFAE000-0x40000000)
 * .text/.rodata     flash
 * Keep literals before their code. L32R reaches backwards up to 256 KB. */
SECTIONS
{
  .wifi_iram.text 0 : ALIGN(4)
  {
    *(.iram1.literal .iram1 .iram1.*)
    *librtc.a:*(.literal .literal.* .text .text.*)
    /*VARSAYILAN *(.wifi0iram .wifi0iram.*) *(.wifirxiram .wifirxiram.*) */
    /*VARSAYILAN *(.wifiorslpiram .wifiorslpiram.*) *(.wifislprxiram .wifislprxiram.*) */
  }
  .wifi_dram.rodata 0 : ALIGN(16)
  {
    *(.dram1 .dram1.*)
    *libphy.a:*(.rodata .rodata.* .sdata2 .sdata2.*)
    *librtc.a:*(.rodata .rodata.*)
  }
  .wifi_dram.data 0 : ALIGN(16) { *(.data .data.* .sdata .sdata.*) }
  .wifi_dram.bss 0 (NOLOAD) : ALIGN(16) { *(.bss .bss.* .sbss .sbss.* .dynbss COMMON) }
  .text 0 : ALIGN(4)
  {
    *(.literal .text .literal.* .text.*)
    *(.wifi0iram .wifi0iram.* .wifirxiram .wifirxiram.* .wifislpiram .wifislpiram.*)
    *(.wifiorslpiram .wifiorslpiram.* .wifislprxiram .wifislprxiram.* .wifiextrairam .wifiextrairam.*)
    *(.phyiram .phyiram.* .coexiram .coexiram.* .coexsleepiram .coexsleepiram.*)
  }
  .rodata 0 : ALIGN(16) { *(.rodata .rodata.* .sdata2 .sdata2.* .rodata_wlog*) }
  .xt.lit 0 : { *(.xt.lit .xt.lit.*) }
  .xt.prop 0 : { *(.xt.prop .xt.prop.*) }
  /DISCARD/ : { *(.comment .xtensa.info .debug* .eh_frame* .note*) }
}
