MODULE = cpu_common
DIRS = periph

ifneq (,$(filter nrf_shared_serial_irq,$(USEMODULE)))
DIRS += shared_irq
endif
# build one of the radio drivers, if enabled
ifneq (,$(filter nrf802154,$(USEMODULE)))
  DIRS += radio/nrf802154
endif
ifneq (,$(filter nrfble,$(USEMODULE)))
  DIRS += radio/nrfble
endif
ifneq (,$(filter nrfmin,$(USEMODULE)))
  DIRS += radio/nrfmin
endif

include $(RIOTBASE)/Makefile.base
