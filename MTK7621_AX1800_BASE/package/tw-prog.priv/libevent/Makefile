#
# Copyright (C) 2006-2011 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=libevent
PKG_VERSION:=2.0.22
PKG_RELEASE:=2

PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)-$(PKG_VERSION)-stable
PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION)-stable.tar.gz
PKG_SOURCE_URL:=http://www.monkey.org/~provos/
PKG_MD5SUM:=a00e037e4d3f9e4fe9893e8a2d27918c

PKG_FIXUP:=autoreconf
PKG_INSTALL:=1
PKG_BUILD_PARALLEL:=1

include $(INCLUDE_DIR)/package.mk

define Package/libevent/Default
  SECTION:=libs
  CATEGORY:=Libraries
  TITLE:=Event notification library
  DEPENDS:=+librt +libcrypto +libssl +libcurl
  URL:=http://www.monkey.org/~provos/libevent/
endef

define Package/libevent/Default/description
	The libevent API provides a mechanism to execute a callback function
	when a specific event occurs on a file descriptor or after a timeout
	has been reached. Furthermore, libevent also support callbacks due
	to signals or regular timeouts.

	libevent is meant to replace the event loop found in event driven
	network servers. An application just needs to call event_dispatch()
	and then add or remove events dynamically without having to change
	the event loop.
endef

define Package/libevent
  $(call Package/libevent/Default)
  TITLE+= library (version 2.0)
endef

define Package/libevent/description
	$(call Package/libevent/Default/description)

	This package contains the libevent shared library historically
	containing both the core & extra libraries.
endef

define Package/libevent-core
  $(call Package/libevent/Default)
  TITLE+= core library (version 2.0)
endef

define Package/libevent-core/description
	$(call Package/libevent/Default/description)

	This package contains the libevent core shared library for the event,
	buffer & utility functions.
endef

define Package/libevent-extra
  $(call Package/libevent/Default)
  TITLE+= extra library (version 2.0)
endef

define Package/libevent-extra/description
	$(call Package/libevent/Default/description)

	This package contains the libevent extra shared library for specific
	protocols including HTTP, DNS & RPC.
endef

define Package/libevent-openssl
  $(call Package/libevent/Default)
  TITLE+= OpenSSL library (version 2.0)
  DEPENDS+=+libopenssl
endef

define Package/libevent-openssl/description
	$(call Package/libevent/Default/description)

	This package contains the libevent OpenSSL shared library for encrypted
	bufferevents.
endef

define Package/libevent-pthreads
  $(call Package/libevent/Default)
  TITLE+= Pthreads library (version 2.0)
  DEPENDS+=+libpthread
endef

define Package/libevent-pthreads/description
	$(call Package/libevent/Default/description)

	This package contains the libevent Pthreads shared library for
	threading & locking.
endef

TARGET_CFLAGS += $(FPIC)

CONFIGURE_ARGS += \
	--enable-shared \
	--enable-static \

MAKE_FLAGS += \
	CFLAGS="$(TARGET_CFLAGS)" \

define Build/InstallDev
	echo "[LCC] libevent : InstallDev start" 
#	$(INSTALL_DIR) $(1)/usr/lib
#	$(CP) $(BUILD_DIR)/openssl-OpenSSL_1_0_2j/ipkg-install/usr/lib/libcrypto.so* $(1)/usr/lib/
#	$(CP) $(BUILD_DIR)/openssl-OpenSSL_1_0_2j/ipkg-install/usr/lib/libssl.so* $(1)/usr/lib/
	
	$(INSTALL_DIR) $(1)/usr/include/libevent
	$(CP) $(PKG_INSTALL_DIR)/usr/include/* $(1)/usr/include/libevent/
	$(INSTALL_DIR) $(1)/usr/lib/libevent
	$(CP) $(PKG_INSTALL_DIR)/usr/lib/*.{a,so} $(1)/usr/lib/libevent/
endef

define Package/libevent/install
	echo "[LCC] libevent : install start" 
	
#	$(INSTALL_DIR) $(1)/usr/lib
#	$(CP) $(BUILD_DIR)/openssl-OpenSSL_1_0_2j/ipkg-install/usr/lib/libcrypto.so* $(1)/usr/lib/
#	$(CP) $(BUILD_DIR)/openssl-OpenSSL_1_0_2j/ipkg-install/usr/lib/libssl.so* $(1)/usr/lib/
	
	$(INSTALL_DIR) $(1)/usr/lib
	$(CP) $(PKG_INSTALL_DIR)/usr/lib/*.so* $(1)/usr/lib/
endef

$(eval $(call BuildPackage,libevent))
$(eval $(call BuildPackage,libevent-core))
$(eval $(call BuildPackage,libevent-extra))
$(eval $(call BuildPackage,libevent-openssl))
$(eval $(call BuildPackage,libevent-pthreads))
