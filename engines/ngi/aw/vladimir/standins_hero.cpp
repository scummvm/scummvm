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

// Stand-ins for the attacks and the HUD of the hero; delete one when the real one is ported

namespace NGI {

namespace Vladimir {

static void warnOnce(bool *warned, const char *what) {
	if (!*warned) {
		*warned = true;
		warning("STUB/untested: %s", what);
	}
}

// CAttackDescription slot 6 (24)
int CAttackDescription_attack(CSerializable *description, int role, const WinPoint *pos, int phase) {
	static bool warned = false;

	warnOnce(&warned, "CAttackDescription slot 6");

	return 0;
}

// CAttackDescription slot 7 (28)
int CAttackDescription_getMoveId(CSerializable *description, int role) {
	static bool warned = false;

	warnOnce(&warned, "CAttackDescription slot 7");

	return 0;
}

// CAttackDescription slot 8 (32)
void CAttackDescription_debugDraw(CSerializable *description, void *screen, WinPoint *offset) {
	static bool warned = false;

	warnOnce(&warned, "CAttackDescription slot 8");
}

// CAwInvBonus_isExpired (47B8D0)
bool CAwInvBonus_isExpired(CAwInvItem *bonus) {
	static bool warned = false;

	warnOnce(&warned, "CAwInvBonus_isExpired");

	return true;
}

// CAwInvBonus_decDelay (47B8A0)
void CAwInvBonus_decDelay(CAwInvItem *bonus, int ms) {
	static bool warned = false;

	warnOnce(&warned, "CAwInvBonus_decDelay");
}

// CAwInvBonus_addDelay (47B910)
void CAwInvBonus_addDelay(CAwInvItem *held, const CAwInvItem *bonus) {
	static bool warned = false;

	warnOnce(&warned, "CAwInvBonus_addDelay");
}

// CAwInvBonus_copyCtor (47B560)
CAwInvItem *CAwInvBonus_copy(const CAwInvItem *bonus) {
	static bool warned = false;

	warnOnce(&warned, "CAwInvBonus_copyCtor");

	return nullptr;
}

// CAwInvBonus_getCharges (47B640)
int CAwInvBonus_getCharges(CAwInvItem *bonus) {
	static bool warned = false;

	warnOnce(&warned, "CAwInvBonus_getCharges");

	return 0;
}

// CAwInvBonus slot 6 (24)
void CAwInvBonus_draw(CAwInvItem *bonus, void *screen, int x, int y) {
	static bool warned = false;

	warnOnce(&warned, "CAwInvBonus slot 6");
}

// CAwInvBonus slot 8 (32)
void CAwInvBonus_unload(CAwInvItem *bonus) {
	static bool warned = false;

	warnOnce(&warned, "CAwInvBonus slot 8");
}

} // End of namespace Vladimir

} // End of namespace NGI
