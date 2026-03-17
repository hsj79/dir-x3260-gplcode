#
# hua.shao@mediatek.com
#
# MTK Property Software.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=miniupnpd
PKG_VERSION:=2.1.20180706
PKG_RELEASE:=2

PKG_SOURCE_URL:=http://miniupnp.free.fr/files
PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION).tar.gz
PKG_MD5SUM:=ca5344eba200e4a6d1313849d68310f6
PKG_SOURCE_SUBDIR:=$(PKG_NAME)-$(PKG_VERSION)
PKG_BUILD_DIR:=$(BUILD_DIR)/$(PKG_NAME)-$(PKG_VERSION)
PKG_KCONFIG:=RALINK_MT7620 RALINK_MT7621 RALINK_MT7628
PKG_CONFIG_DEPENDS:=$(foreach c, $(PKG_KCONFIG),$(if $(CONFIG_$c),CONFIG_$(c)))
include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/kernel.mk

define Package/miniupnpd-2.1
  SECTION:=MTK Properties
  CATEGORY:=MTK Properties
  DEPENDS:=+iptables +libip4tc +IPV6:libip6tc +libiptc +libmnl  +libnfnetlink  +libopenssl
  # +libnetfilter_conntrack +libssl +libcrypto
  TITLE:=Miniupnpd Daemon
  SUBMENU:=Applications
endef

define Package/miniupnpd-2.1/description
  sync DIR2150 Miniupnpd Daemon.
endef

		
TARGET_CFLAGS += \
	$(foreach c, $(PKG_KCONFIG),$(if $(CONFIG_$c),-DCONFIG_$(c)=$(CONFIG_$c)))

define Build/Prepare
	$(call Build/Prepare/Default)
	echo "OpenWrt/$(OPENWRTVERSION)" | tr \(\)\  _ >$(PKG_BUILD_DIR)/os.openwrt
endef

MAKE_FLAGS += \
	LIBS="" \
	CC="$(TARGET_CC) -DIPTABLES_143 -lnfnetlink -lip4tc $(if $(CONFIG_IPV6),-lip6tc)" \
	CONFIG_OPTIONS="$(if $(CONFIG_IPV6),--ipv6) --leasefile" \
	-f Makefile.linux \
	miniupnpd

define Package/miniupnpd-2.1/install
	$(INSTALL_DIR) $(1)/usr/lib
	# $(CP) $(BUILD_DIR)/openssl-1.0.2s/ipkg-install/usr/lib/libcrypto.so* $(1)/usr/lib/
	$(CP) $(KERNEL_BUILD_DIR)/iptables-1.6.2/ipkg-install/usr/lib/libiptc.so* $(1)/usr/
	$(CP) $(BUILD_DIR)/libnfnetlink-1.0.1/ipkg-install/usr/lib/libnfnetlink.so* $(1)/usr/
	$(CP) $(BUILD_DIR)/util-linux-2.29.2/.libs/libuuid.so* $(1)/usr/
	# $(CP) $(BUILD_DIR)/openssl-1.0.2s/ipkg-install/usr/lib/libssl.so* $(1)/usr/lib/
	
	$(INSTALL_DIR) $(1)/usr/sbin $(1)/etc/init.d $(1)/etc/config $(1)/etc/uci-defaults $(1)/etc/hotplug.d/iface $(1)/usr/share/miniupnpd
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/miniupnpd $(1)/usr/sbin/miniupnpd
	$(INSTALL_BIN) ./files/miniupnpd.init $(1)/etc/init.d/miniupnpd
	$(INSTALL_CONF) ./files/upnpd.config $(1)/etc/config/upnpd
	$(INSTALL_DATA) ./files/miniupnpd.hotplug $(1)/etc/hotplug.d/iface/50-miniupnpd
	$(INSTALL_DATA) ./files/miniupnpd.defaults $(1)/etc/uci-defaults/99-miniupnpd
	$(INSTALL_DATA) ./files/firewall.include $(1)/usr/share/miniupnpd/firewall.include
endef

$(eval $(call BuildPackage,miniupnpd-2.1))
