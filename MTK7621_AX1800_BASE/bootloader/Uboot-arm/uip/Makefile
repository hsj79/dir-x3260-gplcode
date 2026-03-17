# include ../config.mk
#include $(TOPDIR)/config.mk

#cpp_flags += -Iunix/ -Iuip/ -Iapps/webserver

#LIB	= libuip.a
#APPS	= webserver

obj-y += unix/unix.o unix/clock-arch.o

ifneq ($(CONFIG_RECOVER_MODE),)
obj-y +=  apps/failsafe/httpd.o apps/failsafe/http-strings.o \
	   apps/failsafe/httpd-fs.o apps/failsafe/httpd-cgi.o
else
obj-y +=  apps/webserver/httpd.o apps/webserver/http-strings.o \
	   apps/webserver/httpd-fs.o apps/webserver/httpd-cgi.o
endif

obj-y +=  uip/uip.o uip/uip_arp.o uip/uiplib.o uip/psock.o uip/timer.o \
	   uip/uip-neighbor.o

#OBJS	= $(UIP_OBJS) $(APP_OBJS) $(OS_OBJS)
#
#all: $(LIB)
#
#$(LIB):	$(OBJS)
#	$(AR) crv $@ $(OBJS)
#
##########################################################################
#
#.depend:	Makefile $(OBJS:.o=.c)
#		$(CC) -M $(CFLAGS) $(OBJS:.o=.c) > $@
#
#sinclude .depend
#
##########################################################################


