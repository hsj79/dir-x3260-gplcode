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
#include $(INCLUDE_DIR)/kernel.mk

# Name and release number of this package

PKG_NAME:=mDNSResponder
PKG_VERSION:=320.5.1
PKG_RELEASE:=1

# This specifies the directory where we’re going to build the program.
# The root build directory, $(BUILD_DIR), is by default the build_mipsel
# directory in your OpenWrt SDK directory

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)
include $(INCLUDE_DIR)/package.mk

# Specify package information for this program.
# The variables defined here should be self explanatory.
# If you are running Kamikaze, delete the DESCRIPTION
# variable below and uncomment the Kamikaze define
# directive for the description below

define Package/mDNSResponder
	SECTION:=TW Prog Priv
	CATEGORY:=TW Prog Priv
	TITLE:=mDNSResponder -- mDNSResponder suite
endef

# Uncomment portion below for Kamikaze and delete DESCRIPTION variable above
define Package/mDNSResponder/description
	mDNSResponder is a protocol based domain name system (DNS) packet format.
endef

# Specify what needs to be done to prepare for building the package.
# In our case, we need to copy the source files to the build directory.
# This is NOT the default. The default uses the PKG_SOURCE_URL and the
# PKG_SOURCE which is not defined here to download the source from the web.
# In order to just build a simple program that we have just written, it is
# much easier to do it this way.

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	mkdir -p $(PKG_BUILD_DIR)/mDNSPosix/build/prod/
	$(CP) ./src/* $(PKG_BUILD_DIR)/
	$(CP) ./src/mDNSResponderPosix $(PKG_BUILD_DIR)/mDNSPosix/build/prod/
endef


TARGET_CPPFLAGS := -I$(LINUX_DIR)/include

define Package/mDNSResponder/install
	$(INSTALL_DIR) $(1)/sbin/
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/mDNSPosix/build/prod/mDNSResponderPosix $(1)/sbin/mDNSResponder
	$(INSTALL_DIR) $(1)/etc/init.d
ifeq ("$(CONFIG_PACKAGE_mydlink)", "y")
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/files/mDNSResponder_mydlink.init $(1)/etc/init.d/mDNSRespondersrv
else
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/files/mDNSResponder.init $(1)/etc/init.d/mDNSRespondersrv
endif	
	$(INSTALL_DIR) $(1)/etc
	$(INSTALL_DATA) $(PKG_BUILD_DIR)/files/mDNSResponder.conf $(1)/etc/
endef


# This line executes the necessary commands to compile our program.
# The above define directives specify all the information needed, but this
# line calls BuildPackage which in turn actually uses this information to
# build a package.


$(eval $(call BuildPackage,mDNSResponder))
