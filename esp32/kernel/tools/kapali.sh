#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Build the classic ESP32 vendor object in the kernel's synapwifi directory.
# Arguments are the IDF, Wi-Fi, PHY and Linux trees. VARSAYILAN=1 selects IDF IRAM defaults.
set -e
: "${T:?run via build.sh}"
H=$(dirname "$(readlink -f "$0")"); D=$4/drivers/net/wireless/espressif/synapwifi; mkdir -p $D
A=$1/components/esp_wifi
sed '/sdkconfig.h/d;/<stdarg.h>/!s/<std[a-z]*.h>/<linux\/types.h>/;s/<stdarg.h>/<linux\/stdarg.h>/;s/#if !CONFIG_IDF_TARGET_ESP32 .*/#if 0/;s/#if CONFIG_IDF_TARGET_ESP32 ||.*/#if 1/' $A/include/esp_private/wifi_os_adapter.h > $D/wifi_os_adapter.h
python3 $H/uret.py $A/include/esp_private/wifi_os_adapter.h --gercek $D/synap_osi_ic.h > $D/synap_osi_tablo.c
cp $H/../vendor/synap_*.[ch] $D/
# Extract PHY startup data locally from IDF. Never ship it.
{ echo "#define SYNAP_PHY_VERISI { \\"; python3 $H/phy.py $1/components/esp_phy/esp32/phy_init_data.c; echo "}"; } > $D/synap_phy.h
sed 's/#include <stdint.h>/#include <linux\/types.h>\n#include "synap_reg.h"/;/^#include "esp_/d' $A/regulatory/esp_wifi_regulatory.c > $D/synap_reg.c
{ echo '#include <linux/types.h>'; sed -n '/^#ifdef CONFIG_SOC_WIFI_SUPPORT_5G/,/} wifi_regdomain_t;/p' $A/include/esp_wifi_types_generic.h | awk '/WIFI_MAX_REGULATORY_RULE_NUM  7/{y=1} y' | sed '1d;/^#else/d;/^#endif/d'; } > $D/synap_reg.h
K="esp_wifi_init_internal esp_wifi_deinit_internal esp_wifi_start esp_wifi_stop esp_wifi_set_mode esp_wifi_set_config esp_wifi_connect_internal esp_wifi_scan_start esp_wifi_internal_tx esp_wifi_internal_reg_rxcb esp_wifi_internal_free_rx_buffer wifi_osi_funcs_register esp_wifi_get_mac register_chipv7_phy phy_wakeup_init phy_init_param_set phy_wifi_enable_set phy_close_rf coex_bt_high_prio"
# Symbols needed by association and WPA2
K="$K esp_wifi_auth_done_internal esp_wifi_deauthenticate_internal esp_wifi_disconnect_internal esp_wifi_enable_sae_pk_only_mode_internal esp_wifi_get_config esp_wifi_get_config_sae_pwe_h2e_internal esp_wifi_get_macaddr_internal esp_wifi_get_spp_attrubute_internal esp_wifi_get_sta_key_internal esp_wifi_internal_issue_disconnect esp_wifi_internal_set_sta_ip esp_wifi_ipc_internal esp_wifi_register_eapol_txdonecb_internal esp_wifi_register_mgmt_frame_internal esp_wifi_register_wpa_cb_internal esp_wifi_set_appie_internal esp_wifi_set_igtk_internal esp_wifi_set_keep_alive_time esp_wifi_set_ps esp_wifi_set_sleep_min_active_time esp_wifi_set_sleep_wait_broadcast_data_time esp_wifi_set_sta_key_internal esp_wifi_set_storage esp_wifi_sta_connect_internal esp_wifi_sta_disable_owe_trans_internal esp_wifi_sta_disable_sae_pk_internal esp_wifi_sta_disable_wpa2_authmode_internal esp_wifi_sta_get_ap_info_prof_pmk_internal esp_wifi_sta_get_group_cipher_internal esp_wifi_sta_get_ie esp_wifi_sta_get_mgmt_group_cipher esp_wifi_sta_get_pairwise_cipher_internal esp_wifi_sta_get_prof_authmode_internal esp_wifi_sta_get_prof_password_internal esp_wifi_sta_get_prof_ssid_internal esp_wifi_sta_get_reset_nvs_pmk_internal esp_wifi_sta_is_ap_notify_completed_rsne_internal esp_wifi_sta_pmf_enabled esp_wifi_sta_prof_is_rsn_internal esp_wifi_sta_prof_is_wapi_internal esp_wifi_sta_prof_is_wpa_internal esp_wifi_sta_set_reset_nvs_pmk_internal esp_wifi_sta_update_ap_info_internal esp_wifi_unregister_wpa_cb_internal esp_wifi_unset_appie_internal esp_wifi_use_supp_pmk_cache"
K="$K esp_wifi_scan_get_ap_num esp_wifi_scan_get_ap_record esp_wifi_clear_ap_list"
T1=$(mktemp -d); L=$T1/b.ld
if [ "$VARSAYILAN" = 1 ]; then sed 's#/\*VARSAYILAN \(.*\) \*/#\1#' $H/birlestir-esp32.ld > $L; else cp $H/birlestir-esp32.ld $L; fi
# ROM symbols. Exclude ROM free because it cannot release kmalloc memory.
R=$1/components/esp_rom/esp32/ld/esp32.rom
cat $R.ld $R.api.ld $R.libgcc.ld $R.newlib-data.ld $R.syscalls.ld $R.libc-funcs.ld $R.redefined.ld $R.eco3.ld | grep -oE '^ *(PROVIDE *\( *)?[A-Za-z_0-9]+ *= *0x[0-9a-fA-F]+' | sed -E 's/PROVIDE *\( *//;s/ //g' | awk -F= '{a[$1]=$0} END{for(i in a)print a[i]}' > $T1/rom
G="$(printf -- '-u %s ' $K) -L$2/esp32 -L$3/esp32 --start-group -lcore -lnet80211 -lpp -lphy -lrtc --end-group"
$T-ld -r -d --gc-sections --no-relax -T $L -o $T1/a.o $G
$T-nm -u $T1/a.o | awk '{print $NF}' | sort -u | grep -vxE 'free|puts|sprintf|hexstr2bin' | while read s; do grep -m1 "^$s=" $T1/rom || true; done > $T1/romsec
wc -l < $T1/romsec | sed 's/$/ symbols bound to ROM/'
$T-ld -r -d --gc-sections --no-relax -T $L -o $T1/b.o $(sed 's/^/--defsym=/' $T1/romsec) $G
# __divsf3: the kernel does not link libgcc
(cd $T1; $T-ar x $TC/lx6lib/libgcc.a _divsf3.o)
# Bridge windowed library calls to call0 libgcc.
$T-objcopy --redefine-sym __divsf3=divsf3_call0 $T1/_divsf3.o
cat > $T1/kopru.S <<'X'
	.text
	.align 4
	.global __divsf3
	.type __divsf3, @function
