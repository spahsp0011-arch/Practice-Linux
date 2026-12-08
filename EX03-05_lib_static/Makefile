TARGET = mycalStatic2
OBJS = main.c
LIB_DIR = lib
LIB_TARGET = $(LIB_DIR)/libmycal.a
LIB_OBJS = $(LIB_DIR)/plus.o $(LIB_DIR)/minus.o
LIB_PATH = lib
LIB_NAME = mycal
CC = aarch64-linux-gnu-gcc
AR = aarch64-linux-gnu-ar
CFLAGS = -c
STATIC = --static

all:app
	@echo "build finished!"

app: $(LIB_DIR) $(OBJS)
	$(CC) -o $(TARGET) $(OBJS) -L$(LIB_PATH) -l$(LIB_NAME)

$(LIB_DIR): $(LIB_OBJS)
	$(AR) crv $(LIB_TARGET) $^

%.o: %.c
	$(CC) $(CFLAGS) -o $@ $< 

clean:
	@rm -f $(TARGET) $(LIB_TARGET) $(LIB_OBJS)
	@echo "clean finished!"

