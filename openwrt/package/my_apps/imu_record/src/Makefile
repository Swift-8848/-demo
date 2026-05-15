TARGET := imu_record
OBJS := main.o icm42688p_fifo.o

CFLAGS += -Wall -Wextra -std=c99
LDLIBS += -lpthread

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

clean:
	rm -f $(OBJS) $(TARGET)
