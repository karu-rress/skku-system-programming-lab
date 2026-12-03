# Makefile for PA3

# Compilation flags (Using GNU standard for PA3)
CC = gcc

# Warnings
CFLAGS = -Wall -Wextra -Wpedantic -Wattributes
# Removed when submitting
CFLAGS += -Werror
# Other flags
CFLAGS += -ggdb -std=gnu2x -pthread -D_GNU_SOURCE -Iinclude

all: pa3_server pa3_client

include common/common.mk
include server/server.mk
include client/client.mk

.PHONY: clean create_dirs clean_common clean_pa3_server clean_pa3_client

clean: clean_common clean_pa3_server clean_pa3_client
