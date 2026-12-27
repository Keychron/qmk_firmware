keychron_battery_report_DEFS := -DPRODUCT_ID=0x1234 -DLK_WIRELESS_ENABLE
keychron_battery_report_INC := \
	keyboards/keychron/common \
	keyboards/keychron/common/wireless \
	keyboards/keychron/common/tests
keychron_battery_report_SRC := \
	$(PLATFORM_PATH)/timer.c \
	$(PLATFORM_PATH)/$(PLATFORM_KEY)/timer.c \
	keyboards/keychron/common/battery_report.c \
	keyboards/keychron/common/tests/battery_report_tests.cpp
