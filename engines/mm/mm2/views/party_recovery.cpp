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

#include "common/endian.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/dialogs.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"

namespace MM {
namespace MM2 {
namespace Views {

bool PartyRecovery::died() {
	beginDialog();
	auto &state = g_engine->playResidentState();
	g_engine->getScreen()->selectPage(0);
	WRITE_LE_UINT16(&state[0x40e], READ_LE_UINT16(&state[0x40e]) + 1);
	g_engine->clearMenu2Cells(7, 6, 33, 17);
	const byte color = state[0x346];
	const byte border = color == 3 ? color : state[0x342];
	g_engine->drawText(7, 6, Gfx::glyphString(0x10), border, false);
	g_engine->drawText(33, 6, Gfx::glyphString(0x11), border, false);
	g_engine->drawText(7, 17, Gfx::glyphString(0x12), border, false);
	g_engine->drawText(33, 17, Gfx::glyphString(0x13), border, false);
	for (uint column = 8; column < 33; ++column) {
		g_engine->drawText(column, 6, Gfx::glyphString(0x0e), border, false);
		g_engine->drawText(column, 17, Gfx::glyphString(0x0f), border, false);
	}
	for (uint row = 7; row < 17; ++row) {
		g_engine->drawText(7, row, Gfx::glyphString(0x14), border, false);
		g_engine->drawText(33, row, Gfx::glyphString(0x15), border, false);
	}
	static const char *const lines[] = {
		"     Death Strikes!", "", "Unfortunately, you were", "not successful in your",
		"     last endeavor.", "", " To resume adventuring", "  at the inn in which",
		"    you last stayed", "      press ENTER"
	};
	for (uint row = 0; row < ARRAYSIZE(lines); ++row)
		if (!g_engine->drawPlayWrappedText(lines[row], 7, 6, 33, 17, 2, row + 1, 0, color, 0)) return false;
	g_engine->updateScreen();
	_phase = kDeath;
	return playSound(7, [this]() { return waitKey(); });
}

bool PartyRecovery::lost() {
	beginDialog();
	scripts().drawCenteredMessage("You're lost!");
	_phase = kLost;
	return waitKey();
}

bool PartyRecovery::handleInput(uint16 key) {
	auto &state = g_engine->playResidentState();
	if (_phase == kLost)
		return Game::finishLostParty(state.data(), state.size(), *g_engine->play()._playServices) && endDialog();
	if (_phase == kInn)
		return g_engine->play().finishInnSelection(g_engine->_views->_inn.selectedParty()) && endDialog();
	if (key != 13) return waitKey();
	if (!scripts().mixDosClock()) return false;
	state[0x392] = state[0x3d4];
	_phase = kInn;
	waitChild();
	return g_engine->play().openInnSelection(1);
}

} // namespace Views
} // namespace MM2
} // namespace MM
