CC=gcc
CFLAGS=-Wall -pthread
EXEC=bhttpd
SRC=~/bhttpd/src
PREFIX=~/opt/bhttpd

OBJS=$(SRC)/bhttpd.o $(SRC)/checkPathArg.o $(SRC)/socket.o $(SRC)/isValid.o \
     $(SRC)/sendResponse.o $(SRC)/handleRequest.o $(SRC)/status.o \
     $(SRC)/log.o $(SRC)/readConfig.o

$(SRC)/$(EXEC): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@

$(SRC)/%.o: $(SRC)/%.c $(SRC)/bhttpd.h
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: clean install

clean:
	rm -f $(SRC)/*.o $(SRC)/$(EXEC)

install: $(SRC)/$(EXEC)
	mkdir -p $(PREFIX)/sbin $(PREFIX)/var/log $(PREFIX)/etc $(PREFIX)/srv
	install -m 755 $< $(PREFIX)/sbin/$(EXEC)
