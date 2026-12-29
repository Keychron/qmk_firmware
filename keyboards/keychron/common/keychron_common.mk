OPT_DEFS += -DFACTORY_TEST_ENABLE -DADAPTIVE_NKRO_ENABLE -DVIA_INSECURE -DKEYMAP_RESET_ENABLE
OPT_DEFS += -DBOOTLOADER_TRIGGER_ENABLE -DSTATE_NOTIFY_ENABLE

KEYCHRON_COMMON_DIR = $(TOP_DIR)/keyboards/keychron/common
SRC += \
    $(KEYCHRON_COMMON_DIR)/keychron_task.c \
    $(KEYCHRON_COMMON_DIR)/keychron_common.c \
    $(KEYCHRON_COMMON_DIR)/repeat_lock.c \
    $(KEYCHRON_COMMON_DIR)/factory_test.c \
    $(KEYCHRON_COMMON_DIR)/backlit_indicator.c \
    $(KEYCHRON_COMMON_DIR)/eeconfig_kb.c \
    $(KEYCHRON_COMMON_DIR)/keychron_raw_hid.c \
    $(KEYCHRON_COMMON_DIR)/dfu_info.c \
    $(KEYCHRON_COMMON_DIR)/nkro.c \
    $(KEYCHRON_COMMON_DIR)/state_notify.c \
    $(KEYCHRON_COMMON_DIR)/keymap_reset.c \
    $(KEYCHRON_COMMON_DIR)/bootloader_confirm.c

VPATH += $(KEYCHRON_COMMON_DIR)

ifneq ($(findstring AT32F405, $(MCU)),)
OPT_DEFS += -DHSUSB_8K_ENABLE
endif

ifeq ($(strip $(DEBOUNCE_TYPE)), custom)
include $(KEYCHRON_COMMON_DIR)/debounce/debounce.mk
endif

include $(KEYCHRON_COMMON_DIR)/language/language.mk
include $(KEYCHRON_COMMON_DIR)/snap_click/snap_click.mk
include $(KEYCHRON_COMMON_DIR)/latching_key/latching_key.mk
include $(KEYCHRON_COMMON_DIR)/advanced_key/advanced_key.mk

ifeq ($(strip $(RGB_MATRIX_ENABLE)), yes)
OPT_DEFS += -DRGB_MATRIX_BRIGHTNESS_TURN_OFF_VAL=48
ifeq ($(strip $(KEYCHRON_RGB_ENABLE)), yes)
include $(KEYCHRON_COMMON_DIR)/rgb/rgb.mk
endif
endif

ifeq ($(strip $(LED_MATRIX_ENABLE)), yes)
OPT_DEFS += -DLED_MATRIX_BRIGHTNESS_TURN_OFF_VAL=48
endif

ifeq ($(strip $(SYSTEM_INDICATOR_CONTROL_ENABLE)), yes)
include $(KEYCHRON_COMMON_DIR)/system_indicator/system_indicator.mk
endif

ifeq ($(strip $(USB_REPORT_INTERVAL_ENABLE)), yes)
OPT_DEFS += -DUSB_REPORT_INTERVAL_ENABLE
SRC += $(KEYCHRON_COMMON_DIR)/usb_report_rate.c
endif
