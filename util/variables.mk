# Variables
ROOT_DIR   := $(dir $(lastword $(MAKEFILE_LIST)))..

CC         := gcc
LD         := ld
LDFLAGS    := -shared
BUILD      := build
OBJ_DIR    := $(BUILD)/obj/
DIST_DIR   := $(ROOT_DIR)/dist
CFLAGS     := -fPIC -I$(ROOT_DIR)/common -Wall -Wextra -g

COMMON_SRC := $(wildcard $(ROOT_DIR)/common/*.c)
COMMON_OBJ := $(patsubst $(ROOT_DIR)/common/%.c, $(ROOT_DIR)/obj/common/%.o, $(COMMON_SRC))

SRCS       := $(shell find src -type f -name '*.c' 2>/dev/null)

PACKAGE_NAME    := $(notdir $(CURDIR))
PACKAGE_OBJ_DIR := $(OBJ_DIR)/$(PACKAGE_NAME)

OBJS := $(addprefix $(PACKAGE_OBJ_DIR)/, $(SRCS:.c=.o))
