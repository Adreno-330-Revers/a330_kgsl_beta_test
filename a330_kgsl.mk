ifdef BUILD_EXECUTABLE

ifeq ($(strip $(LOCAL_PATH)),)
LOCAL_PATH := $(call my-dir)
endif

# Target static library: liba330_kgsl (C99 KGSL + PM4 + 3D render + NEON ASM)
include $(CLEAR_VARS)

LOCAL_MODULE := liba330_kgsl
LOCAL_MODULE_TAGS := optional
LOCAL_C_INCLUDES := $(LOCAL_PATH)
LOCAL_EXPORT_C_INCLUDE_DIRS := $(LOCAL_PATH)
LOCAL_ARM_MODE := arm

LOCAL_SRC_FILES := a330_kgsl.c a330_render.c
LOCAL_CFLAGS := -O2 -Wall -Wextra -Werror -std=c99

ifeq ($(ARCH_ARM_HAVE_NEON),true)
LOCAL_SRC_FILES_arm += a330_kgsl_neon.S
LOCAL_CFLAGS_arm += -DA330_USE_NEON_ASM
LOCAL_ASFLAGS_arm += -mfpu=neon
endif

LOCAL_SRC_FILES_arm64 += a330_kgsl_neon.S
LOCAL_CFLAGS_arm64 += -DA330_USE_NEON_ASM

include $(BUILD_STATIC_LIBRARY)

# Target executable: a330_kgsl_test
include $(CLEAR_VARS)

LOCAL_MODULE := a330_kgsl_test
LOCAL_MODULE_TAGS := optional
LOCAL_C_INCLUDES := $(LOCAL_PATH)
LOCAL_ARM_MODE := arm
LOCAL_SRC_FILES := a330_kgsl_test.c
LOCAL_STATIC_LIBRARIES := liba330_kgsl
LOCAL_CFLAGS := -O2 -Wall -Wextra -Werror -std=c99

include $(BUILD_EXECUTABLE)

else

TARGET ?= android-arm
ANDROID_API ?= 21
STATIC ?= 0
NDK_DIR ?= $(firstword $(wildcard $(ANDROID_NDK_HOME) $(HOME)/Android/Sdk/ndk/*))
NDK_BIN := $(NDK_DIR)/toolchains/llvm/prebuilt/linux-x86_64/bin

A330_C_SRCS := a330_kgsl.c a330_render.c a330_kgsl_test.c

ifeq ($(STATIC),1)
A330_STATIC_CFLAGS  := -DA330_STATIC_COMPAT
A330_STATIC_LDFLAGS := -static -Wl,--wrap=madvise
A330_STATIC_SUFFIX  := _static
else
A330_STATIC_CFLAGS  :=
A330_STATIC_LDFLAGS :=
A330_STATIC_SUFFIX  :=
endif

ifeq ($(TARGET),android-arm)
CC      := $(NDK_BIN)/armv7a-linux-androideabi$(ANDROID_API)-clang
AS      := $(CC)
CFLAGS  := -O2 -Wall -Wextra -Werror -std=c99 -march=armv7-a -mfpu=neon -mfloat-abi=softfp -DA330_USE_NEON_ASM $(A330_STATIC_CFLAGS)
ASFLAGS := -march=armv7-a -mfpu=neon -mfloat-abi=softfp -DA330_USE_NEON_ASM
LDFLAGS := $(A330_STATIC_LDFLAGS)
A330_ASM_SRCS := a330_kgsl_neon.S
A330_TEST_BIN := a330_kgsl_test_arm$(A330_STATIC_SUFFIX)
else ifeq ($(TARGET),android-arm64)
CC      := $(NDK_BIN)/aarch64-linux-android$(ANDROID_API)-clang
AS      := $(CC)
CFLAGS  := -O2 -Wall -Wextra -Werror -std=c99 -DA330_USE_NEON_ASM $(A330_STATIC_CFLAGS)
ASFLAGS := -DA330_USE_NEON_ASM
LDFLAGS := $(A330_STATIC_LDFLAGS)
A330_ASM_SRCS := a330_kgsl_neon.S
A330_TEST_BIN := a330_kgsl_test_arm64$(A330_STATIC_SUFFIX)
else
CC      ?= gcc
AS      ?= $(CC)
CFLAGS  ?= -O2 -Wall -Wextra -Werror -std=c99
ASFLAGS ?=
LDFLAGS ?=
A330_ASM_SRCS :=
A330_TEST_BIN := a330_kgsl_test_host
endif

A330_OBJ_DIR  := .obj_$(TARGET)$(A330_STATIC_SUFFIX)
A330_C_OBJS   := $(patsubst %.c,$(A330_OBJ_DIR)/%.o,$(A330_C_SRCS))
A330_ASM_OBJS := $(patsubst %.S,$(A330_OBJ_DIR)/%.o,$(A330_ASM_SRCS))

.PHONY: all clean

all: $(A330_TEST_BIN)

$(A330_OBJ_DIR):
	@mkdir -p $(A330_OBJ_DIR)

$(A330_OBJ_DIR)/%.o: %.c a330_kgsl.h a330_reg.h | $(A330_OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(A330_OBJ_DIR)/%.o: %.S | $(A330_OBJ_DIR)
	$(AS) $(ASFLAGS) -c $< -o $@

$(A330_TEST_BIN): $(A330_C_OBJS) $(A330_ASM_OBJS)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

clean:
	rm -rf .obj_android-arm .obj_android-arm_static \
	       .obj_android-arm64 .obj_android-arm64_static .obj_host \
	       a330_kgsl_test_arm a330_kgsl_test_arm_static \
	       a330_kgsl_test_arm64 a330_kgsl_test_arm64_static \
	       a330_kgsl_test_host

endif
