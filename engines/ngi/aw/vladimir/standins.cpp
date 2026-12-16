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

// Stand-ins for the repository and hero code; delete a function when the real one is ported

namespace NGI {

namespace Vladimir {

// CCounter_setProgress (478900)
void CCounter_setProgress(CAnimatedObject *counter, float progress) {
	static bool warned = false;

	if (!warned) {
		warned = true;
		warning("STUB/untested: CCounter_setProgress");
	}
}

// CAttackDescription slot 9 (36)
void CAttackDescription_vf9(CSerializable *description) {
	static bool warned = false;

	if (!warned) {
		warned = true;
		warning("STUB/untested: CAttackDescription slot 9");
	}
}

// CAttackDescription slot 10 (40)
void CAttackDescription_vf10(CSerializable *description) {
	static bool warned = false;

	if (!warned) {
		warned = true;
		warning("STUB/untested: CAttackDescription slot 10");
	}
}

} // End of namespace Vladimir

} // End of namespace NGI
