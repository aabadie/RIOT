# RNG of the nRF5340 network core

The application core of the nRF5340 has no RNG: its `periph_hwrng` gets
random bytes from the RNG of the network core, over `nrf53_ipc`. Any RIOT
firmware of the network core that uses `nrf53_ipc` serves them, e.g. the
NimBLE controller or the IEEE 802.15.4 radio.

This application only serves the RNG: an application of the `nrf5340dk-app`
board that uses `periph_hwrng` and nothing else of the network core uses it
as `NETCORE_APP` by default, `make flash` builds and flashes both.

    make -C tests/periph/hwrng BOARD=nrf5340dk-app flash term

Flash it alone with:

    make BOARD=nrf5340dk-net flash
