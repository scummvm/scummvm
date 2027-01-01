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
#include "common/memstream.h"
#include "common/system.h"
#include "image/png.h"
#include "hollywood/runaway/navigation.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

static Common::Rect previewRect() {
	return Common::Rect(61, 115, 573, 403);
}

static Common::Rect panelRect() {
	return Common::Rect(594, 217, 1172, 555);
}

static Common::Rect yesButtonRect() {
	return Common::Rect(692, 294, 882, 483);
}

static Common::Rect noButtonRect() {
	return Common::Rect(886, 294, 1076, 483);
}

bool loadInterfaceMask(Common::File &file, uint chunk, uint map, Common::Array<byte> &buttons) {
	Common::Array<byte> data, maps;
	if (!readRunawayIndexedChunk(file, 24, 319, chunk, data) ||
			!decodeRunawayMask(data, 1280, 720, buttons) ||
			!readRunawayIndexedChunk(file, 24, 319, chunk + 1, maps) || maps.size() != 1536)
		return false;
	for (byte &button : buttons)
		button = maps[map * 256 + button];
	return true;
}

bool FateMenu::load(const Graphics::ManagedSurface &cursors, const RunawayFont &font) {
	if (!_cursor.empty())
		return true;

	Common::File file;
	Common::Array<byte> data;
	if (!file.open("RESOURCE.000") || !loadInterfaceMask(file, 11, 0, _buttons) ||
			!loadInterfaceBitmap(file, 14, 600, 100, _logo))
		return false;

	for (uint i = 0; i < ARRAYSIZE(_sprites); ++i) {
		if (!readRunawayIndexedChunk(file, 24, 319, 15 + i, data) ||
				!_sprites[i].loadPackedAnimation(Common::move(data), true))
			return false;
	}
	_captionFont = font;
	_cursor.copyFrom(cursors.getSubArea(Common::Rect(64, 64)));
	return true;
}

void FateMenu::captureThumbnail(const Graphics::ManagedSurface &screen) {
	_background.copyFrom(screen);
	_thumbnail.create(previewRect().width(), previewRect().height(), screen.format);
	_thumbnail.blitFrom(screen, screen.getBounds(), _thumbnail.getBounds());
	for (int y = 0; y < screen.h; ++y) {
		uint16 *row = (uint16 *)_background.getBasePtr(0, y);
		for (int x = 0; x < screen.w; ++x)
			row[x] = (row[x] >> 1) & 0x7bef;
	}
	_volume = false;
	_creditsStart = 0;
	_panelFrame = 0;
	_gameAudio.playMenuSample(0, Audio::Mixer::kSFXSoundType, _preview, 190);
}

Common::U32String FateMenu::text(RunawayStrings::TextId id) const {
	switch (id) {
	case RunawayStrings::kLoad: return _labels.label(27);
	case RunawayStrings::kSave: return _labels.label(67);
	case RunawayStrings::kNewSave: return _labels.label(30);
	case RunawayStrings::kDeleteKey:
	case RunawayStrings::kQuitKey: {
		// The English labels share an initial (Erase and Exit), so use their
		// explicit shortcuts. The Spanish records only contain the labels.
		const uint label = id == RunawayStrings::kDeleteKey ? 33 : 36;
		const Common::U32String key = _labels.label(label + 1);
		return key.empty() ? _labels.label(label) : key;
	}
	case RunawayStrings::kPlay: return _labels.label(39);
	case RunawayStrings::kYes: return _labels.label(42);
	case RunawayStrings::kNo: return _labels.label(43);
	case RunawayStrings::kEnterSaveName: return _labels.label(47);
	case RunawayStrings::kNoSaves: return _labels.label(53);
	case RunawayStrings::kNoFreeSlots: return _labels.label(70);
	case RunawayStrings::kGameSaved: return Common::U32String();
	default: return RunawayMenu::text(id);
	}
}

