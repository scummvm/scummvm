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

#include "graphics/cursorman.h"

#include "blueice/blueice.h"

namespace BlueIce {

// Original ptr_selectCurrent: the pointer sprite is frame _curPointer of ptrs.img.
// The original draws it in software (ptr_draw / ptr_erase, colour 0 transparent, hotspot at the
// top left corner), the ScummVM cursor is used instead.
void BlueIceEngine::ptrSelectCurrent() {
	ptrShowFrame(_curPointer);
}

// The original sets g_ptrSprites to a frame of ptrs.img without changing g_curPointer
// (pointer animations, drag start). The frame stays until ptr_selectCurrent is called.
void BlueIceEngine::ptrShowFrame(int16 frame) {
	CursorMan.replaceCursor(_ptrsImg + frame * kPointerSize * kPointerSize, kPointerSize, kPointerSize, 0, 0, 0);
}

} // End of namespace BlueIce
