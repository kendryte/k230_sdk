################################################################################
#
# crypto-test
#
################################################################################
PUFS_TEST_LOCAL_PATH:= $(realpath $(TOPDIR))"/../package/pufs_test"
PUFS_TEST_DIR_NAME := pufs_test
PUFS_TEST_APP_NAME := pufs_test_demo

PUFS_TEST_SITE = $(realpath $(TOPDIR))"/../package/pufs_test/src"
PUFS_TEST_SITE_METHOD = local


define PUFS_TEST_BUILD_CMDS
	$(TARGET_MAKE_ENV) $(MAKE) CC="$(TARGET_CC)" -C $(@D)
endef

define PUFS_TEST_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/$(PUFS_TEST_APP_NAME) $(TARGET_DIR)/usr/bin/$(PUFS_TEST_APP_NAME)
endef

$(eval $(generic-package))
