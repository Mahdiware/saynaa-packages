# Variables
ROOT_DIR := $(abspath $(dir $(lastword $(MAKEFILE_LIST)))/..)

CC  := clang
CXX := clang++
LD  := $(CXX)

BUILD := build
OBJ_DIR := $(BUILD)/obj
DIST_DIR := $(ROOT_DIR)/dist

CFLAGS := \
	-fPIC \
	-I$(ROOT_DIR)/common \
	-Wall \
	-Wextra \
	-g -MMD -MP

CXXFLAGS := \
	-fPIC \
	-I$(ROOT_DIR)/common \
	-Wall \
	-Wextra \
	-g -MMD -MP

LDFLAGS := -shared -static-libstdc++
LDLIBS := -ldl -lm


# Common sources
COMMON_SRC := $(wildcard $(ROOT_DIR)/common/*.c)

COMMON_OBJ := $(patsubst \
		$(ROOT_DIR)/common/%.c, \
		$(ROOT_DIR)/common/obj/%.o, \
		$(COMMON_SRC))
COMMON_DEPS := $(OBJS:.o=.d)

# Package
PACKAGE_NAME := $(notdir $(CURDIR))
PACKAGE_OBJ_DIR := $(OBJ_DIR)/$(PACKAGE_NAME)


# Package sources
C_SRCS := $(shell find src -type f -name '*.c')
CPP_SRCS := $(shell find src -type f -name '*.cpp')

# Package objects
C_OBJS := $(patsubst \
		src/%.c, \
		$(PACKAGE_OBJ_DIR)/%.o, \
		$(C_SRCS))

CPP_OBJS := $(patsubst \
		src/%.cpp, \
		$(PACKAGE_OBJ_DIR)/%.o, \
		$(CPP_SRCS))


OBJS := $(C_OBJS) $(CPP_OBJS)
DEPS := $(OBJS:.o=.d)