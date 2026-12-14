/* ODE 0.5.0 configuration for the ScummVM NGI engine. Written by scripts/ngi_import_ode.py: upstream generates
 * this file per machine (configurator.c, VC6/_configs/config-double-trimesh.h). */

#ifndef _ODE_CONFIG_H_
#define _ODE_CONFIG_H_

/* standard system headers */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdarg.h>
#include <float.h>
#include <stdint.h>

namespace NGI {
namespace ODE {

/* integer types */
typedef signed char int8;
typedef unsigned char uint8;
typedef short int16;
typedef unsigned short uint16;
typedef int int32;
typedef unsigned int uint32;

/* an integer type that we can safely cast a pointer to and from without loss of bits */
typedef uintptr_t intP;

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
