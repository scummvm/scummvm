/*************************************************************************
 *                                                                       *
 * Open Dynamics Engine, Copyright (C) 2001,2002 Russell L. Smith.       *
 * All rights reserved.  Email: russ@q12.org   Web: www.q12.org          *
 *                                                                       *
 * This library is free software; you can redistribute it and/or         *
 * modify it under the terms of EITHER:                                  *
 *   (1) The GNU Lesser General Public License as published by the Free  *
 *       Software Foundation; either version 2.1 of the License, or (at  *
 *       your option) any later version. The text of the GNU Lesser      *
 *       General Public License is included with this library in the     *
 *       file LICENSE.TXT.                                               *
 *   (2) The BSD-style license that is included with this library in     *
 *       the file LICENSE-BSD.TXT.                                       *
 *                                                                       *
 * This library is distributed in the hope that it will be useful,       *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the files    *
 * LICENSE.TXT and LICENSE-BSD.TXT for more details.                     *
 *                                                                       *
 *************************************************************************/

#include "engines/ngi/physics/ode/include/ode/config.h"
#include "engines/ngi/physics/ode/include/ode/error.h"

#include "common/debug.h"
#include "common/str.h"
#include "common/textconsole.h"

namespace NGI {
namespace ODE {



static dMessageFunction *error_function = 0;
static dMessageFunction *debug_function = 0;
static dMessageFunction *message_function = 0;


void dSetErrorHandler (dMessageFunction *fn)
{
  error_function = fn;
}


void dSetDebugHandler (dMessageFunction *fn)
{
  debug_function = fn;
}


void dSetMessageHandler (dMessageFunction *fn)
{
  message_function = fn;
}


dMessageFunction *dGetErrorHandler()
{
  return error_function;
}


dMessageFunction *dGetDebugHandler()
{
  return debug_function;
}


dMessageFunction *dGetMessageHandler()
{
  return message_function;
}


static Common::String formatMessage (int num, const char *msg1, const char *msg2,
				     va_list ap)
{
  Common::String text = Common::String::vformat (msg2,ap);
  if (num) return Common::String::format ("%s %d: %s",msg1,num,text.c_str());
  return Common::String::format ("%s: %s",msg1,text.c_str());
}

static void printMessage (int num, const char *msg1, const char *msg2,
			  va_list ap)
{
  debug ("%s",formatMessage (num,msg1,msg2,ap).c_str());
}


void dError (int num, const char *msg, ...)
{
  va_list ap;
  va_start (ap,msg);
  if (error_function) {
    error_function (num,msg,ap);
    va_end (ap);
    error ("ODE Error %d",num);
  }
  Common::String text = formatMessage (num,"ODE Error",msg,ap);
  va_end (ap);
  error ("%s",text.c_str());
}


void dDebug (int num, const char *msg, ...)
{
  va_list ap;
  va_start (ap,msg);
  if (debug_function) {
    debug_function (num,msg,ap);
    va_end (ap);
    error ("ODE INTERNAL ERROR %d",num);
  }
  Common::String text = formatMessage (num,"ODE INTERNAL ERROR",msg,ap);
  va_end (ap);
  error ("%s",text.c_str());
}


void dMessage (int num, const char *msg, ...)
{
  va_list ap;
  va_start (ap,msg);
  if (message_function) message_function (num,msg,ap);
  else printMessage (num,"ODE Message",msg,ap);
  va_end (ap);
}

} // End of namespace ODE
} // End of namespace NGI