__divsf3:
	entry a1, 16
	mov a4, a0
	call0 divsf3_call0
	mov a0, a4
	retw
X
$T-gcc -mabi=windowed -mno-fdpic -c $T1/kopru.S -o $T1/kopru.o
$T-ld -r --no-relax -o $T1/c.o $T1/b.o $T1/kopru.o $T1/_divsf3.o
$T-objcopy -R .xtensa.info -R .comment $(printf -- '--keep-global-symbol=%s ' $K) $T1/c.o $D/blob.o_shipped
$T-size -A $D/blob.o_shipped | grep -vE 'xt\.|^$'
echo "External symbols:" $($T-nm -u $D/blob.o_shipped | awk '{print $NF}')
bash $H/wpa.sh $1 $D/wpa.o_shipped
cat > $D/Makefile <<'X'
ccflags-y += -Wno-undef -DCONFIG_SYNAP_HW_ESP32=1
obj-$(CONFIG_SYNAP_WIFI) += synap_glue.o synap_osi.o synap_hw.o synap_osi_tablo.o synap_sina.o synap_baslat.o synap_reg.o synap_wpa.o synap_ag.o blob.o wpa.o
X
E=$4/drivers/net/wireless/espressif; grep -q synapwifi $E/Makefile || echo 'obj-$(CONFIG_SYNAP_WIFI) += synapwifi/' >> $E/Makefile
K2=$E/Kconfig; grep -q SYNAP_WIFI $K2 || sed -i '/^endif # WLAN_VENDOR_ESPRESSIF/i config SYNAP_WIFI\n\tbool "Dugerior: vendor Wi-Fi without FreeRTOS (experimental)"\n\nconfig SYNAP_WIFI_IRAM_ADDR\n\thex "Wi-Fi SRAM0 base (minimal 13346, default 41458 bytes, end 0x400a0000)"\n\tdepends on SYNAP_WIFI\n\tdefault 0x40094800\n' $K2
rm -r $T1
