TARGET := threadpool_test
CC := gcc
CFLAGS := -Wall -Wextra -g
LDFLAGS := -pthread

SRC := test.c
HEADERS := threadpool.h

all: $(TARGET)

$(TARGET): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)
	@echo "Compilation successful! Executable: $(TARGET)"

run: all
	./$(TARGET)

clean:
	rm -f $(TARGET)
	rm -f *.o
	@echo "Cleanup completed!"

.PHONY: all run clean
