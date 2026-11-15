# IEEE 802.15.4 radio on the nRF5340 network core

The IEEE 802.15.4 radio driver and the SubMAC (acknowledgements,
retransmissions, CSMA-CA) run on the network core of the nRF5340, next to
the radio. The application core gets the radio as a netdev over
`nrf53_ipc`: GNRC and the application run there.

A GNRC application for the `nrf5340dk-app` board uses this application for
its network core by default: `make flash` builds and flashes both.

    make -C examples/networking/gnrc/networking BOARD=nrf5340dk-app flash

Flash it alone with:

    make BOARD=nrf5340dk-net flash

The network core prints on the second virtual COM port of the DK.
