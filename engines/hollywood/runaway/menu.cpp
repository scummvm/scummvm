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

#include "common/util.h"
#include "graphics/cursorman.h"
#include "gui/saveload.h"
#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/menu.h"

namespace Hollywood {

void RunawayMenu::drawShortcut(Graphics::ManagedSurface &screen, const RunawayFont &font, const Common::U32String &text,
		int x, int y, uint32 key) {
	if (!key)
		return;
	uint32 previous = 0;
	for (uint i = 0; i < text.size(); ++i) {
		x += font.getKerningOffset(previous, text[i]);
		if (text[i] == key) {
			font.drawChar(screen.surfacePtr(), text[i], x, y, kShortcut);
			return;
		}
		x += font.getCharWidth(text[i]);
		previous = text[i];
	}
}

void RunawayMenu::drawThumbnail(Graphics::ManagedSurface &screen, const Graphics::Surface &source, const Common::Rect &rect, bool dim) {
	if (!source.w || !source.h)
		return;
	for (int y = 0; y < rect.height(); ++y) {
		uint16 *out = (uint16 *)screen.getBasePtr(rect.left, rect.top + y);
		for (int x = 0; x < rect.width(); ++x) {
			byte r, g, b;
			source.format.colorToRGB(source.getPixel(x * source.w / rect.width(), y * source.h / rect.height()), r, g, b);
			out[x] = screen.format.RGBToColor(r, g, b);
			if (dim)
				out[x] = (out[x] >> 1) & 0x7bef;
		}
	}
}

bool RunawayMenu::Settings::operator==(const Settings &other) const {
	return music == other.music && subtitles == other.subtitles && antialias == other.antialias &&
		fastScrolling == other.fastScrolling && pointerSound == other.pointerSound && volume == other.volume;
}

RunawayMenu::~RunawayMenu() { close(); }

void RunawayMenu::open(const Graphics::ManagedSurface &screen, const Settings &settings, bool canSave, bool canLoad,
		byte chapters, bool inventoryOpen) {
	close();
	_chapterCount = chapters;
	_selectedChapter = -1;
	_inventoryOpen = inventoryOpen;
	_mouse = Common::Point(-1, -1);
	_settings = settings;
	_settings.volume = CLIP(_settings.volume, 0, 256);
	_canSave = canSave && !_chapterCount;
	_canLoad = canLoad;
	_page = _chapterCount ? kChapters : kOptions;
	_confirmation = kNoConfirmation;
	_notice.clear();
	_saves.clear();
	captureThumbnail(screen);
	CursorMan.pushCursor(_cursor.rawSurface(), _cursor.w / 2, _cursor.h / 2, _cursor.getPixel(0, 0));
	_cursorPushed = true;
	CursorMan.showMouse(true);
}

void RunawayMenu::setChapterCount(byte chapters) {
	if (_chapterCount != chapters) {
		_chapterCount = chapters;
		_selectedChapter = _chapterCount ? chapterAt(_mouse) : -1;
	}
}

void RunawayMenu::captureThumbnail(const Graphics::ManagedSurface &screen) {
	// Native 0x41fd50 averages 5x5 blocks of the room image.
	for (int y = 0; y < _thumbnail.h; ++y) {
		uint16 *dst = (uint16 *)_thumbnail.getBasePtr(0, y);
		for (int x = 0; x < _thumbnail.w; ++x) {
			uint r = 0, g = 0, b = 0;
			for (int row = 0; row < 5; ++row) {
				const uint16 *src = (const uint16 *)screen.getBasePtr(x * 5, kRunawayViewportTop + y * 5 + row);
				for (int column = 0; column < 5; ++column) {
					r += src[column] >> 11;
					g += (src[column] >> 5) & 63;
					b += src[column] & 31;
				}
			}
			dst[x] = ((r / 25) << 11) | ((g / 25) << 5) | (b / 25);
		}
	}
}

void RunawayMenu::close() {
	release();
	if (_cursorPushed) {
		CursorMan.popCursor();
		_cursorPushed = false;
	}
}

uint32 RunawayMenu::shortcut(Control control) const {
	RunawayStrings::TextId id;
	switch (control) {
	case kLoad: id = RunawayStrings::kLoad; break;
	case kSave: id = RunawayStrings::kSave; break;
	case kDelete: id = RunawayStrings::kDeleteKey; break;
	case kPlay: id = RunawayStrings::kPlay; break;
	case kExit: id = RunawayStrings::kQuitKey; break;
	default: return 0;
	}
	const Common::U32String label = text(id);
	return label.empty() ? 0 : label[0];
}

Common::U32String RunawayMenu::confirmation() const {
	Common::U32String prompt = text(RunawayStrings::kConfirmQuit);
	prompt += U" [ ";
	prompt += text(RunawayStrings::kYes);
	prompt += U" / ";
	prompt += text(RunawayStrings::kNo);
	prompt += U" ]";
	return prompt;
}

Common::Rect RunawayMenu::answerRect(bool yes) const {
	Common::U32String prefix = text(RunawayStrings::kConfirmQuit);
	prefix += U" [ ";
	if (!yes) {
		prefix += text(RunawayStrings::kYes);
		prefix += U" / ";
	}
	const int x = (1024 - _captionFont.getStringWidth(confirmation())) / 2 + _captionFont.getStringWidth(prefix);
	return Common::Rect(x, confirmationY(), x + _captionFont.getStringWidth(text(yes ? RunawayStrings::kYes : RunawayStrings::kNo)), confirmationY() + 28);
}

int RunawayMenu::lastSavePage() const {
	const int columns = saveColumns();
	return MAX(0, ((int)_saves.size() + columns - 1) / columns * columns - savePageSize());
}

int RunawayMenu::saveAt(Common::Point mouse) const {
	for (uint i = 0; i < (uint)savePageSize() && _firstSave + i < _saves.size(); ++i) {
		if (saveRect(i).contains(mouse))
			return _firstSave + i;
	}
	return -1;
}

RunawayMenu::Control RunawayMenu::controlAt(Common::Point mouse) const {
	if (_confirmation != kNoConfirmation) {
		if (answerRect(true).contains(mouse))
			return kYes;
		return answerRect(false).contains(mouse) ? kNo : kNoControl;
	}
	if (_page == kSaves) {
		if (saveArrowRect(true).contains(mouse) && _firstSave > 0)
			return kPrevious;
		if (saveArrowRect(false).contains(mouse) && _firstSave + savePageSize() < (int)_saves.size())
			return kNext;
		return kNoControl;
	}
	return kNoControl;
}

RunawayMenu::Command RunawayMenu::update(Common::Point mouse) {
	if (mouse != _mouse && _page == kSaves && _confirmation == kNoConfirmation)
		_focusedSave = saveAt(mouse);
	if (mouse != _mouse && _page == kChapters) {
		_selectedChapter = chapterAt(mouse);
	}
	_mouse = mouse;
	if (_dragging == kVolume)
		return adjustVolume(_dragValue + (mouse.x - _dragX) * 256 / volumeTravel() - _settings.volume);
	return kNone;
}

void RunawayMenu::release() {
	_dragging = kNoControl;
}

RunawayMenu::Command RunawayMenu::adjustVolume(int delta) {
	if (_confirmation != kNoConfirmation || _page != kOptions)
		return kNone;
	const int volume = CLIP(_settings.volume + delta, 0, 256);
	if (volume == _settings.volume)
		return kNone;
	_settings.volume = volume;
	return kSettingsChanged;
}

RunawayMenu::Command RunawayMenu::adjust(int delta) {
	if (_confirmation != kNoConfirmation)
		return kNone;
	if (_page == kSaves) {
		const int columns = saveColumns();
		_firstSave = CLIP(_firstSave + (delta > 0 ? -columns : columns), 0, lastSavePage());
		_focusedSave = saveAt(_mouse);
		return kNone;
	}
	if (_page != kOptions)
		return kNone;
	return adjustVolume(delta * 2);
}

void RunawayMenu::browse(Command mode, const SaveStateList &saves, int newSlot) {
	release();
	_page = kSaves;
	_browseMode = mode;
	_saves = saves;
	_newSlot = newSlot;
	_selectedSlot = -1;
	_firstSave = 0;
	_confirmation = kNoConfirmation;
	_notice.clear();
	if (mode == kBrowseSave && newSlot >= 0) {
		SaveStateDescriptor entry;
		entry.setSaveSlot(newSlot);
		entry.setDescription(text(RunawayStrings::kNewSave));
		_saves.push_back(entry);
		_firstSave = lastSavePage();
	}
	if (_saves.empty())
		_notice = text(RunawayStrings::kNoSaves);
	_focusedSave = mode == kBrowseSave && newSlot >= 0 ? (int)_saves.size() - 1 : saveAt(_mouse);
}

RunawayMenu::Command RunawayMenu::accept() {
	const Confirmation confirmation = _confirmation;
	_confirmation = kNoConfirmation;
	switch (confirmation) {
	case kConfirmExit: return kQuit;
	case kConfirmDelete: return kDeleteGame;
	case kConfirmOverwrite: _page = kName; return kNone;
	case kConfirmSettings: return kSaveSettings;
	case kConfirmDefaults:
		_settings = Settings();
		_notice = text(RunawayStrings::kDefaultsRestored);
		return kRestoreDefaults;
	default: return kNone;
	}
}

RunawayMenu::Command RunawayMenu::selectSave(int index) {
	if (index < 0 || index >= (int)_saves.size() || _saves[index].getLocked())
		return kNone;
	const SaveStateDescriptor &entry = _saves[index];
	_selectedSlot = entry.getSaveSlot();
	_focusedSave = index;
	_name = Common::U32String(entry.getDescription(), Common::kUtf8);
	if (_browseMode == kBrowseLoad)
		return kLoadGame;
	if (_browseMode == kBrowseDelete) {
		if (entry.getDeletableFlag())
			_confirmation = kConfirmDelete;
	} else if (_selectedSlot == _newSlot) {
		_name.clear();
		_page = kName;
	} else if (!entry.getWriteProtectedFlag()) {
		_confirmation = kConfirmOverwrite;
	}
	return kNone;
}

RunawayMenu::Command RunawayMenu::click(bool right) {
	if (right || _page == kCredits)
		return cancel();
	if (_dragging != kNoControl)
		return kNone;
	if (_page == kChapters) {
		if (controlAt(_mouse) == kPlay)
			return cancel();
		_selectedChapter = chapterAt(_mouse);
		return _selectedChapter >= 0 ? kStartChapter : kNone;
	}
	_notice.clear();
	if (_page == kSaves && _confirmation == kNoConfirmation && saveAt(_mouse) >= 0)
		return selectSave(saveAt(_mouse));
	return activate(controlAt(_mouse));
}

RunawayMenu::Command RunawayMenu::activate(Control control) {
	switch (control) {
	case kPlay: return cancel();
	case kOpenInventory: return kInventory;
	case kLoad: return kBrowseLoad;
	case kSave: return kBrowseSave;
	case kDelete: return kBrowseDelete;
	case kExit: _confirmation = kConfirmExit; break;
	case kStoreSettings: _confirmation = kConfirmSettings; break;
	case kDefaults: _confirmation = kConfirmDefaults; break;
	case kMusicOn: case kMusicOff: _settings.music = control == kMusicOn; return kSettingsChanged;
	case kAntialiasOn: case kAntialiasOff: _settings.antialias = control == kAntialiasOn; return kSettingsChanged;
	case kScrollFast: case kScrollSlow: _settings.fastScrolling = control == kScrollFast; return kSettingsChanged;
	case kPointerOn: case kPointerOff: _settings.pointerSound = control == kPointerOn; return kSettingsChanged;
	case kSubtitlesOn: case kSubtitlesOff: _settings.subtitles = control == kSubtitlesOn; return kSettingsChanged;
	case kPrevious: return adjust(1);
	case kNext: return adjust(-1);
	case kAcceptName:
		return kSaveGame;
	case kYes: return accept();
	case kNo: return cancel();
	default: break;
	}
	return kNone;
}

RunawayMenu::Command RunawayMenu::cancel() {
	const bool dragging = _dragging != kNoControl;
	release();
	if (dragging)
		return kNone;
	_notice.clear();
	if (_confirmation != kNoConfirmation) {
		_confirmation = kNoConfirmation;
		return kNone;
	}
	if (_page == kName) {
		_page = kSaves;
		return kNone;
	}
	if (_page == kChapters) {
		Graphics::ManagedSurface screen(kRunawayScreenWidth, kRunawayScreenHeight, kRunawayRGB565);
		drawChapters(screen);
		captureThumbnail(screen);
		_page = kOptions;
		return kNone;
	}
	if (_page != kOptions) {
		_page = kOptions;
		CursorMan.showMouse(true);
		return kNone;
	}
	if (_chapterCount) {
		_page = kChapters;
		_selectedChapter = chapterAt(_mouse);
		return kNone;
	}
	return kResume;
}

RunawayMenu::Command RunawayMenu::key(uint32 ascii) {
	if (_dragging != kNoControl)
		return kNone;
	if (_page == kName && _confirmation == kNoConfirmation) {
		if (ascii >= 32 && ascii != 127 && _name.size() < 60)
			_name += ascii;
		return kNone;
	}
	if (ascii >= 'a' && ascii <= 'z')
		ascii -= 'a' - 'A';
	if (_confirmation != kNoConfirmation) {
		if (ascii == text(RunawayStrings::kYes)[0])
			return accept();
		if (ascii == text(RunawayStrings::kNo)[0])
			return cancel();
	} else if (_page == kOptions) {
		if (ascii == 'I' && _canSave)
			return kInventory;
		if (ascii == shortcut(kPlay)) {
			return cancel();
		}
		if (ascii == shortcut(kExit))
			_confirmation = kConfirmExit;
		else if (ascii == shortcut(kLoad) && _canLoad)
			return kBrowseLoad;
		else if (ascii == shortcut(kSave) && _canSave)
			return kBrowseSave;
		else if (canDelete() && ascii == shortcut(kDelete))
			return kBrowseDelete;
	}
	return kNone;
}

RunawayMenu::Command RunawayMenu::key(const Common::KeyState &keyState) {
	if (keyState.keycode == Common::KEYCODE_ESCAPE || keyState.keycode == Common::KEYCODE_F5)
		return cancel();
	if (_dragging != kNoControl)
		return kNone;
	if (_page == kCredits)
		return (keyState.keycode == Common::KEYCODE_SPACE || keyState.keycode == Common::KEYCODE_RETURN ||
			keyState.keycode == Common::KEYCODE_KP_ENTER) ? cancel() : kNone;
	if (_page == kName && _confirmation == kNoConfirmation) {
		if (keyState.keycode == Common::KEYCODE_a && (keyState.flags & (Common::KBD_CTRL | Common::KBD_META))) {
			_name.clear();
			return kNone;
		}
		if (keyState.keycode == Common::KEYCODE_BACKSPACE) {
			if (!_name.empty())
				_name.deleteLastChar();
			return kNone;
		}
		if (keyState.keycode == Common::KEYCODE_RETURN || keyState.keycode == Common::KEYCODE_KP_ENTER) {
			return kSaveGame;
		}
		if (keyState.flags & (Common::KBD_CTRL | Common::KBD_ALT | Common::KBD_META))
			return kNone;
		return key(keyState.ascii);
	}
	if (keyState.flags & (Common::KBD_CTRL | Common::KBD_ALT | Common::KBD_META))
		return kNone;
	if (_confirmation == kNoConfirmation) {
		if (_page == kChapters) {
			int next = MAX(0, _selectedChapter);
			switch (keyState.keycode) {
			case Common::KEYCODE_LEFT:
			case Common::KEYCODE_UP:
				--next;
				break;
			case Common::KEYCODE_RIGHT:
			case Common::KEYCODE_DOWN:
				++next;
				break;
			case Common::KEYCODE_HOME:
				next = 0;
				break;
			case Common::KEYCODE_END:
				next = _chapterCount;
				break;
			case Common::KEYCODE_RETURN:
			case Common::KEYCODE_KP_ENTER:
			case Common::KEYCODE_SPACE:
				return _selectedChapter >= 0 ? kStartChapter : kNone;
			default:
				return kNone;
			}
			_selectedChapter = CLIP(next, 0, (int)_chapterCount);
			return kNone;
		}
		if (_page == kSaves && !_saves.empty()) {
			const int columns = saveColumns();
			int next = _focusedSave < 0 ? _firstSave : _focusedSave;
			switch (keyState.keycode) {
			case Common::KEYCODE_LEFT: --next; break;
			case Common::KEYCODE_RIGHT: ++next; break;
			case Common::KEYCODE_UP: next -= columns; break;
			case Common::KEYCODE_DOWN: next += columns; break;
			case Common::KEYCODE_PAGEUP: next -= savePageSize(); break;
			case Common::KEYCODE_PAGEDOWN: next += savePageSize(); break;
			case Common::KEYCODE_HOME: next = 0; break;
			case Common::KEYCODE_END: next = _saves.size() - 1; break;
			case Common::KEYCODE_RETURN: case Common::KEYCODE_KP_ENTER: case Common::KEYCODE_SPACE:
				return selectSave(next);
			default: return key(keyState.ascii);
			}
			_focusedSave = CLIP(next, 0, (int)_saves.size() - 1);
			if (_focusedSave < _firstSave)
				_firstSave = _focusedSave / columns * columns;
			else if (_focusedSave >= _firstSave + savePageSize())
				_firstSave = _focusedSave / columns * columns + columns - savePageSize();
			_notice.clear();
			return kNone;
		}
		if (_page == kOptions) {
			if (languageSelectorActive()) {
				if (keyState.keycode == Common::KEYCODE_LEFT)
					return kPreviousLanguage;
				if (keyState.keycode == Common::KEYCODE_RIGHT)
					return kNextLanguage;
			}
			if (keyState.keycode == Common::KEYCODE_LEFT || keyState.keycode == Common::KEYCODE_RIGHT)
				return adjust(keyState.keycode == Common::KEYCODE_LEFT ? -4 : 4);
			if (keyState.keycode == Common::KEYCODE_RETURN || keyState.keycode == Common::KEYCODE_KP_ENTER || keyState.keycode == Common::KEYCODE_SPACE) {
				return cancel();
			}
		}
	}
	return key(keyState.ascii);
}

Common::String RunawayMenu::saveDescription() const {
	Common::String description = _name.encode();
	description.trim();
	if (description.empty()) {
		GUI::SaveLoadChooser chooser(true);
		return chooser.createDefaultSaveDescription(_selectedSlot);
	}
	return description;
}

void RunawayMenu::operationDone(bool success) {
	if (!success)
		return;
	if (_browseMode == kBrowseDelete) {
		for (uint i = 0; i < _saves.size(); ++i) {
			if (_saves[i].getSaveSlot() == _selectedSlot) {
				_saves.remove_at(i);
				break;
			}
		}
		_firstSave = MIN(_firstSave, lastSavePage());
		_focusedSave = MIN(_focusedSave, (int)_saves.size() - 1);
		_selectedSlot = -1;
		if (_saves.empty())
			_notice = text(RunawayStrings::kNoSaves);
	} else {
		_page = kOptions;
		_notice = text(RunawayStrings::kGameSaved);
	}
}

void RunawayMenu::drawSaveGrid(Graphics::ManagedSurface &screen) {
	for (uint i = 0; i < (uint)savePageSize() && _firstSave + i < _saves.size(); ++i) {
		const SaveStateDescriptor &entry = _saves[_firstSave + i];
		const Common::Rect rect = saveRect(i);
		const bool selected = (_confirmation != kNoConfirmation || _page == kName) ?
			entry.getSaveSlot() == _selectedSlot : _focusedSave == (int)(_firstSave + i);
		drawSaveFrame(screen, rect, selected);
		if (entry.getSaveSlot() == _newSlot)
			drawThumbnail(screen, _thumbnail, rect, !selected);
		else if (entry.getThumbnail())
			drawThumbnail(screen, *entry.getThumbnail(), rect, !selected);
		drawSaveNumber(screen, rect, _firstSave + i + 1, selected);
	}
	if (_firstSave > 0)
		drawSaveArrow(screen, true);
	if (_firstSave + savePageSize() < (int)_saves.size())
		drawSaveArrow(screen, false);
}

void RunawayMenu::drawFooter(Graphics::ManagedSurface &screen) {
	const bool highlightCaption = !_notice.empty() || _dragging == kVolume ||
		(_page == kSaves && _confirmation == kNoConfirmation && controlAt(_mouse) != kPlay && controlAt(_mouse) != kOpenInventory);
	_captionFont.drawMenuString(screen.surfacePtr(), caption(), 0, 684, 1024,
		highlightCaption ? kHighlight : kNormal, Graphics::kTextAlignCenter);
	if (_page == kSaves && _focusedSave >= 0 && _focusedSave < (int)_saves.size()) {
		Common::U32String description = Common::U32String::format("%u ~ ", _focusedSave + 1);
		description += Common::U32String(_saves[_focusedSave].getDescription(), Common::kUtf8);
		_captionFont.drawMenuString(screen.surfacePtr(), description, 0, 712, 1024, kShortcut, Graphics::kTextAlignCenter);
	}
	if (_confirmation != kNoConfirmation) {
		_captionFont.drawMenuString(screen.surfacePtr(), confirmation(), 0, confirmationY(), 1024, kHighlight, Graphics::kTextAlignCenter);
		for (uint i = 0; i < 2; ++i) {
			const Common::Rect rect = answerRect(i == 0);
			const Common::U32String answer = text(i == 0 ? RunawayStrings::kYes : RunawayStrings::kNo);
			if (!answer.empty())
				drawShortcut(screen, _captionFont, answer, rect.left, rect.top, answer[0]);
		}
	}
}

} // End of namespace Hollywood
