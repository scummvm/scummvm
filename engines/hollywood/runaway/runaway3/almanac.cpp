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

#include "common/events.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

uint RunawayEngine::almanacPage() const {
	if (_bank == 2 && _state.flags[kHospitalPhase])
		return 5;
	return _bank == 6 ? 8 : _bank == 7 ? 7 : _bank + 1;
}

uint RunawayEngine::almanacEntries(uint page) const {
	// Each bit unlocks one of the twelve narrated panels on this page.
	const byte *flags = _state.flags;
	if (_bank == 1) {
		if (page == 1)
			return 0xfff;
		if (page != 2)
			return 0;
		return 1 | (flags[kVisitedBasement] << 1) | ((flags[kTriedLatticeKey] != 0) << 2) |
			(flags[kVisitedWorkshop] << 3) | (flags[kGotManual] << 4) | (flags[kAgathaOutside] << 5) |
			(flags[kLuanneLeft] << 6) | (flags[kAtlasPropped] << 7) | (flags[kFiledStone] << 8) |
			((flags[kRiggedStone] && flags[kRiggedAngel]) << 9) | (flags[kAngelFell] << 10);
	}
	if (_bank == 2) {
		if (page == 0)
			return 0xf87;
		if (flags[kHospitalPhase]) {
			if (page < 5)
				return 0xfff;
			if (page != 5)
				return 0;
			return 1 | ((flags[kFoundTreatment] != 0) << 1) | ((flags[kPoolDrawer] == 2) << 2) |
				(flags[kCutNail] << 3) | ((flags[kBowlState] == 2) << 4) | (flags[kCopiedTattoo] << 5) |
				(flags[kOpenedHatch] << 6) | ((flags[kVacuumState] == 2) << 7) | (flags[kBentBars] << 8) |
				(flags[kRiggedCable] << 9) | (flags[kKnowsPill] << 10);
		}
		if (page < 3)
			return 0xfff;
		if (page != 3)
			return 0;
		return 1 | ((flags[kAskedGabboHatch] || flags[kTriedHatch]) << 1) | ((hasItem(kBox) || flags[kCasinoUnlocked]) << 2) |
			((flags[kBoardState] && hasTakenMarker()) << 3) |
			(flags[kGaveMint] << 4) | ((flags[kBoardState] == 3) << 5) | ((flags[kOfferedBraces] != 0) << 6) |
			(flags[kCasinoUnlocked] << 7) | ((flags[kCasinoHatch] != 0) << 8) | ((flags[kChuckState] != 0) << 9) |
			((flags[kChuckState] == 2) << 10);
	}
	if (_bank == 3) {
		if (page == 0)
			return 0xf87;
		if (page < 4)
			return 0xfff;
		if (page != 4)
			return 0;
		return 3 | ((flags[kAskedForKeys] != 0) << 2) |
			(flags[kTakenCabinKeys] << 3) | (flags[kTakenEnvelope] << 4) |
			(flags[kBennettAway] << 5) | (flags[kGabboAtBridge] << 6) |
			(flags[kLitWell] << 7) | (flags[kRetrievedBoot] << 8) | (flags[kLaptopConnected] << 9) |
			(flags[kReadGloves] << 10);
	}
	if (flags[kChapter6Phase]) {
		if (page == 7) {
			if (_state.room == kIroningRoom)
				return 0x1ff | (flags[kPiercedCans] << 9) | (hasItem(kCommunicator) << 10);
			return flags[kChapter6Phase] == 1 ? 0x3f : 0xfff;
		}
		if (page != 8)
			return 0xfff;
		const uint entries = 3 | (flags[kTakenCase] << 2) | (flags[kStruckSign] << 3);
		if (_state.room == kIroningRoom || flags[kChapter6Phase] == 1)
			return entries;
		return entries | 0x30 | (flags[kIronedSuit] << 6) | (flags[kLaundryUnlocked] << 7) |
			(flags[kGotScript] << 8) | ((flags[kPaintedCase] && flags[kCaseContents] == 3) << 9) |
			((flags[kChapter6Phase] == 3) << 10);
	}
	switch (page) {
	case 0:
		// The prologue fills in as Brian recovers his memories.
		return _state.room == kIroningRoom ? 0xfff : _bank == 5 ? 0xfbf : 0xf87;
	case 6:
		if (_state.room == kIroningRoom)
			return 0xfff;
		if (_bank != 5)
			return 0;
		return ((1 << (5 + flags[kCoconutState])) - 1) | (flags[kGaveCoconut] << 8) |
			(flags[kGrenadeUSB] << 9) | (flags[kEvidence] << 10);
	case 7:
		if (_state.room != kIroningRoom)
			return 0;
		return 7 | (flags[kWindowOpen] << 3) | (flags[kMarkedScarf] << 4) | (flags[kFullBucket] << 5);
	case 8:
		return 1;
	default:
		return 0xfff;
	}
}

