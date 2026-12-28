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

#ifndef DIRECTOR_LINGO_XTRAS_L_LEECHPROTECTIONREMOVALHELP_H
#define DIRECTOR_LINGO_XTRAS_L_LEECHPROTECTIONREMOVALHELP_H

namespace Director {

class LeechProtectionRemovalHelpXtraObject : public Object<LeechProtectionRemovalHelpXtraObject> {
public:
	LeechProtectionRemovalHelpXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace LeechProtectionRemovalHelpXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_setTheMoviePath(int nargs);
void m_setTheMovieName(int nargs);
void m_setTheEnvironment_shockMachine(int nargs);
void m_setTheEnvironment_shockMachineVersion(int nargs);
void m_setThePlatform(int nargs);
void m_setTheRunMode(int nargs);
void m_setTheEnvironment_productBuildVersion(int nargs);
void m_setTheProductVersion(int nargs);
void m_setTheEnvironment_osVersion(int nargs);
void m_setTheMachineType(int nargs);
void m_setExternalParam(int nargs);
void m_forceTheExitLock(int nargs);
void m_forceTheSafePlayer(int nargs);
void m_disableGoToNetMovie(int nargs);
void m_disableGoToNetPage(int nargs);
void m_bugfixShockwave3DBadDriverList(int nargs);

} // End of namespace LeechProtectionRemovalHelpXtra

} // End of namespace Director

#endif
