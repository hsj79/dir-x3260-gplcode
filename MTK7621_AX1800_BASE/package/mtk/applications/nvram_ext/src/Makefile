exe := nvram
lib:= libnvram_ext.so
libobjs := crc32.o nvram_env.o
exeobjs := nvram_cmd.o


LIB = -lnvram
LDFLAGS +=  $(EXTRA_LDFLAGS)
LDFLAGS	+= -L$(STAGING_DIR)/usr/lib $(LIB)

CFLAGS += -Wall

all: $(lib) $(exe)

$(exe) : $(exeobjs) $(lib)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	
$(lib) : $(libobjs) 
	$(CC) $(CFLAGS) -shared -o $@ $^

$(libobjs): %.o : %.c
	$(CC) $(CFLAGS) -fPIC -c $< -o $@

$(exeobjs): %.o : %.c
	$(CC) $(CFLAGS) -fPIC -c $< -o $@
	
clean:
	-rm *.o $(lib) $(exe)

