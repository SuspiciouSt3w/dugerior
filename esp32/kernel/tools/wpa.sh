#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# Build one station-side WPA2-PSK object from IDF, without SAE, OWE, EAP, WPS or SoftAP.
# Keep .data and .bss in ordinary RAM because eloop uses s32c1i.
set -e
: "${T:?run via build.sh}"
C=$1/components; W=$C/wpa_supplicant; O=$(mktemp -d); mkdir $O/inc
cat > $O/inc/sdkconfig.h <<'X'
#define CONFIG_IDF_TARGET "esp32"
#define CONFIG_IDF_TARGET_ESP32 1
#define CONFIG_IDF_TARGET_ARCH_XTENSA 1
#define CONFIG_IDF_FIRMWARE_CHIP_ID 0
#define CONFIG_FREERTOS_HZ 1000
#define CONFIG_FREERTOS_UNICORE 1
#define CONFIG_FREERTOS_NUMBER_OF_CORES 1
#define CONFIG_ESP_WIFI_ENABLED 1
#define CONFIG_LOG_MAXIMUM_LEVEL 2
#define CONFIG_LOG_DEFAULT_LEVEL 2
#define CONFIG_LOG_VERSION 1
#define CONFIG_LOG_VERSION_1 1
X
# Provide only the declarations needed by headers. No FreeRTOS runtime.
mkdir $O/inc/freertos
cat > $O/inc/freertos/FreeRTOS.h <<'X'
#pragma once
#include <stdint.h>
#include <stddef.h>
typedef int BaseType_t; typedef unsigned UBaseType_t; typedef uint32_t TickType_t; typedef uint32_t StackType_t;
typedef void *TaskHandle_t, *QueueHandle_t, *SemaphoreHandle_t, *EventGroupHandle_t, *TimerHandle_t;
typedef struct { int x; } StaticQueue_t; typedef struct { int x; } StaticSemaphore_t; typedef struct { int x; } StaticTask_t;
typedef struct { int x; } portMUX_TYPE;
typedef void (*TaskFunction_t)(void *);
#define pdMS_TO_TICKS(x) (x)
#define portTICK_PERIOD_MS 1
#define portMAX_DELAY 0xffffffffu
#define pdTRUE 1
#define pdFALSE 0
#define pdPASS 1
void vTaskDelay(TickType_t);
X
for f in task queue semphr event_groups timers list portmacro; do echo '#include "freertos/FreeRTOS.h"' > $O/inc/freertos/$f.h; done
mkdir $O/inc/machine; printf '#pragma once\n#include <endian.h>\n#define __bswap16 __builtin_bswap16\n#define __bswap32 __builtin_bswap32\n#define __bswap64 __builtin_bswap64\n' > $O/inc/machine/endian.h
I="-I$O/inc"
for d in include port/include esp_supplicant/include esp_supplicant/include/esp_private esp_supplicant/src src src/utils src/common src/crypto; do I="$I -I$W/$d"; done
for d in esp_wifi/include esp_wifi/include/local esp_wifi/wifi_apps/roaming_app/include esp_common/include esp_event/include esp_hw_support/include esp_system/include esp_timer/include log/include esp_rom/include esp_rom/esp32/include esp_rom/esp32/include/esp32 soc/esp32/include soc/esp32/register soc/include hal/include hal/platform_port/include hal/esp32/include esp_coex/include xtensa/include xtensa/esp32/include heap/include esp_netif/include esp_phy/include; do I="$I -I$C/$d"; done
D='-D__ets__ -DESP_SUPPLICANT -DIEEE8021X_EAPOL -DESPRESSIF_USE -DCONFIG_IEEE80211W -DCONFIG_SHA256 -DCONFIG_NO_RADIUS -DESP_PLATFORM -DIDF_VER="v6.1.1" -D_GNU_SOURCE -DCONFIG_CRYPTO_INTERNAL -DNDEBUG'
F="-std=gnu17 -Os -w -mabi=windowed -mlongcalls -mtext-section-literals -mno-fdpic -mforce-no-pic -fno-PIE -mno-serialize-volatile -fno-stack-protector -ffunction-sections -fdata-sections -fno-common -fno-builtin-printf -fno-strict-aliasing"
S="src/rsn_supp/wpa src/rsn_supp/wpa_ie src/rsn_supp/pmksa_cache src/common/wpa_common src/common/ieee802_11_common src/utils/common src/utils/wpabuf
src/crypto/aes-internal src/crypto/aes-internal-enc src/crypto/aes-internal-dec src/crypto/aes-omac1 src/crypto/aes-unwrap src/crypto/aes-wrap src/crypto/sha1 src/crypto/sha1-internal src/crypto/sha1-prf src/crypto/md5 src/crypto/md5-internal src/crypto/rc4 src/crypto/sha256 src/crypto/sha256-internal src/crypto/sha256-prf src/crypto/crypto_internal
port/eloop esp_supplicant/src/esp_wpa_main esp_supplicant/src/esp_wpas_glue esp_supplicant/src/esp_common"
n=0; for s in $S; do $T-gcc $F $D $I -c $W/$s.c -o $O/$(basename $s).o 2> $O/$(basename $s).hata || { echo "ERROR $s"; grep -m3 error $O/$(basename $s).hata; n=1; }; done; [ $n = 0 ]
$T-gcc ${F/-Os/-O2} $I -c $(dirname "$(readlink -f "$0")")/synap-pbkdf2.c -o $O/synap-pbkdf2.o
$T-ld -r -d --gc-sections --no-relax -u esp_supplicant_init -u esp_supplicant_deinit -u pbkdf2_sha1 -T $(dirname "$(readlink -f "$0")")/birlestir-esp32.ld -o $O/a.o $O/*.o
$T-objcopy --strip-unneeded -R .xtensa.info -R .comment --redefine-sym g_wifi_osi_funcs=synap_osi_real --keep-global-symbol=esp_supplicant_init --keep-global-symbol=esp_supplicant_deinit --keep-global-symbol=synap_osi_real --keep-global-symbol=pbkdf2_sha1 $O/a.o $2
$T-size -A $2 | grep -vE 'xt\.|^$| 0 +0$'; echo "External symbols:" $($T-nm -u $2 | awk '{print $NF}'); rm -r $O