RunawayMenu::Control FateMenu::controlAt(Common::Point mouse) const {
	if (!_background.getBounds().contains(mouse))
		return kNoControl;
	if (_confirmation != kNoConfirmation || _page == kName) {
		if (yesButtonRect().contains(mouse))
			return _page == kName ? kAcceptName : kYes;
		return noButtonRect().contains(mouse) ? kNo : kNoControl;
	}
	if (_page == kSaves) {
		if (saveArrowRect(true).contains(mouse) && _firstSave > 0)
			return kPrevious;
		if (saveArrowRect(false).contains(mouse) && _firstSave < lastSavePage())
			return kNext;
	}
	if (_page == kCredits && panelRect().contains(mouse))
		return kNoControl;
	if (_volume && panelRect().contains(mouse))
		return kVolume;
	switch (_buttons[mouse.y * _background.w + mouse.x]) {
	case 1: return _canSave ? kSave : kNoControl;
	case 2: return _canLoad ? kLoad : kNoControl;
	case 3: return _canSave ? kDelete : kNoControl;
	case 4: return kExit;
	case 5: return _settings.subtitles ? kSubtitlesOff : kSubtitlesOn;
	case 6: return kVolume;
	case 7: return kShowCredits;
	default: return kPlay;
	}
}

Common::U32String FateMenu::caption() const {
	if (!_notice.empty())
		return _notice;
	const Control control = controlAt(_mouse);
	if (_page == kName)
		return _labels.label(47) + Common::U32String(" ") + _name + Common::U32String((_now / 400) % 2 ? "_" : "");
	if (_confirmation != kNoConfirmation) {
		if (control == kYes || control == kNo) {
			if (_confirmation == kConfirmExit)
				return _labels.label(control == kYes ? 42 : 43);
			if (_confirmation == kConfirmDelete)
				return _labels.label(control == kYes ? 45 : 46);
			return _labels.label(control == kYes ? 30 : 127);
		}
		return _labels.label(44);
	}
	if (_page == kSaves) {
		if (_focusedSave >= 0 && _focusedSave < (int)_saves.size())
			return Common::U32String(_saves[_focusedSave].getDescription(), Common::kUtf8);
		if (panelRect().contains(_mouse) && _browseMode != kBrowseSave)
			return _labels.label(_browseMode == kBrowseLoad ? 48 : 49);
	}
	if (_dragging == kVolume)
		return Common::U32String::format("%u%%", (uint)_settings.volume * 100 / 256);
	switch (control) {
	case kSave: return _labels.label(67);
	case kLoad: return _labels.label(66);
	case kDelete: return _labels.label(68);
	case kExit: return _labels.label(69);
	case kSubtitlesOn: return _labels.label(64);
	case kSubtitlesOff: return _labels.label(65);
	case kVolume: return _labels.label(_volume ? 79 : 71);
	case kShowCredits: return _labels.label(73);
	case kPlay: return _labels.label(127);
	default: return Common::U32String();
	}
}

bool FateMenu::startCredits() {
	if (_roll.empty()) {
		Common::File file;
		Common::Array<byte> data;
		if (!file.open("RESOURCE.000") || !readRunawayIndexedChunk(file, 24, 319, 31, data))
			return false;
		Common::MemoryReadStream stream(data.data(), data.size());
		Image::PNGDecoder png;
		if (!png.loadStream(stream) || !png.getSurface() || png.getSurface()->w != 500 || png.getSurface()->h < panelRect().height())
			return false;
		_roll.copyFrom(*png.getSurface());
	}
	_page = kCredits;
	_creditsStart = _now;
	_playing = true;
	_gameAudio.playMenuSample(18, Audio::Mixer::kMusicSoundType, _preview, 190);
	return true;
}

RunawayMenu::Command FateMenu::click(bool right) {
	const Control control = controlAt(_mouse);
	if (!right && _confirmation == kNoConfirmation && _page != kName) {
		_notice.clear();
		if (_page == kCredits && (panelRect().contains(_mouse) || saveArrowRect(true).contains(_mouse))) {
			_playing = !_playing;
			_preview.pause(!_playing);
			return kNone;
		}
		if (_page == kCredits) {
			_preview.stop();
			if (control == kPlay)
				return cancel();
			cancel();
		}
		if (control == kShowCredits) {
			_volume = false;
			if (!startCredits())
				_notice = text(RunawayStrings::kCreditsFailed);
			return kNone;
		}
		if (control == kVolume) {
			if (_volume && panelRect().contains(_mouse)) {
				_dragging = kVolume;
				_dragX = _mouse.x;
				_dragValue = _settings.volume;
			} else {
				_page = kOptions;
				_volume = !_volume;
			}
			return kNone;
		}
	}
	if (_volume && (right || control == kPlay)) {
		_volume = false;
		return kNone;
	}
	_volume = false;
	return RunawayMenu::click(right);
}

