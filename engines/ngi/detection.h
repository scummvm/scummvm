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

#ifndef NGI_DETECTION_H
#define NGI_DETECTION_H

#include "engines/advancedDetector.h"

#define GAMEOPTION_WIDESCREEN GUIO_GAMEOPTIONS1

namespace NGI {

enum NGIGameId {
	GID_FULLPIPE = 1,
	GID_MDREAM,
	GID_PILOT7,
	GID_POPOVICH,
	GID_LOSTPILOTS,
	GID_DOBRYNYA,
	GID_LUNTIK,
	GID_VLADIMIR,
	GID_NEWROBINSON,
	GID_NEWBARMALEI,
	GID_BARMALEI2000,
	GID_HALGE,
	GID_ANIGAMES
};

/** Engine lines released in parallel: the YYYYMM version only orders builds within one. */
enum EngineLine {
	kLineClassic, // ngi32 and MFC, 1997 to 2011
	kLineD3D9,    // Direct3D 9, 2009 on
	kLineMobile   // iOS and Android Full Pipe, 2015 on
};

struct NGIGameDescription {
	AD_GAME_DESCRIPTION_HELPERS(desc);

	ADGameDescription desc;

	int gameId;
	uint32 gameVersion; // Engine revision (YYYYMM), or 0 when undated.
	EngineLine engineLine;
};

} // End of namespace NGI

#endif // NGI_DETECTION_H
