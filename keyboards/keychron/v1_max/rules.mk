KEYCHRON_RGB_ENABLE = yes

# Accept raw HID commands from the host over the 2.4 GHz receiver
OPT_DEFS += -DWIRELESS_RAW_ENABLE

include keyboards/keychron/common/wireless/wireless.mk
include keyboards/keychron/common/keychron_common.mk

VPATH += $(TOP_DIR)/keyboards/keychron
