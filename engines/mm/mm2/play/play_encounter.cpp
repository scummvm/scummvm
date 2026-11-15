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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "mm/mm2/play/play_services.h"

namespace MM {
namespace MM2 {

bool MM2Engine::beginEncounter() {
	KeybindingModeScope keybindingMode(KBMODE_ENCOUNTER);
	Common::Array<byte> &encounterMonsters = _encounterMonsters;
	byte &encounterDisplayMode = _encounterDisplayMode;
	ScriptServices &scriptServices = *_scriptServices;
	_activeDisplayPage = 0;
	scriptServices.drawCenteredMessage("Encounter!");
	playPlaySoundEffect(2);
	Common::copy(_playResidentState.begin() + 0x416, _playResidentState.begin() + 0x426,
		_playResidentState.begin() + 0x5976);
	WRITE_LE_UINT16(&_playResidentState[0x5974], READ_LE_UINT16(&_playResidentState[0x426]));
	if (!Formats::WorldData::clearPendingTreasure(_playResidentState.data(), _playResidentState.size()))
		return false;
	applyResidentTable("combat_tables");
	if (!Formats::setupEncounterState(_playResidentState.data(), _playResidentState.size(), encounterDisplayMode) ||
			!Formats::WorldData::loadMonsterRecords(encounterMonsters) ||
			!Formats::prepareCombatEncounter(_playResidentState.data(), _playResidentState.size(),
				encounterMonsters.data(), encounterMonsters.size(), encounterDisplayMode))
		return false;
	byte thievery;
	if (!Formats::getAveragePartyThievery(_playResidentState.data(), _playResidentState.size(), thievery))
		return false;
	_playResidentState[0x549e] = thievery;
	const uint monsterId = _playResidentState[0x9680];
	if (!Formats::decodeEncounterMonster(encounterMonsters.data() + monsterId * 26, 26,
			_playResidentState.data(), _playResidentState.size()))
		return false;
	const byte picture = _playResidentState[0x9e2b];
	if (picture != _playResidentState[0x9f84]) {
		scriptServices.resetViewport();
		if (!prepareMonsterAnimation(picture))
			return false;
	}
	const byte count = _playResidentState[0x508];
	const byte visible = MIN<byte>(count, 10);
	const uint bottom = 2 + visible + (count > 10 ? 3 : 0);
	const byte border = _playResidentState[0x345];
	const byte color = _playResidentState[0x346];
	clearMenu2Cells(0x16, 1, 0x26, bottom);
	drawText(0x16, 1, glyphString(0x10), border, false);
	drawText(0x26, 1, glyphString(0x11), border, false);
	drawText(0x16, bottom, glyphString(0x12), border, false);
	drawText(0x26, bottom, glyphString(0x13), border, false);
	for (uint column = 0x17; column < 0x26; ++column) {
		drawText(column, 1, glyphString(0x0e), border, false);
		drawText(column, bottom, glyphString(0x0f), border, false);
	}
	for (uint row = 2; row < bottom; ++row) {
		drawText(0x16, row, glyphString(0x14), border, false);
		drawText(0x26, row, glyphString(0x15), border, false);
	}
	auto drawMonsterName = [&](uint index, uint row, bool plural) {
		const uint id = _playResidentState[0x9680 + index];
		if (!Formats::decodeEncounterMonster(encounterMonsters.data() + id * 26, 26,
				_playResidentState.data(), _playResidentState.size()))
			return false;
		const byte *name = _playResidentState.data() + 0x9e0e;
		uint length = 0;
		while (length < 16 && name[length]) ++length;
		if (length == 16) --length;
		while (length > 1 && name[length - 1] == ' ') --length;
		Common::String text;
		for (uint i = 0; i < length; ++i) text += char(name[i]);
		if (plural) {
			if (!length) return false;
			const byte last = name[length - 1];
			if (last != 's' && last != 'S') text += 's';
		}
		drawText(0x17, row, text, color, false);
		return true;
	};
	for (uint i = 0; i < visible; ++i)
		if (!drawMonsterName(i, i + 2, false)) return false;
	if (count > 10) {
		drawText(0x1a, 13, Common::String::format("+%u more", count - 10), color, false);
		if (!drawMonsterName(10, 14, count != 11)) return false;
	}
	_playResidentState[0x50ff] = 0xfd;
	g_engine->updateScreen();
	if (!Formats::calculateCombatSurprise(_playResidentState.data(), _playResidentState.size()))
		return false;
	if (_playResidentState[0x415]) {
		if (_playResidentState[0x415] == 2)
			scriptServices.drawCenteredMessage("You surprised the monsters!");
		else if (_playResidentState[0x415] == 3)
			scriptServices.drawCenteredMessage("The monsters surprised you!");
		uint16 key = 0;
		do {
			if (!scriptServices.animateMonsterInput(key)) return false;
		} while (!key);
	}
	if (!Formats::decodeEncounterMonster(encounterMonsters.data() + monsterId * 26, 26,
			_playResidentState.data(), _playResidentState.size()))
		return false;
	if (_playResidentState[0x415] == 3)
		return startCombatRound() && finishEncounter();
	const byte bribeThreshold = _playResidentState[0x5997];
	for (;;) {
		scriptServices.drawCenteredMessage("Options: A-Attack B-Bribe H-Hide R-Run");
		uint16 key = 0;
		if (!scriptServices.animateMonsterInput(key)) return false;
		if (_playResidentState[uint16(0x482b + key)] & 2) key -= 0x20;
		Formats::ResidentRandom rng(READ_LE_UINT16(&_playResidentState[0x4a14]));
		uint16 roll;
		const bool validRoll = rng.range(1, 100, roll);
		WRITE_LE_UINT16(&_playResidentState[0x4a14], rng.seed());
		if (!validRoll) return false;
		if (key == 'S') key = 'X';
		if (key == 'B') {
			drawText(11, 23, "('ESC' to go back)", scriptServices.textColor, false);
			scriptServices.drawCenteredMessage("Bribe with:  1-Food  2-Gold  3-Gems");
			do {
				if (!scriptServices.animateMonsterInput(key)) return false;
			} while (key != 0x1b && key != '1' && key != '2' && key != '3');
			if (key != 0x1b) {
				scriptServices.drawCenteredMessage("How much? ");
				uint16 amount = 0;
				if (!scriptServices.readCenteredNumber(amount)) return false;
				scriptServices.drawPlayStatusSeparator();
				if (!Formats::WorldData::resolveBribe(_playResidentState.data(), _playResidentState.size(),
						amount, bribeThreshold, byte(roll), key)) return false;
				if (!amount) continue;
			} else {
				scriptServices.drawPlayStatusSeparator();
				continue;
			}
		}
		if (key == 'H') {
			if (byte(roll) < _playResidentState[0x549e]) {
				_playResidentState[0x509] = 1;
				key = 'S';
			} else {
				key = 'A';
			}
		}
		if (key == 'R') {
			if (_playResidentState[0x415] != 2) {
				const bool validRetreatRoll = rng.range(1, 100, roll);
				WRITE_LE_UINT16(&_playResidentState[0x4a14], rng.seed());
				if (!validRetreatRoll) return false;
				if (byte(roll) >= _playResidentState[0x5993]) key = 'A';
			}
			if (key == 'R') {
				if (!Formats::WorldData::applyPartyRetreat(_playResidentState.data(), _playResidentState.size()))
					return false;
				key = 'S';
			}
		}
		if (key == 'A') {
			return startCombatRound() && finishEncounter();
		}
		if (key == 'S') {
			scriptServices.drawCenteredMessage("Success!");
			waitPlayKeyboard(25);
			return !shouldQuit() && finishEncounter();
		}
	}
}

bool MM2Engine::drawTrapFrame(uint16 frame, uint16 x, uint16 y) {
	MonsterAnimationServices &monsterAnimationServices = *_monsterAnimationServices;
	return monsterAnimationServices.drawAnimationFrame(frame, x, y);
}

bool MM2Engine::animateMonsterInput(uint16 &key) {
	MonsterAnimationServices &monsterAnimationServices = *_monsterAnimationServices;
	if (_playResidentState[0x50ff] != 0xfd)
		return false;
	key = 0;
	return Formats::WorldData::processPlayAnimationStep(_playResidentState.data(),
		_playResidentState.size(), key, monsterAnimationServices);
}

void MM2Engine::freeMonsterFrames() {
	Formats::MonsterAnimationResource &scriptMonster = _playScriptMonster;
	scriptMonster = Formats::MonsterAnimationResource();
}

bool MM2Engine::prepareMonsterAnimation(byte image) {
	Formats::MonsterAnimationResource &scriptMonster = _playScriptMonster;
	ScriptServices &scriptServices = *_scriptServices;
	if (!image)
		return false;
	if (_playResidentState[0x39e])
		scriptServices.clearScreenRegion(8);
	_playResidentState[0x398] = 0;
	Common::File archive;
	if (!archive.open(getImageResourceName("monsters")) || archive.size() <= 0)
		return false;
	Common::Array<byte> data;
	data.resize(archive.size());
	if (archive.read(data.data(), data.size()) != data.size())
		return false;
	Common::Array<byte> background;
	background.resize(96 * 96);
	const bool captureScreen = _renderMode == Common::kRenderCGA || !_activeDisplayPage;
	Graphics::Surface *source = captureScreen ? g_engine->getScreen()->surfacePtr() : _playDisplayPage.surfacePtr();
	if (!source || source->format.bytesPerPixel != 1 || source->w < 160 || source->h < 128) {
		if (captureScreen && source)
			g_engine->getScreen()->markAllDirty();
		return false;
	}
	for (uint y = 0; y < 96; ++y)
		Common::copy((const byte *)source->getBasePtr(64, y + 32),
			(const byte *)source->getBasePtr(64, y + 32) + 96, background.data() + y * 96);
	if (captureScreen)
		g_engine->getScreen()->markAllDirty();
	const Formats::ImageFormat format = _renderMode == Common::kRenderCGA ?
		Formats::kImageFormatCGA4 : Formats::kImageFormatEGA16;
	if (!scriptMonster.prepare(data.data(), data.size(), image, format, background.data(), background.size()) ||
			!scriptMonster.applyResidentPreparation(_playResidentState.data(), _playResidentState.size()))
		return false;
	return true;
}

bool MM2Engine::finishEncounter() {
	Common::Array<byte> &encounterMonsters = _encounterMonsters;
	byte &encounterDisplayMode = _encounterDisplayMode;
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	_playResidentState[0x3ce] = encounterDisplayMode;
	encounterMonsters.clear();
	scriptServices.resetViewport();
	_playResidentState[0x9f84] = 0xff;
	if (!Formats::restoreCombatPartyState(_playResidentState.data(), _playResidentState.size())) return false;
	scriptServices.reloadMapResources();
	services.refreshMapBoundary();
	_activeDisplayPage = 1;
	clearMenu2Cells(0, 0, 39, 24);
	drawPlayScreenFrame(_renderMode == Common::kRenderCGA ? 2 : 4);
	drawPlayPartyList();
	drawPlayStatusBar();
	redrawPlayView();
	if (_playResidentState[0x3ce] == 1) drawOutdoorPanel();
	else drawPlayIndoorSidePanel();
	g_engine->getScreen()->copyRectToSurface((const byte *)_playDisplayPage.getPixels(), _playDisplayPage.pitch,
		0, 0, _playDisplayPage.w, _playDisplayPage.h);
	_activeDisplayPage = 0;
	g_engine->updateScreen();
	Common::fill(_playResidentState.begin() + 0x3e3, _playResidentState.begin() + 0x3e8, 0);
	return !shouldQuit();
}

} // namespace MM2
} // namespace MM
