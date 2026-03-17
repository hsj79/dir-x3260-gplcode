#
# Copyright (C) 2006-2014 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=libpaho-mqtt
PKG_VERSION:=2019-01-29
PKG_RELEASE:=1

PKG_SOURCE_PROTO:=git
PKG_SOURCE_URL:=https://github.com/eclipse/paho.mqtt.c
PKG_SOURCE_SUBDIR:=$(PKG_NAME)-$(PKG_VERSION)
PKG_SOURCE_VERSION:=26c6c990363e7bffc96f31790a18604e4185ce15
PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION)-$(PKG_SOURCE_VERSION).tar.gz

PKG_BUILD_PARALLEL:=1
PKG_INSTALL:=1
PKG_FIXUP:=autoreconf

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/cmake.mk

define Package/libpaho-mqtt
  SECTION:=libs
  CATEGORY:=Libraries
  TITLE:=libpaho-mqtt (RFC 2119) implementation in C
  URL:=http://mqtt.org/
  DEPENDS:=+libopenssl +libpthread
endef

define Package/libpaho-mqtt/description
	libpaho-mqtt implements a lightweight application-protocol for devices that are
	constrained their resources such as computing power, RF range,
	memory, bandwith, or network packet sizes. This protocol, mqtt was
	standardized in the IETF as RFC 2119.
endef

CMAKE_OPTIONS += -DPAHO_WITH_SSL=TRUE

define Build/InstallDev
	$(INSTALL_DIR) $(1)/usr/include
	$(CP) -a $(PKG_INSTALL_DIR)/usr/include/* $(1)/usr/include/
	$(INSTALL_DIR) $(1)/usr/lib
	$(CP) $(PKG_INSTALL_DIR)/usr/lib/* $(1)/usr/lib/
endef

define Package/libpaho-mqtt/install
	$(INSTALL_DIR) $(1)/usr/lib
	$(CP) $(PKG_INSTALL_DIR)/usr/lib/* $(1)/usr/lib/
endef

$(eval $(call BuildPackage,libpaho-mqtt))
