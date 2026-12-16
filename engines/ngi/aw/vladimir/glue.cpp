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

#include "ngi/ngi.h"
#include "ngi/aw/vladimir/attacks.h"
#include "ngi/aw/vladimir/hero.h"
#include "ngi/aw/vladimir/framework.h"

// The calls of the hero and the Pechenegs into the attack descriptions and the helper data,
// and of the HUD into the hero

namespace NGI {

namespace Vladimir {

using Lostpilots::CHeroBase;

// CAttackDescription slot 6
int CAttackDescription_attack(CSerializable *description, int role, const WinPoint *pos, int phase) {
	WinPoint point = *pos;

	return static_cast<CAttackDescription *>(description)->attack(role, &point, phase);
}

// CAttackDescription slot 7
int CAttackDescription_getMoveId(CSerializable *description, int role) {
	return static_cast<CAttackDescription *>(description)->getMoveId(role);
}

// CAttackDescription slot 8
void CAttackDescription_debugDraw(CSerializable *description, void *screen, WinPoint *offset) {
	static_cast<CAttackDescription *>(description)->debugDraw(screen, offset);
}

// CHKVHelperData_ctorCopy (402B70)
CSerializable *CHKVHelperData_clone(const CSerializable *data) {
	return new CHKVHelperData(*static_cast<const CHKVHelperData *>(data));
}

// the jump offsets of CHKVHelperData: +24/+28 for the left, +32/+36 for the right
void CHKVHelperData_getJumpOffsets(const CSerializable *data, int right, int *x, int *y) {
	const CHKVHelperData *helper = static_cast<const CHKVHelperData *>(data);
	const WinPoint &point = right ? helper->_startJumpOffs2Right : helper->_startJumpOffs2Left;

	*x = point.x;
	*y = point.y;
}

// CHeroKnyazVladimir_drawHud (404FF0)
void CHeroKnyazVladimir_drawHud(CHeroBase *hero, void *screen) {
	static_cast<CHeroKnyazVladimir *>(hero)->drawHud(screen);
}

// CHeroKnyazVladimir_getBonusValue (4058B0)
int CHeroKnyazVladimir_getBonusValue(CHeroBase *hero, int idBonus) {
	return static_cast<CHeroKnyazVladimir *>(hero)->getBonusValue(idBonus);
}

// the lives of CHeroKnyazVladimir (+652)
int CHeroKnyazVladimir_getLives(CHeroBase *hero) {
	return static_cast<CHeroKnyazVladimir *>(hero)->_curNumLives;
}

// the most lives of CHeroKnyazVladimir (+656)
int CHeroKnyazVladimir_getMaxLives(CHeroBase *hero) {
	return static_cast<CHeroKnyazVladimir *>(hero)->_maxNumLives;
}

} // End of namespace Vladimir

} // End of namespace NGI
