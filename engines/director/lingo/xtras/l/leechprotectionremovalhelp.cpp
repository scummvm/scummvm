/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/system.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/xtras/l/leechprotectionremovalhelp.h"

/**************************************************
 *
 * USED IN:
 * Burnin' Rubber
 * GoKartGo! Nitro
 *
 **************************************************/

/*
-- xtra LeechProtectionRemovalHelp
new object me
-- Set Properties --
* setTheMoviePath string moviePath -- sets the moviePath property
-- and the path, and the pathName, and _movie.path
* setTheMovieName string movieName -- sets the movieName property
-- and the movie, and _movie.name
* setTheEnvironment_shockMachine integer environment_shockMachine -- sets the environment.shockMachine property
-- and the environmentPropList.shockMachine, and _system.environmentPropList.shockMachine
* setTheEnvironment_shockMachineVersion string environment_shockMachineVersion -- sets the environment.shockMachineVersion property
-- and the environmentPropList.shockMachineVersion, and _system.environmentPropList.shockMachineVersion
* setThePlatform string platform -- sets the platform property
-- and the environment.platform, and the environmentPropList.platform, and _system.environmentPropList.platform
* setTheRunMode string runMode -- sets the runMode property
-- and the environment.runMode, and the environmentPropList.runMode, and _system.environmentPropList.runMode, and _player.runMode
* setTheEnvironment_productBuildVersion string environment_productBuildVersion -- sets the environment.productBuildVersion property
-- and the environmentPropList.productBuildVersion, and _system.environmentPropList.productBuildVersion
* setTheProductVersion string productVersion -- sets the productVersion property
-- and the environment.productVersion, and the environmentPropList.productVersion, and _system.environmentPropList.productVersion, and _player.productVersion
* setTheEnvironment_osVersion string environment_osVersion -- sets the environment.osVersion property
-- and the environmentPropList.osVersion, and _system.environmentPropList.osVersion
* setTheMachineType integer machineType -- sets the machineType property
-- Set External Params --
* setExternalParam string name, string value -- sets an External Param
-- name cannot be empty
-- Force Properties --
* forceTheExitLock integer exitLock -- forces the exitLock property
* forceTheSafePlayer integer safePlayer -- forces the safePlayer property
-- Disable Functions --
* disableGoToNetMovie -- disables goToNetMovie
* disableGoToNetPage -- disables goToNetPage
-- Bugfixes --
* bugfixShockwave3DBadDriverList -- bugfixes Shockwave 3D Bad Driver List
 */

namespace Director {

const char *LeechProtectionRemovalHelpXtra::xlibName = "LeechProtectionRemovalHelp";
const XlibFileDesc LeechProtectionRemovalHelpXtra::fileNames[] = {
	{ "leechprotectionremovalhelp",   nullptr },
	{ nullptr,        nullptr },
};

static MethodProto xlibMethods[] = {
	{ "new",				LeechProtectionRemovalHelpXtra::m_new,		 0, 0,	850 },

	{ nullptr, nullptr, 0, 0, 0 }
};

static BuiltinProto xlibBuiltins[] = {
	{ "setTheMoviePath", LeechProtectionRemovalHelpXtra::m_setTheMoviePath, 1, 1, 850, HBLTIN },
	{ "setTheMovieName", LeechProtectionRemovalHelpXtra::m_setTheMovieName, 1, 1, 850, HBLTIN },
	{ "setTheEnvironment_shockMachine", LeechProtectionRemovalHelpXtra::m_setTheEnvironment_shockMachine, 1, 1, 850, HBLTIN },
	{ "setTheEnvironment_shockMachineVersion", LeechProtectionRemovalHelpXtra::m_setTheEnvironment_shockMachineVersion, 1, 1, 850, HBLTIN },
	{ "setThePlatform", LeechProtectionRemovalHelpXtra::m_setThePlatform, 1, 1, 850, HBLTIN },
	{ "setTheRunMode", LeechProtectionRemovalHelpXtra::m_setTheRunMode, 1, 1, 850, HBLTIN },
	{ "setTheEnvironment_productBuildVersion", LeechProtectionRemovalHelpXtra::m_setTheEnvironment_productBuildVersion, 1, 1, 850, HBLTIN },
	{ "setTheProductVersion", LeechProtectionRemovalHelpXtra::m_setTheProductVersion, 1, 1, 850, HBLTIN },
	{ "setTheEnvironment_osVersion", LeechProtectionRemovalHelpXtra::m_setTheEnvironment_osVersion, 1, 1, 850, HBLTIN },
	{ "setTheMachineType", LeechProtectionRemovalHelpXtra::m_setTheMachineType, 1, 1, 850, HBLTIN },
	{ "setExternalParam", LeechProtectionRemovalHelpXtra::m_setExternalParam, 2, 2, 850, HBLTIN },
	{ "forceTheExitLock", LeechProtectionRemovalHelpXtra::m_forceTheExitLock, 1, 1, 850, HBLTIN },
	{ "forceTheSafePlayer", LeechProtectionRemovalHelpXtra::m_forceTheSafePlayer, 1, 1, 850, HBLTIN },
	{ "disableGoToNetMovie", LeechProtectionRemovalHelpXtra::m_disableGoToNetMovie, 0, 0, 850, HBLTIN },
	{ "disableGoToNetPage", LeechProtectionRemovalHelpXtra::m_disableGoToNetPage, 0, 0, 850, HBLTIN },
	{ "bugfixShockwave3DBadDriverList", LeechProtectionRemovalHelpXtra::m_bugfixShockwave3DBadDriverList, 0, 0, 850, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

LeechProtectionRemovalHelpXtraObject::LeechProtectionRemovalHelpXtraObject(ObjectType ObjectType) :Object<LeechProtectionRemovalHelpXtraObject>("LeechProtectionRemovalHelp") {
	_objType = ObjectType;
}

bool LeechProtectionRemovalHelpXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum LeechProtectionRemovalHelpXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(LeechProtectionRemovalHelpXtra::xlibName);
	warning("LeechProtectionRemovalHelpXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void LeechProtectionRemovalHelpXtra::open(ObjectType type, const Common::Path &path) {
	LeechProtectionRemovalHelpXtraObject::initMethods(xlibMethods);
	LeechProtectionRemovalHelpXtraObject *xobj = new LeechProtectionRemovalHelpXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void LeechProtectionRemovalHelpXtra::close(ObjectType type) {
	LeechProtectionRemovalHelpXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();
}

void LeechProtectionRemovalHelpXtra::m_new(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(g_lingo->_state->me);
}

XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setTheMoviePath, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setTheMovieName, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setTheEnvironment_shockMachine, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setTheEnvironment_shockMachineVersion, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setThePlatform, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setTheRunMode, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setTheEnvironment_productBuildVersion, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setTheProductVersion, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setTheEnvironment_osVersion, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setTheMachineType, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_setExternalParam, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_forceTheExitLock, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_forceTheSafePlayer, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_disableGoToNetMovie, 0)
XOBJSTUB(LeechProtectionRemovalHelpXtra::m_disableGoToNetPage, 0)
// There is no list of graphics cards on which Shockwave 3D refuses to use the hardware
void LeechProtectionRemovalHelpXtra::m_bugfixShockwave3DBadDriverList(int nargs) {
	g_lingo->pushVoid();
}

} // End of namespace Director
