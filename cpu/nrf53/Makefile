# define the module that is build
MODULE = cpu

# add a list of subdirectories, that should also be build
DIRS = periph $(RIOTCPU)/cortexm_common $(RIOTCPU)/nrf5x_common vectors

ifneq (,$(filter nrf53_ipc,$(USEMODULE)))
  DIRS += ipc
endif
ifneq (,$(filter nrf53_ieee802154_ipc,$(USEMODULE)))
  DIRS += ieee802154_ipc
endif
ifneq (,$(filter nrf53_ieee802154_ipc_server,$(USEMODULE)))
  DIRS += ieee802154_ipc_server
endif

include $(RIOTBASE)/Makefile.base
