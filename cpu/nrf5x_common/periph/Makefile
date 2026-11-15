MODULE = nrf5x_common_periph

# Select the specific implementation for `periph_i2c`
ifneq (,$(filter periph_i2c,$(USEMODULE)))
  ifneq (,$(filter $(CPU_FAM),nrf52 nrf53 nrf9160))
    SRC += i2c_nrf52_nrf9160.c
  endif
endif

# Select the specific implementation for `periph_pwm`
# nRF51 has its own PWM driver variant in its periph driver folder
ifneq (,$(filter periph_pwm,$(USEMODULE)))
  ifneq (,$(filter $(CPU_FAM),nrf52 nrf53 nrf9160))
    SRC += pwm_nrfxx.c
  endif
endif

# Select the specific implementation for `periph_spi`
ifneq (,$(filter periph_spi,$(USEMODULE)))
  ifneq (,$(filter $(CPU_FAM),nrf52 nrf53 nrf9160))
    SRC += spi_nrf52_nrf9160.c
  endif
endif

# the application core of the nRF5340 has no RNG, it uses the one of the network
# core, see cpu/nrf53/periph/hwrng.c
ifeq (nrf5340_app,$(CPU_MODEL))
  SUBMODULES_NO_SRC += hwrng.c
endif

include $(RIOTMAKE)/periph.mk
