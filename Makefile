.DEFAULT_GOAL := all
.PHONY: all clean android-arm android-arm-static android-arm64 android-arm64-static host

include a330_kgsl.mk

all: $(A330_TEST_BIN)

android-arm:
	$(MAKE) TARGET=android-arm all

android-arm-static:
	$(MAKE) TARGET=android-arm STATIC=1 all

android-arm64:
	$(MAKE) TARGET=android-arm64 all

android-arm64-static:
	$(MAKE) TARGET=android-arm64 STATIC=1 all

host:
	$(MAKE) TARGET=host all
