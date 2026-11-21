CC=gcc
CFLAGS=-Wall
EXEC=bhttpd

~/bhttpd/src/$(EXEC): ~/bhttpd/src/bhttpd.o ~/bhttpd/src/path.o ~/bhttpd/src/socket.o
	$(CC) $(CFLAGS) $^ -o $@

~/bhttpd/src/bhttpd.o: ~/bhttpd/src/bhttpd.c ~/bhttpd/src/bhttpd.h
	$(CC) $(CFLAGS) -c $< -o $@

~/bhttpd/src/path.o: ~/bhttpd/src/path.c
	$(CC) $(CFLAGS) -c $< -o $@

~/bhttpd/src/socket.o: ~/bhttpd/src/socket.c
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: clean install

clean:
	rm -f ~/bhttpd/src/*.o ~/bhttpd/src/$(EXEC)

install: ~/bhttpd/src/$(EXEC)
	cp $< ~/opt/bhttpd/sbin/$(EXEC)
	chmod +x ~/opt/bhttpd/sbin/$(EXEC)
