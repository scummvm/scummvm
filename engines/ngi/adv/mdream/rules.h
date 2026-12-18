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

#ifndef NGI_MDREAM_RULES_H
#define NGI_MDREAM_RULES_H

#include "ngi/ngi.h"

namespace NGI {

namespace Mdream {

/** The Czech build of 1999 plays by the rules of its exe, which differ in some places */
inline bool czechRules() {
	return g_ngi->_gameVersion >= 199907;
}

/** The exe of the 2004 re-release changed some rules of the exe of 1999 */
inline bool rules2004() {
	return g_ngi->_gameVersion >= 200404;
}

/** The 2004 build has no archives of scenes and waves, the exe reads the files of its folder */
inline bool looseTree() {
	return g_ngi->_gameVersion >= 200404;
}

} // End of namespace Mdream

} // End of namespace NGI

#endif