void FateMenu::tick(uint32 now) {
	const bool expanded = _page != kOptions || _volume || _confirmation != kNoConfirmation;
	const int steps = MIN<uint>(12, now / 20 - _now / 20);
	_panelFrame = CLIP(_panelFrame + (expanded ? steps : -steps), 0, 12);
	if (_page != kCredits && _creditsStart) {
		_preview.stop();
		_creditsStart = 0;
	}
	if (_page == kCredits) {
		if (!_playing)
			_creditsStart += now - _now;
		if ((now - _creditsStart) / 30 >= (uint)(_roll.h - panelRect().height()))
			cancel();
	}
	_now = now;
}

Common::Rect FateMenu::saveRect(uint index) const {
	const int left = 594 + index % 3 * 198;
	const int top = 217 + index / 3 * 118;
	return Common::Rect(left, top, left + 182, top + 102);
}

Common::Rect FateMenu::saveArrowRect(bool previous) const {
	const int top = previous ? 209 : 255;
	return Common::Rect(1201, top, 1249, top + 47);
}

void FateMenu::drawSaveArrow(Graphics::ManagedSurface &screen, bool previous) {
	const Control control = controlAt(_mouse);
	const uint frame = control == kPrevious ? 1 : control == kNext ? 2 : 0;
	_sprites[13].draw(screen, Common::Point(), frame);
}

void FateMenu::drawSaveNumber(Graphics::ManagedSurface &screen, const Common::Rect &rect, uint number, bool selected) {
	if (selected)
		screen.frameRect(rect, RunawayFont::getColor(33));
}

void FateMenu::drawPanel(Graphics::ManagedSurface &screen) {
	const Control control = controlAt(_mouse);
	if (_confirmation != kNoConfirmation || _page == kName) {
		_sprites[6].draw(screen, Common::Point(), control == kYes || control == kAcceptName);
		_sprites[7].draw(screen, Common::Point(), control == kNo);
	} else if (_page == kSaves) {
		drawSaveGrid(screen);
	} else if (_page == kCredits) {
		const int y = (_now - _creditsStart) / 30;
		screen.blitFrom(_roll, Common::Rect(0, y, _roll.w, y + panelRect().height()), Common::Point(633, panelRect().top));
		_sprites[_playing ? 15 : 14].draw(screen, Common::Point(), panelRect().contains(_mouse));
	} else if (_volume) {
		_sprites[8].draw(screen, Common::Point(), control == kVolume);
		_sprites[9].draw(screen, Common::Point(), _settings.volume * 100 / 256);
	}
}

void FateMenu::draw(Graphics::ManagedSurface &screen) {
	screen.blitFrom(_background);
	const int y = 326 - _panelFrame * 233 / 12;
	const Graphics::Surface *preview = _thumbnail.surfacePtr();
	if (_page == kSaves && _focusedSave >= 0 && _focusedSave < (int)_saves.size() && _saves[_focusedSave].getThumbnail())
		preview = _saves[_focusedSave].getThumbnail();
	screen.blitFrom(*preview, preview->getRect(), previewRect());
	_sprites[5].draw(screen, Common::Point(), _panelFrame);
	const Control buttons[] = {kExit, _settings.subtitles ? kSubtitlesOff : kSubtitlesOn, kVolume, kShowCredits, kSave, kLoad, kDelete};
	const byte frames[] = {0, (byte)(_settings.subtitles ? 1 : 2), 3, 4, 10, 11, 12};
	for (uint i = 0; i < ARRAYSIZE(buttons); ++i) {
		const bool enabled = i < 4 || (i == 5 ? _canLoad : _canSave);
		_sprites[frames[i]].draw(screen, Common::Point(), enabled ? (controlAt(_mouse) == buttons[i]) : 2);
	}
	screen.transBlitFrom(_logo, Common::Point(596, y));
	if (_demo)
		_captionFont.drawString(screen.surfacePtr(), _labels.label(191), 1008, y + 31, 180, RunawayFont::getColor(33), Graphics::kTextAlignCenter);
	if (_panelFrame == 12)
		drawPanel(screen);
	_captionFont.drawString(screen.surfacePtr(), caption(), 20, 650, 1240, 0xffff, Graphics::kTextAlignCenter);
}

void RunawayEngine::showMenu() {
	if (!_menu.load(_cursors, _font)) {
		fail("Cannot load the Runaway 3 menu");
		return;
	}
	_loadedGame = false;
	drawRoom();
	pauseMenu(_menu, _screen);
	_menu.stopPreview();
	_time = _system->getMillis();
	_mouse = _eventMan->getMousePos();
	_loadedGame = false;
	resetScroll();
	_toolbarTime = 0;
	_spot = 0;
	_cursor = -1;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
