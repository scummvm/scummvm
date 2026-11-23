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


#ifndef SNATCHER_SAVEFLAGS_H
#define SNATCHER_SAVEFLAGS_H

namespace Snatcher {

enum SaveFlags : uint16 {
	kFlagNone				=	0,
	kFlagTempData			=	1 << 0,
	kFlagScriptedSave		=	1 << 1,
	kFlagNeedAnimExtData	=	1 << 2,
	kFlagNeedPaletteData	=	1 << 3
};

constexpr SaveFlags operator|(SaveFlags a, SaveFlags b) {
	return static_cast<SaveFlags>(static_cast<uint16>(a) | static_cast<uint16>(b));
}

} // End of namespace Snatcher

#endif // SNATCHER_SAVEFLAGS_H
