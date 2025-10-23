CC = gcc
CC_FLAGS = -Wall -Wextra

# Два исполняемых файла
TARGET_SINGLE = huffman
TARGET_PARALLEL = huffman_parallel

# Разные исходники для каждой версии
SRCS_SINGLE = main.c huffman_build.c huffman_io.c debug.c
SRCS_PARALLEL = main_parallel.c huffman_build.c huffman_io.c debug.c

OBJS_SINGLE = $(SRCS_SINGLE:.c=.o)
OBJS_PARALLEL = $(SRCS_PARALLEL:.c=.o)

all: $(TARGET_SINGLE) $(TARGET_PARALLEL)

# Однопоточная версия
$(TARGET_SINGLE): $(OBJS_SINGLE)
	$(CC) $(CC_FLAGS) -o $(TARGET_SINGLE) $(OBJS_SINGLE)

# Многопоточная версия  
$(TARGET_PARALLEL): $(OBJS_PARALLEL)
	$(CC) $(CC_FLAGS) -o $(TARGET_PARALLEL) $(OBJS_PARALLEL) -lpthread

%.o: %.c huffman.h
	$(CC) $(CC_FLAGS) -c $< -o $@

clean: 
	rm -f *.o $(TARGET_SINGLE) $(TARGET_PARALLEL)

.PHONY: all clean
