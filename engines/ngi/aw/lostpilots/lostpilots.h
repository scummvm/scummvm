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

#ifndef NGI_LOSTPILOTS_LOSTPILOTS_H
#define NGI_LOSTPILOTS_LOSTPILOTS_H

namespace NGI {

namespace Lostpilots {

// Constants of lostpilots.exe that more than one file uses
const int kScreenWidth = 800;
const int kScreenHeight = 600;
const int kFps = 24;                   // nFps of lostpilots.axml
const double kPixelsPerMeter = 70.0;   // the scale of the physics world
const double kGravity = 9.81;          // y of the first world (Scene_ctor, 44B080)

// The Windows RECT and POINT (Common::Rect asserts on a negative size, the original does not)
struct WinPoint {
	int x;
	int y;
};

struct WinRect {
	int left;
	int top;
	int right;
	int bottom;
};

// Declares getRuntimeClass of a class (registry.cpp), first line of every class body of classes.h
#define LP_RUNTIME_CLASS() \
public: \
	virtual const ClassInfo *getRuntimeClass() const;

} // End of namespace Lostpilots

} // End of namespace NGI

#endif
