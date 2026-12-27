KEYCHRON_RGB_ENABLE = yes
BATTERY_REPORT_ENABLE = yes

include keyboards/keychron/common/wireless/wireless.mk
include keyboards/keychron/common/keychron_common.mk

VPATH += $(TOP_DIR)/keyboards/keychron

SRC += led_config.c ./common/matrix.c
