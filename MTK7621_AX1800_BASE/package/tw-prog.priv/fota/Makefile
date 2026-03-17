#############################################
# OpenWrt Makefile for helloworld program
#
#
# Most of the variables used here are defined in
# the include directives below. We just need to
# specify a basic description of the package,
# where to build our program, where to find
# the source files, and where to install the
# compiled program on the router.
#
# Be very careful of spacing in this file.
# Indents should be tabs, not spaces, and
# there should be no trailing whitespace in
# lines that are not commented.
#
##############################################

include $(TOPDIR)/rules.mk
include $(INCLUDE_DIR)/kernel.mk

# Name and release number of this package

PKG_NAME:=fota
PKG_RELEASE:=1

# This specifies the directory where we¡¯re going to build the program.
# The root build directory, $(BUILD_DIR), is by default the build_mipsel
# directory in your OpenWrt SDK directory

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)
include $(INCLUDE_DIR)/package.mk

# Specify package information for this program.
# The variables defined here should be self explanatory.
# If you are running Kamikaze, delete the DESCRIPTION
# variable below and uncomment the Kamikaze define
# directive for the description below

define Package/fota
	SECTION:=TW Prog Priv
	CATEGORY:=TW Prog Priv
	DEPENDS:= +libuci +libjson-c +libcurl +libpthread +libubus +libblobmsg-json +libcommon +libnvram_ext
	TITLE:=fota
endef

# Uncomment portion below for Kamikaze and delete DESCRIPTION variable above
define Package/fota/description
	WriteMTDflash Tools
endef

# Specify what needs to be done to prepare for building the package.
# In our case, we need to copy the source files to the build directory.
# This is NOT the default. The default uses the PKG_SOURCE_URL and the
# PKG_SOURCE which is not defined here to download the source from the web.
# In order to just build a simple program that we have just written, it is
# much easier to do it this way.

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	mkdir -p ./lib/
	$(CP) ./src/* $(PKG_BUILD_DIR)/
endef

#define Build/Prepare
#       $(SCRIPT_DIR)/mksymlink $(PKG_SRC_DIR) $(PKG_BUILD_DIR)
#endef

TARGET_CPPFLAGS := -I$(LINUX_DIR)/include/generated
	
# We do not need to define Build/Configure or Build/Compile directives
# The defaults are appropriate for compiling a simple program such as this one
# Specify where and how to install the program. Since we only have one file,
# the helloworld executable, install it by copying it to the /bin directory on
# the router. The $(1) variable represents the root directory on the router running
# OpenWrt. The $(INSTALL_DIR) variable contains a command to prepare the install
# directory if it does not already exist. Likewise $(INSTALL_BIN) contains the
# command to copy the binary file from its current location (in our case the build
# directory) to the install directory.

define Package/fota/install
	$(INSTALL_DIR) $(1)/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/fota_config $(1)/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/fota_output $(1)/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/fota $(1)/bin
	$(INSTALL_DIR) $(1)/lib
	$(INSTALL_BIN) ./lib/libcurl.so.* $(1)/lib/
	$(INSTALL_BIN) ./lib/libz.so.* $(1)/lib/
	# $(INSTALL_BIN) $(STAGING_DIR)/usr/lib/libcurl.so.* $(1)/lib/
	# $(INSTALL_BIN) $(STAGING_DIR)/usr/lib/libz.so.* $(1)/lib/
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/libfota_common.so $(1)/lib/libfota_common.so
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/libfota_api.so $(1)/lib/libfota_api.so
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_DATA) ./files/etc/config/fota $(1)/etc/config/
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) ./files/etc/init.d/fotaCheck.sh $(1)/usr/sbin/
	$(INSTALL_BIN) ./files/etc/init.d/fota_monitor.sh $(1)/usr/sbin/
	$(INSTALL_DIR) $(1)/etc/hotplug.d/iface
	$(INSTALL_BIN) ./files/etc/init.d/fota.hotplug $(1)/etc/hotplug.d/iface/100-fota
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/cacert.pem $(1)/etc
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/cacert_cn.pem $(1)/etc
endef

# This line executes the necessary commands to compile our program.
# The above define directives specify all the information needed, but this
# line calls BuildPackage which in turn actually uses this information to
# build a package.

$(eval $(call BuildPackage,fota))
