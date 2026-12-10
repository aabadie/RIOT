PKG_NAME=nrfx_mdk
PKG_URL=https://github.com/NordicSemiconductor/nrfx
# Release 4.7.1
PKG_VERSION=5822caf07442042310103c391dd91cbcaaaa1beb
PKG_LICENSE=BSD-3-Clause

# Only the MDK headers of the nRF54L family are fetched. They use includes
# relative to their location in the MDK, so they are used in place and need
# no patch.
NRFX_MDK_DIR = bsp/stable/mdk

PKG_SPARSE_PATHS  = $(NRFX_MDK_DIR)/common/compiler_abstraction.h
PKG_SPARSE_PATHS += $(NRFX_MDK_DIR)/common/system_nrf.h

PKG_SPARSE_PATHS += $(NRFX_MDK_DIR)/nrf54l/nrf54l15/nrf54l15_types.h
PKG_SPARSE_PATHS += $(NRFX_MDK_DIR)/nrf54l/nrf54l15/nrf54l15_global.h
PKG_SPARSE_PATHS += $(NRFX_MDK_DIR)/nrf54l/nrf54l15/nrf54l15_application.h
PKG_SPARSE_PATHS += $(NRFX_MDK_DIR)/nrf54l/nrf54l15/nrf54l15_application_peripherals.h

PKG_SPARSE_PATHS += $(NRFX_MDK_DIR)/nrf54l/nrf54lm20b/nrf54lm20b_types.h
PKG_SPARSE_PATHS += $(NRFX_MDK_DIR)/nrf54l/nrf54lm20b/nrf54lm20b_global.h
PKG_SPARSE_PATHS += $(NRFX_MDK_DIR)/nrf54l/nrf54lm20b/nrf54lm20b_application.h
PKG_SPARSE_PATHS += $(NRFX_MDK_DIR)/nrf54l/nrf54lm20b/nrf54lm20b_application_peripherals.h

include $(RIOTBASE)/pkg/pkg.mk

all:
	@:
