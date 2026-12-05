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

#ifndef NGI_VECTOR2_H
#define NGI_VECTOR2_H

namespace NGI {

/** Android: vector2, two floats (the points of a CRegion, the fly points) */
struct Vector2 {
	float x;
	float y;
};

/** Android: vector3 (a position with the depth) */
struct Vector3 {
	float x;
	float y;
	float z;
};

/** Android: vector4 (a rectangle: left, top, right, bottom) */
struct Vector4 {
	float x;
	float y;
	float z;
	float w;
};

} // End of namespace NGI

#endif // NGI_VECTOR2_H
