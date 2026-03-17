
NAME	= cli
TELNET  = clitelnet
TEST    = test

MAJOR = 1
MINOR = 9
REVISION = 3
LIB = libcli.so

#CC = gcc
DEBUG = -g
OPTIM = -O3
CFLAGS += $(DEBUG) $(OPTIM) -Wall -Wformat-security -Wno-format-zero-length

LDFLAGS += -shared -Wl,-soname,$(LIB).$(MAJOR).$(MINOR)

LDFLAGS	+= -L$(STAGING_DIR)/usr/lib

LIBS = -lcrypt

all: $(LIB) $(NAME) $(TELNET) $(TEST)

$(LIB): libcli.o
	$(CC) $(CFLAG) -o $(LIB).$(MAJOR).$(MINOR).$(REVISION) $^ $(LDFLAGS) $(LIBS)
	-rm -f $(LIB) $(LIB).$(MAJOR).$(MINOR)
	ln -s $(LIB).$(MAJOR).$(MINOR).$(REVISION) $(LIB).$(MAJOR).$(MINOR)
	ln -s $(LIB).$(MAJOR).$(MINOR) $(LIB)
	
%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -o $@ -c $<
	
test: test.o $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $< -L. -lcli

cli: clitest.o $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $< -L. -lcli

clitelnet: clitelnet.o $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $< -L. -lcli

cli.exe: clitest.c libcli.o
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $< libcli.o -lws2_32

clean:
	rm -f *.o $(LIB)* cli clitest
	
