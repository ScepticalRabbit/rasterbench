CC = gcc
CFLAGS = -O3 -std=c11 -Wall -Wextra -march=native

SRCS = \
    main.c \
    math3d.c \
    camera.c \
    mesh.c \
    raster.c \
    image_io.c

OBJS = $(SRCS:.c=.o)

all: rasterbench

rasterbench: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) -lm

clean:
	rm -f $(OBJS) rasterbench

.PHONY: all clean
