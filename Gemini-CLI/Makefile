CC = gcc
CFLAGS = -O3 -Wall
LDFLAGS = -lm

SRCS = main.c maths.c mesh_loader.c camera.c rasterizer.c image_writer.c
OBJS = $(SRCS:.c=.o)
TARGET = rasterizer

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