void RunawayEngine::showAlmanac() {
	// The last three pages tell the same chapter from different viewpoints.
	struct Page {
		byte background, pictures;
		uint32 speech;
	};
	static const Page pages[] = {
		{40, 54, 90050000}, {41, 55, 90000000}, {42, 56, 90100000},
		{43, 57, 90200000}, {44, 58, 90300000}, {45, 59, 90450000},
		{48, 60, 90600000}, {47, 62, 90500000}, {46, 61, 90400000}
	};
	static const uint32 kChapter3Epilogue = 90390000;
	static const Common::Point positions[] = {
		{263, 312}, {263, 451}, {463, 173}, {463, 312}, {463, 451}, {663, 173},
		{663, 312}, {863, 34}, {863, 173}, {863, 312}, {1063, 34}, {1063, 173}
	};
	Common::File file;
	Common::Array<byte> buttons, data;
	if (_demo) {
		// The demo's three panels and all its controls are a single still.
		if (!file.open("RESOURCE.000") || !readRunawayIndexedChunk(file, 24, 319, 40, data) ||
				!decodeRunawaySurface(data, kWidth, kHeight, _screen)) {
			fail("Cannot load the Runaway 3 demo almanac");
			return;
		}
		setCursorTile(0);
		CursorMan.showMouse(true);
		present(_screen);
		while (running() && !poll(false))
			_system->delayMillis(10);
		return;
	}

	RoomGraphic left, right, numbers, play, pictures;
	auto load = [&](uint chunk, RoomGraphic &graphic) {
		return readRunawayIndexedChunk(file, 24, 319, chunk, data) && graphic.loadPackedAnimation(Common::move(data), true);
	};
	if (!file.open("RESOURCE.000") || !loadInterfaceMask(file, 64, 1, buttons) ||
			!load(51, left) || !load(52, right) || !load(53, numbers) || !load(63, play)) {
		fail("Cannot load the Runaway 3 almanac");
		return;
	}

	setCursorTile(0);
	CursorMan.showMouse(true);
	Graphics::ManagedSurface background;
	uint page = almanacPage();
	uint loaded = ARRAYSIZE(pages);
	uint panel = 0;
	int voice = -1;
	uint32 start = 0;
	bool playAll = false;
	while (running()) {
		const Page &p = pages[page];
		const uint entries = almanacEntries(page);
		if (page != loaded) {
			// The last chapter replaces both protagonists' page backgrounds.
			const uint chunk = _state.flags[kChapter6Phase] && page >= 7 ? p.background + 3 : p.background;
			if (!readRunawayIndexedChunk(file, 24, 319, chunk, data) ||
					!decodeRunawaySurface(data, kWidth, kHeight, background) || !load(p.pictures, pictures)) {
				fail("Cannot load a Runaway 3 almanac page");
				break;
			}
			loaded = page;
		}
		auto button = [&](Common::Point pos) -> byte {
			return _screen.getBounds().contains(pos) ? buttons[pos.y * kWidth + pos.x] : 0;
		};
		Common::Event event;
		byte hit = 0;
		bool close = false;
		while (_eventMan->pollEvent(event)) {
			if (event.type == Common::EVENT_MOUSEMOVE)
				_mouse = event.mouse;
			if (event.type == Common::EVENT_RBUTTONDOWN ||
					(event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START &&
					 (event.customType == kCancelAction || event.customType == kShowAlmanac))) {
				close = true;
				break;
			}
			if (event.type == Common::EVENT_LBUTTONDOWN) {
				_mouse = event.mouse;
				hit = button(_mouse);
				close = _mouse.y < 24 && !hit;
				break;
			}
		}
		if (close || !running())
			break;
		if ((hit == 14 && page > 0) || (hit == 15 && page + 1 < ARRAYSIZE(pages))) {
			_audio.stopSpeech();
			_subtitle.clear();
			voice = -1;
			panel = 0;
			playAll = false;
			page = hit == 14 ? page - 1 : page + 1;
			continue;
		}
		if (voice < 0 && hit) {
			playAll = hit == 13;
			if (hit <= 12 && (entries & (1 << (hit - 1))))
				panel = hit;
		}

		if (voice >= 0 && _system->getMillis() - start >= _audio.lineDuration()) {
			int next = voice + 1;
			const uint32 line = _audio.lineId(voice) / 10;
			if (_audio.lineId(next) / 10 != line) {
				// The last panel of chapter 3 ends with a separate recording.
				next = -1;
				if (page == 4 && panel == 12 && line != kChapter3Epilogue / 10)
					next = _audio.findLine(kChapter3Epilogue);
			}
			if (next >= 0 && _audio.playLine(next, _subtitle)) {
				voice = next;
				start = _system->getMillis();
			} else {
				voice = -1;
				_subtitle.clear();
				panel = playAll ? panel + 1 : 0;
			}
		}
		if (voice < 0 && playAll) {
			if (!panel)
				panel = 1;
			while (panel <= 12 && !(entries & (1 << (panel - 1))))
				++panel;
			if (panel > 12) {
				panel = 0;
				playAll = false;
			}
		}
		if (panel && voice < 0) {
			voice = _audio.findLine(p.speech + panel * 1000);
			if (voice < 0 || !_audio.playLine(voice, _subtitle)) {
				panel = 0;
				playAll = false;
				voice = -1;
			}
			start = _system->getMillis();
		}
		const byte hover = button(_mouse);
		_screen.blitFrom(background);
		left.draw(_screen, Common::Point(), page ? hover == 14 : 2);
		right.draw(_screen, Common::Point(), page + 1 < ARRAYSIZE(pages) ? hover == 15 : 2);
		play.draw(_screen, Common::Point(), hover == 13);
		for (uint i = 0; i < ARRAYSIZE(positions); ++i) {
			if (entries & (1 << i)) {
				pictures.draw(_screen, positions[i], i);
				if ((voice < 0 ? hover : panel) != i + 1)
					numbers.draw(_screen, positions[i], i);
			}
		}
		if (voice >= 0) {
			if (!_subtitle.empty())
				drawSubtitle();
		} else if (hover == 13 || (hover && hover <= 12 && (entries & (1 << (hover - 1))))) {
			drawCommand(_strings.caption(7, 0, hover == 13 ? 160 : 159));
		}
		present(_screen);
		_system->delayMillis(10);
	}
	_audio.stopSpeech();
	_subtitle.clear();
}

} // End of namespace Runaway3
} // End of namespace Hollywood
