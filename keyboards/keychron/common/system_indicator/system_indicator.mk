OPT_DEFS += -DSYSTEM_INDICATOR_CONTROL_ENABLE

SYSTEM_INDICATOR_DIR = $(TOP_DIR)/keyboards/keychron/common/system_indicator

SRC += \
     $(SYSTEM_INDICATOR_DIR)/system_indicator.c \

VPATH += $(SYSTEM_INDICATOR_DIR)
