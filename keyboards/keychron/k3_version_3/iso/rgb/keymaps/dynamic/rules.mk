SRC += users/dynamic_typing/dynamic_core.c users/dynamic_typing/dynamic_qmk.c
VPATH += $(TOP_DIR)/users/dynamic_typing

# Compile-only assumption; installed flash capacity is not yet verified.
# Keep the existing 28 KiB RAM limit rather than assuming additional SRAM.
override LDSCRIPT := $(TOP_DIR)/users/dynamic_typing/k3_256k.ld
