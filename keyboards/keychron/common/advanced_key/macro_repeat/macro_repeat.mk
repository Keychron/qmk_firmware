ADVANCED_MACRO_REPEAT_DIR = $(TOP_DIR)/keyboards/keychron/common/advanced_key/macro_repeat

SRC += \
    $(ADVANCED_MACRO_REPEAT_DIR)/macro_repeat.c

VPATH += $(ADVANCED_MACRO_REPEAT_DIR)

OPT_DEFS += -DMACRO_REPEAT_ENABLE
