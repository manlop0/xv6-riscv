CC = gcc
CFLAGS = -Wall -Wextra -g
TARGET = ext2_tool

all: $(TARGET)

$(TARGET): ext2_tool.c
	$(CC) $(CFLAGS) -o $@ $^

test: $(TARGET)
	chmod +x test.sh
	./test.sh

valgrind: $(TARGET)
	valgrind ./$(TARGET) info ext2.img 2
	valgrind ./$(TARGET) cat ext2.img 2 > /dev/null
	
clean:
	rm -f $(TARGET) ext2.img
	rm -rf ext2