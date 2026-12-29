ADVANCED_KEY_DIR = $(TOP_DIR)/keyboards/keychron/common/advanced_key
ADVANCED_LATCHING_KEY_DIR = $(ADVANCED_KEY_DIR)/latching_key
ADVANCED_MACRO_REPEAT_DIR = $(ADVANCED_KEY_DIR)/macro_repeat

ifeq ($(strip $(LATCHING_KEY_ENABLE)), yes)
include $(ADVANCED_LATCHING_KEY_DIR)/latching_key.mk
VPATH += $(ADVANCED_LATCHING_KEY_DIR)
endif

ifeq ($(strip $(MACRO_REPEAT_ENABLE)), yes)
include $(ADVANCED_MACRO_REPEAT_DIR)/macro_repeat.mk
VPATH += $(ADVANCED_MACRO_REPEAT_DIR)
endif

ifneq ($(filter yes,$(strip $(LATCHING_KEY_ENABLE)) $(strip $(MACRO_REPEAT_ENABLE))),)
SRC += $(ADVANCED_KEY_DIR)/advanced_key_clear.c
VPATH += $(ADVANCED_KEY_DIR)
endif
