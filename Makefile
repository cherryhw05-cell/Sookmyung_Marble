# Windows에서는 program.exe 가 생성됨
TARGET = program
SRCS = main.c smm_object.c smm_database.c
HDRS = smm_common.h smm_object.h smm_database.h
OBJS = $(SRCS:.c=.o)
CC = gcc
CFLAGS = -g -Wall

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe
