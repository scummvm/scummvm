/* ODE 0.5.0 configuration for the ScummVM NGI engine. Written by scripts/ngi_import_ode.py: upstream generates
 * this file per machine (configurator.c, VC6/_configs/config-double-trimesh.h). */

#ifndef _ODE_CONFIG_H_
#define _ODE_CONFIG_H_

/* ScummVM system headers: the integer types come from there too */
#include "common/scummsys.h"

#include <float.h>

namespace NGI {
namespace ODE {

/* an integer type that we can safely cast a pointer to and from without loss of bits */
typedef uintptr intP;

} // End of namespace ODE
} // End of namespace NGI

/* select the base floating point type: double as in the Windows games (lostpilots, vladimir, fullkatya, muromets) */
#ifdef NGI_ODE_SINGLE_PRECISION
#define dSINGLE 1
#define dInfinity FLT_MAX
#else
#define dDOUBLE 1
#define dInfinity DBL_MAX
#endif

/* enable trimesh support (OPCODE) */
#define dTRIMESH_ENABLED 1

#endif
