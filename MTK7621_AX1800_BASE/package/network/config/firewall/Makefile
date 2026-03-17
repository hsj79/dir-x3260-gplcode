#
# Copyright (C) 2013-2016 OpenWrt.org
# Copyright (C) 2016 LEDE project
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=firewall
PKG_RELEASE:=1

PKG_SOURCE_PROTO:=git
PKG_SOURCE_URL=$(LEDE_GIT)/project/firewall3.git
PKG_SOURCE_DATE:=2017-05-27
PKG_SOURCE_VERSION:=a4d98aea373e04f3fdc3c492c1688ba52ce490a9
PKG_MIRROR_HASH:=55402b1e6bb471f6aed599c61c1c63b58212f5789f094d78247646fc0a7cf435
PKG_MAINTAINER:=Jo-Philipp Wich <jo@mein.io>
PKG_LICENSE:=ISC

PKG_CONFIG_DEPENDS := CONFIG_IPV6

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/cmake.mk

define Package/firewall
  SECTION:=net
  CATEGORY:=Base system
  TITLE:=OpenWrt C Firewall
  DEPENDS:=+libubox +libubus +libuci +libip4tc +IPV6:libip6tc +libxtables +kmod-ipt-core +kmod-ipt-conntrack +kmod-ipt-nat
endef

define Package/firewall/description
 This package provides a config-compatible C implementation of the UCI firewall.
endef

define Package/firewall/conffiles
/etc/config/firewall
/etc/firewall.user
endef


define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

TARGET_CFLAGS += -ffunction-sections -fdata-sections
TARGET_LDFLAGS += -Wl,--gc-sections
CMAKE_OPTIONS += $(if $(CONFIG_IPV6),,-DDISABLE_IPV6=1)

define Package/firewall/install
	$(INSTALL_DIR) $(1)/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/firewall3 $(1)/sbin/fw3
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/firewall.init $(1)/etc/init.d/firewall
	$(INSTALL_BIN) ./files/fix_firewall $(1)/etc/init.d/fix_firewall
	$(INSTALL_DIR) $(1)/etc/hotplug.d/iface
	$(INSTALL_DATA) ./files/firewall.hotplug $(1)/etc/hotplug.d/iface/20-firewall
	$(INSTALL_DIR) $(1)/etc/hotplug.d/dhcp6c
	$(INSTALL_DATA) ./files/firewallv6_acl.hotplug $(1)/etc/hotplug.d/dhcp6c/35-firewall
	$(INSTALL_DIR) $(1)/etc/config/
	$(INSTALL_DATA) ./files/firewall.config $(1)/etc/config/firewall
	$(INSTALL_DATA) ./files/webfilter.config $(1)/etc/config/webfilter
	$(INSTALL_DATA) ./files/AdvFirewall.config $(1)/etc/config/AdvFirewall
	$(INSTALL_DATA) ./files/acl.config $(1)/etc/config/acl
	$(INSTALL_DATA) ./files/parentcontrol.config $(1)/etc/config/parentcontrol
	$(INSTALL_DATA) ./files/wakeonlan.config $(1)/etc/config/wakeonlan
	$(INSTALL_DATA) ./files/MacFilter.config $(1)/etc/config/MacFilter
	$(INSTALL_BIN) ./files/macfilter.init $(1)/etc/init.d/macfilter
	$(INSTALL_DIR) $(1)/etc/
	$(INSTALL_DATA) ./files/firewall.user $(1)/etc/firewall.user
	$(INSTALL_DATA) ./files/firewall.adv $(1)/etc/firewall.adv
	$(INSTALL_DATA) ./files/firewall.portal $(1)/etc/firewall.portal
	$(INSTALL_DATA) ./files/firewall.guest $(1)/etc/firewall.guest
	$(INSTALL_DATA) ./files/firewall.parentcontrol $(1)/etc/firewall.parentcontrol
	$(INSTALL_DATA) ./files/firewall.acl $(1)/etc/firewall.acl
	$(INSTALL_DATA) ./files/firewall.webfilter $(1)/etc/firewall.webfilter
	$(INSTALL_DATA) ./files/firewall.elsefilter $(1)/etc/firewall.elsefilter
	$(INSTALL_DATA) ./files/firewall.wakeonlan $(1)/etc/firewall.wakeonlan
endef

$(eval $(call BuildPackage,firewall))
