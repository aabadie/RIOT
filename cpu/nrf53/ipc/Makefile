MODULE = nrf53_ipc

SRC = nrf53_ipc.c
# the network core serves random bytes to the application core
ifneq (,$(filter nrf53_ipc_rng,$(USEMODULE)))
  ifeq (nrf5340_net,$(CPU_MODEL))
    SRC += nrf53_ipc_rng_server.c
  endif
endif

include $(RIOTBASE)/Makefile.base
