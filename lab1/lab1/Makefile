CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -g
TARGET = myshell
OBJS = myshell.o utility.o

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

myshell.o: myshell.c myshell.h
	$(CC) $(CFLAGS) -c myshell.c

builtins.o: builtins.c myshell.h
	$(CC) $(CFLAGS) -c utility.c

clean:
	rm -f $(TARGET) $(OBJS)

run: $(TARGET)
	./$(TARGET)