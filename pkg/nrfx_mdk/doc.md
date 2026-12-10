@defgroup pkg_nrfx_mdk   Nordic nrfx 4.x MDK headers
@ingroup  pkg
@brief    Provides the vendor headers of the nRF54L family from nrfx 4.x

# Introduction

The nRF54L family uses the MDK headers of nrfx 4.x, which provides the
headers of all the members of the family. The other nRF families still use the
headers of nrfx 3.x, provided by @ref pkg_nrfx.

Only the headers of the supported CPU models are fetched, with a sparse
checkout. They use includes relative to their location in the MDK, so they
are used in place.

# License

Licensed under BSD-3-Clause.

@see      https://github.com/NordicSemiconductor/nrfx
