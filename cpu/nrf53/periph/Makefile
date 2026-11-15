# hwrng.c is the RNG of the network core, for the application core: the network
# core has its own RNG, see cpu/nrf5x_common/periph/hwrng.c
ifneq (nrf5340_app,$(CPU_MODEL))
  SUBMODULES_NO_SRC += hwrng.c
endif

include $(RIOTMAKE)/periph.mk
