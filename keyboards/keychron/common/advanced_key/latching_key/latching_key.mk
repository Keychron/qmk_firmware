
ADVANCED_LATCHING_KEY_DIR = $(TOP_DIR)/keyboards/keychron/common/advanced_key/latching_key

SRC += \
    $(ADVANCED_LATCHING_KEY_DIR)/latching_key.c \
    $(ADVANCED_LATCHING_KEY_DIR)/latching_turbo.c

VPATH += $(ADVANCED_LATCHING_KEY_DIR)

OPT_DEFS += -DLATCHING_KEY_ENABLE
