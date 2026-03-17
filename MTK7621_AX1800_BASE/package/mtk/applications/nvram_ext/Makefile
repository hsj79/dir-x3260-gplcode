#
# Copyright (C) 2010-2014 hua.shao@mediatek.com
#
# MTK Property Software.
#

include $(TOPDIR)/rules.mk
include $(TOPDIR)/include/kernel.mk

PKG_NAME:=nvram_ext
PKG_REVISION:=1.00
PKG_RELEASE:=1
PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)

include $(INCLUDE_DIR)/package.mk

define Package/nvram_ext
  CATEGORY:=MTK Properties
  SUBMENU:=Applications
  TITLE:=MTK nvram tool
  DEPENDS:=@(TARGET_ramips||TARGET_mediatek) +libc +libnvram_ext
  MENU:=1
endef

define Package/libnvram_ext
  CATEGORY:=MTK Properties
  SUBMENU:=Libraries
  TITLE:=MTK nvram library
  DEPENDS:=@(TARGET_ramips||TARGET_mediatek) +libc
endef
define Package/nvram_ext/description
  MTK nvram_ext tool
endef

define Package/libnvram_ext/description
  MTK nvram_ext library
endef

define Package/libnvram_ext/extra_provides
	echo "libnvram.so";
endef
TARGET_CFLAGS += \
	-I$(LINUX_DIR)/include -I$(LINUX_DIR)/include/generated
	
MAKE_FLAGS += \
	CFLAGS="$(TARGET_CFLAGS)"
	
define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
	$(call Build/Prepare/Default)
endef

define Build/InstallDev
	$(INSTALL_DIR) $(1)/usr/include
	$(CP)   ./src/nvram_ext.h $(1)/usr/include/
	$(INSTALL_DIR) $(1)/usr/lib
	$(CP)	$(PKG_BUILD_DIR)/libnvram_ext.so $(1)/usr/lib/
endef

define Package/nvram_ext/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/nvram $(1)/usr/bin
endef

define Package/libnvram_ext/install
	$(INSTALL_BIN) $(BUILD_DIR)/nvram/libnvram.so $(PKG_BUILD_DIR)/
	$(INSTALL_DIR) $(1)/usr/lib
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/libnvram_ext.so $(1)/usr/lib
endef
$(eval $(call BuildPackage,libnvram_ext))
$(eval $(call BuildPackage,nvram_ext))

