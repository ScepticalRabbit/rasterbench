CC = gcc
CFLAGS = -Wall -Wextra -O3 -std=c99 -lm
TARGET = rasteriser
SOURCES = main.c math_utils.c data_loader.c camera.c rasteriser.c
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ -lm

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all clean
