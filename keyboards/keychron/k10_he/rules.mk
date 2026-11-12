JOYSTICK_ENABLE = yes
JOYSTICK_DRIVER = digital
KEYCHRON_RGB_ENABLE = yes
# Inscrease stack size to avoid crushing of eeprom_update_block()
USE_PROCESS_STACKSIZE = 0x2000
USE_FPU = yes

OPT_DEFS += -DSHARED_EP_ENABLE -DKEYBOARD_SHARED_EP
OPT_DEFS += -DXINPUT_ENABLE
# Accept raw HID commands from the host over the 2.4 GHz receiver
OPT_DEFS += -DWIRELESS_RAW_ENABLE

include keyboards/keychron/common/analog_matrix/analog_matrix.mk
include keyboards/keychron/common/keychron_common.mk
include keyboards/keychron/common/wireless/wireless.mk

VPATH += $(TOP_DIR)/keyboards/keychron

OPT = 2
