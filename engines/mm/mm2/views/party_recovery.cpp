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

#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/turn.h"
#include "mm/mm2/gfx/text.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/views/play/runtime_services.h"
#include "mm/mm2/views/play/script_services.h"
#include "mm/mm2/views/views.h"

namespace MM {
namespace MM2 {
namespace Views {

static const char *const kPartyDeathLines[] = {
	"     Death Strikes!", "", "Unfortunately, you were", "not successful in your",
	"     last endeavor.", "", " To resume adventuring", "  at the inn in which",
	"    you last stayed", "      press ENTER"
};

bool PartyRecovery::died() {
	_phase = kDeath;
	return beginDialog();
}

bool PartyRecovery::lost() {
	_phase = kLost;
	return beginDialog();
}

bool PartyRecovery::startDialog() {
	if (_phase == kLost) {
		present();
		return waitKey();
	}
	g_engine->getScreen()->selectPage(0);
	Game::recordPartyDeath(g_engine->playResidentState().data());
	present();
	return playSound(7, [this]() {
		return waitKey();
	});
}

void PartyRecovery::draw() {
	if (_phase == kInn)
		return;
	if (_phase == kLost) {
		scripts().drawCenteredMessage("You're lost!");
		return;
	}
	auto &state = g_engine->playResidentState();
	g_engine->getScreen()->clearMenu2Cells(7, 6, 33, 17);
	const byte color = state[Data::kNormalTextColor];
	const byte border = color == 3 ? color : state[Data::kBackgroundColor];
	g_engine->getScreen()->drawText(7, 6, Gfx::glyphString(Gfx::kBorderTopLeft), border, false);
	g_engine->getScreen()->drawText(33, 6, Gfx::glyphString(Gfx::kBorderTopRight), border, false);
	g_engine->getScreen()->drawText(7, 17, Gfx::glyphString(Gfx::kBorderBottomLeft), border, false);
	g_engine->getScreen()->drawText(33, 17, Gfx::glyphString(Gfx::kBorderBottomRight), border, false);
	for (uint column = 8; column < 33; ++column) {
		g_engine->getScreen()->drawText(column, 6, Gfx::glyphString(Gfx::kBorderTop), border, false);
		g_engine->getScreen()->drawText(column, 17, Gfx::glyphString(Gfx::kBorderBottom), border, false);
	}
	for (uint row = 7; row < 17; ++row) {
		g_engine->getScreen()->drawText(7, row, Gfx::glyphString(Gfx::kBorderLeft), border, false);
		g_engine->getScreen()->drawText(33, row, Gfx::glyphString(Gfx::kBorderRight), border, false);
	}
	for (uint row = 0; row < ARRAYSIZE(kPartyDeathLines); ++row) {
		if (!g_engine->getScreen()->drawPlayWrappedText(kPartyDeathLines[row], 7, 6, 33, 17, 2, row + 1, 0, color, 0))
			error("MM2: Could not draw party recovery message");
	}
	g_engine->updateScreen();
}

bool PartyRecovery::handleInput(uint16 key) {
	auto &state = g_engine->playResidentState();
	if (_phase == kLost)
		return Game::finishLostParty(state.data(), state.size(), *g_engine->playView()._playServices) && endDialog();
	if (_phase == kInn)
		return g_engine->playView().finishInnSelection(g_engine->_views->_inn.selectedParty()) && endDialog();
	if (key != 13)
		return waitKey();
	if (!scripts().mixDosClock())
		return false;
	Game::returnPartyToInn(state.data());
	_phase = kInn;
	waitChild();
	return g_engine->playView().openInnSelection(1);
}

} // namespace Views
} // namespace MM2
} // namespace MM
