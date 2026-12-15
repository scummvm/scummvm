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

#include "common/textconsole.h"

#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

// Stand-ins for functions of other code; each goes when the real one is ported

// the click offset of the attached grid
int g_clickOffsetY = 0;

// segmentsIntersect
bool segmentsIntersect(float x1, float y1, int z1, float x2, float y2, int z2, float x3, float y3, int z3, float x4, float y4) {
	warning("STUB/untested: segmentsIntersect");

	return false;
}

// the inventory pool with the recipes
int inventoryPool_getCount() {
	warning("STUB/untested: inventoryPool_getCount");

	return 0;
}

int inventoryPool_getItemId(int index) {
	return 0;
}

int inventoryPool_getRecipeCount(int index) {
	return 0;
}

int inventoryPool_getRecipeItemId(int index, int recipe) {
	return 0;
}

int inventoryPool_getRecipeFlags(int index, int recipe) {
	return 0;
}

void inventoryPool_setRecipeFlags(int index, int recipe, int flags) {
}

} // End of namespace Dobrynya

} // End of namespace NGI
