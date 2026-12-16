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

#include "ngi/ngi.h"
#include "ngi/aw/vladimir/framework.h"

// Stand-ins for what the Pechenegs call in the hero and the attacks; delete when ported

namespace NGI {

namespace Vladimir {

// CHKVHelperData_ctorCopy (402B70)
CSerializable *CHKVHelperData_clone(const CSerializable *data) {
	static bool warned = false;

	if (!warned) {
		warned = true;
		warning("STUB/untested: CHKVHelperData copy");
	}

	return new CSerializable();
}

// the jump offsets of CHKVHelperData: +24/+28 for the left, +32/+36 for the right
void CHKVHelperData_getJumpOffsets(const CSerializable *data, int right, int *x, int *y) {
	static bool warned = false;

	if (!warned) {
		warned = true;
		warning("STUB/untested: CHKVHelperData jump offsets");
	}

	*x = 0;
	*y = 0;
}

} // End of namespace Vladimir

} // End of namespace NGI
