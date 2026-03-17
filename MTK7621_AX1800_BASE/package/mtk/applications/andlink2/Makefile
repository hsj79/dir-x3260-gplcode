#
# hua.shao@mediatek.com
#
# MTK Property Software.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=andlink2
PKG_RELEASE:=1

PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)

include $(INCLUDE_DIR)/package.mk

define Package/andlink2
  SECTION:=MTK Properties
  CATEGORY:=MTK Properties
  TITLE:=MTK AndLink2 Daemon
  DEPENDS:=+libpthread +libopenssl +librt +libuci +zlib +libc

  SUBMENU:=Applications
endef

define Package/andlink2/description
  AndLink Daemon
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/	
endef

TARGET_CFLAGS += -Wall


define Build/Configure
endef

define Package/andlink2/install
	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_DIR) $(1)/etc/andlink2
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/andlink2 $(1)/usr/bin
	$(CP) $(PKG_BUILD_DIR)/network/adapt/hynetwork.conf $(1)/etc/andlink2
	$(CP) $(PKG_BUILD_DIR)/network/adapt/ssl $(1)/etc/andlink2
endef

$(eval $(call BuildPackage,andlink2))

