# SPDX-License-Identifier: GPL-2.0-only
# Install as Makefile in a dedicated built-in driver directory.
obj-$(CONFIG_SYNAP_WIFI) += cedar.o
cedar_mac := cedarmac/components/cedarmac
cedar_hw := cedarmac/components/cedarmac_hw
cedar_wpa := cedarmac/components/cedarmac_wpa
cedar_bsd := wpa_supplicant/src/crypto

cedar-wlan := synap_ag.o cedar_linux.o cedar_profile.o cedar_wpa.o cedar_port.o
cedar-wlan += $(addprefix $(cedar_mac)/,station.o candidates.o channel_switch.o \
	dot11.o join.o ht.o tx_control.o rx_window.o rx_ba.o tx_ba.o \
	wmm.o tx_dma.o rx_dma.o rx_recycle.o)
cedar-wlan += $(cedar_hw)/wmac.o $(cedar_hw)/keys.o $(cedar_wpa)/pmf.o
cedar-wlan += $(addprefix $(cedar_bsd)/,sha1.o sha1-internal.o sha1-prf.o \
	sha1-pbkdf2.o aes-internal.o aes-internal-dec.o aes-unwrap.o)

ccflags-y += -I$(src)/compat/std -I$(src)/compat -I$(src) \
	-I$(src)/$(cedar_mac) -I$(src)/$(cedar_mac)/include \
	-I$(src)/$(cedar_hw)/include -I$(src)/$(cedar_wpa)/include \
	-I$(src)/$(cedar_bsd) -I$(src)/cedarphy/src
ccflags-y += -DCONFIG_CEDARMAC_STA_ONLY=1 -DCONFIG_CEDARMAC_RX_BUFFERS=4 \
	-DCONFIG_CEDARMAC_STA_NO_FT=1 -DCONFIG_CEDARMAC_STA_NO_SAE=1 \
	-DCONFIG_CRYPTO_INTERNAL=1 -DCEDAR_LEGACY_RX=1
ccflags-y += -Os -mlongcalls -mtext-section-literals -mabi=windowed \
	-ffunction-sections -fdata-sections -fno-strict-aliasing -ffreestanding


# The radio code. Kept apart because it needs cedarphy's own headers and no kernel ones.
cedar-phy := $(patsubst $(src)/%.c,%.o,$(wildcard $(src)/cedarphy/src/*.c)) \
	cedarphy/target/esp32/cedar_hal_esp32.o cedarphy/target/esp32/cedar_link_esp32.o
CFLAGS_PHY := -DCEDAR_STANDALONE=1 -include $(src)/compat/cedar_place.h -I$(src)/cedarphy/target/esp32
$(addprefix $(obj)/,$(cedar-phy)): ccflags-y += $(CFLAGS_PHY)

cedar-objs-all := $(cedar-wlan) $(cedar-phy)
targets += $(cedar-objs-all)
quiet_cmd_cedar = LD      $@
      cmd_cedar = $(LD) -r --no-relax -T $(src)/cedar.ld -o $@ $(real-prereqs:%/cedar.ld=)
$(obj)/cedar.o: $(addprefix $(obj)/,$(cedar-objs-all)) $(src)/cedar.ld FORCE
	$(call if_changed,cedar)
CFLAGS_synap_ag.o += $(SYNAP_LIGHT)
