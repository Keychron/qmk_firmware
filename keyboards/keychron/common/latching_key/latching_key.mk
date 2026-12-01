
LATCHING_KEY_DIR = $(TOP_DIR)/keyboards/keychron/common/latching_key

SRC += \
    $(LATCHING_KEY_DIR)/latching_key.c \
    $(LATCHING_KEY_DIR)/latching_turbo.c \
    $(LATCHING_KEY_DIR)/latching_macro.c \
    $(LATCHING_KEY_DIR)/latching_key_clear.c

VPATH += $(LATCHING_KEY_DIR)

OPT_DEFS += -DLATCHING_KEY_ENABLE
