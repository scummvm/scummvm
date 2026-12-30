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
#include "common/file.h"
#include "graphics/blit.h"
#include "graphics/cursorman.h"
#include "graphics/fontman.h"
#include "graphics/fonts/ttf.h"
#include "image/png.h"
#include "awe/engine.h"
#include "awe/gfx.h"
#include "awe/menu.h"
#include "awe/system_stub.h"

namespace Awe {

static const char *const SOUND_CLICK = "game/OGG/menu_option_click";
static const char *const SOUND_BACK = "game/OGG/menu_option_back";
static const char *const SOUND_RESET = "game/OGG/menu_option_reset";
static const char *const MUSIC_MENU = "game/OGG/menu";

static const int FONT_SIZE = 22;
static const int FRAME_DELAY = 30;

// Consecutive checkpoints which share the same name
struct CheckpointGroup {
	int first;
	int last;
	const char *text;
};

static const CheckpointGroup CHECKPOINT_GROUPS[] = {
	{  0,  0, "playmenu_level_0" },
	{  1,  3, "playmenu_level_1_3" },
	{  4,  6, "playmenu_level_4_6" },
	{  7,  9, "playmenu_level_7_9" },
	{ 10, 15, "playmenu_level_10_15" },
	{ 16, 26, "playmenu_level_16_26" },
	{ 27, 31, "playmenu_level_27_31" },
	{ 32, 32, "playmenu_level_32" },
	{ 33, 33, "playmenu_level_33" },
	{ 34, 34, "playmenu_level_34" }
};

static Common::String getBackgroundPath(const char *name) {
	return Common::String::format("ressources/backgrounds/aw_bg_%s_1280x800.png", name);
}

Menu::Menu(Engine *engine) : _engine(engine) {
	// Alpha blending is only supported in this format
	_screen.create(SCREEN_W, SCREEN_H, Graphics::BlendBlit::getSupportedPixelFormat());
	_output.create(SCREEN_W, SCREEN_H, Graphics::PixelFormat::createFormatRGBA32());
	_background.create(SCREEN_W, SCREEN_H, _screen.format);
	_page.create(SCREEN_W, SCREEN_H, _screen.format);
	loadFont();
	CursorMan.setDefaultArrowCursor();

	_reachedCheckpoints = ConfMan.get("reached_checkpoints");
	if (_reachedCheckpoints.size() != Engine::NUM_CHECKPOINTS) {
		resetProgress();
	}
	// Continue from the last checkpoint
	_checkpoint = CLIP<int>(ConfMan.getInt("last_checkpoint"), 0, Engine::NUM_CHECKPOINTS - 1);
	if (!isReached(_checkpoint)) {
		_checkpoint = 0;
	}
}

Menu::~Menu() {
	for (auto &sprite : _sprites) {
		delete sprite._value;
	}
	if (_ownsFont) {
		delete _font;
	}
}

bool Menu::isAvailable() {
#ifdef USE_PNG
	return Common::File::exists(Common::Path(getBackgroundPath("ppal")));
#else
	return false;
#endif
}

void Menu::loadFont() {
#ifdef USE_FREETYPE2
	Common::File *f = new Common::File();
	if (f->open("ressources/fonts/PIXEAB_.ttf")) {
		_font = Graphics::loadTTFFont(f, DisposeAfterUse::YES, FONT_SIZE);
		_ownsFont = (_font != nullptr);
	} else {
		delete f;
	}
#endif
	if (!_font) {
		_font = FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont);
	}
}

bool Menu::loadImage(const Common::String &name, Graphics::ManagedSurface &dst, int w, int h) const {
	Common::File f;
	Image::PNGDecoder decoder;
	if (!f.open(Common::Path(name)) || !decoder.loadStream(f)) {
		warning("Unable to load '%s'", name.c_str());
		return false;
	}

	Graphics::Surface *image = decoder.getSurface()->convertTo(_screen.format, decoder.getPalette().data(), decoder.getPalette().size());
	if (w > 0 && (image->w != w || image->h != h)) {
		Graphics::Surface *scaled = image->scale(w, h, true);
		image->free();
		delete image;
		image = scaled;
	}
	dst.copyFrom(*image);
	image->free();
	delete image;
	return true;
}

Graphics::ManagedSurface *Menu::getSprite(const Common::String &name, int w, int h) {
	if (!_sprites.contains(name)) {
		Graphics::ManagedSurface *sprite = new Graphics::ManagedSurface();
		loadImage("ressources/items/" + name + ".png", *sprite, w, h);
		_sprites[name] = sprite;
	}
	return _sprites[name];
}

Common::U32String Menu::getText(const char *name) const {
	const char *text = _engine->_res.getMenuString(name);
	return Common::U32String(text ? text : name, Common::kUtf8);
}

void Menu::drawText(Graphics::ManagedSurface &dst, const Common::U32String &text, int x, int y, uint32 color) {
	const int w = _font->getStringWidth(text);
	_font->drawString(&dst, text, x - w / 2, y - _font->getFontHeight() / 2, w, color);
}

void Menu::setBackground(const char *name) {
	if (!loadImage(getBackgroundPath(name), _background, SCREEN_W, SCREEN_H)) {
		_background.clear(_background.format.RGBToColor(0, 0, 0));
	}
}

void Menu::addItem(Action action, const char *sprite, const char *text, int x, int y, int w, int h) {
	Item item;
	item.action = action;
	item.rect = Common::Rect::center(x, y, w, h);
	item.sprite = sprite;
	if (text) {
		item.text = getText(text);
	}
	_items.push_back(item);
}

int Menu::getItemAt(float x, float y) const {
	const int px = (int)(x * SCREEN_W);
	const int py = (int)(y * SCREEN_H);
	for (uint i = 0; i < _items.size(); ++i) {
		if (_items[i].rect.contains(px, py)) {
			return i;
		}
	}
	return -1;
}

void Menu::drawItems() {
	const uint32 white = _screen.format.RGBToColor(255, 255, 255);
	const uint32 yellow = _screen.format.RGBToColor(255, 255, 85);

	_screen.simpleBlitFrom(_page);
	for (uint i = 0; i < _items.size(); ++i) {
		const Item &item = _items[i];
		const bool selected = ((int)i == _selected);
		if (!item.sprite.empty()) {
			// The arrows look the same when they're selected
			const bool hasRollover = !item.sprite.hasPrefix("aw_arrow");
			const Common::String name = (selected && hasRollover) ? item.sprite + "_roll" : item.sprite;
			Graphics::ManagedSurface *sprite = getSprite(name, item.rect.width(), item.rect.height());
			if (!sprite->empty()) {
				_screen.blendBlitFrom(*sprite, Common::Point(item.rect.left, item.rect.top));
			}
		}
		// The reset button shows a symbol instead of its text, until it's selected
		if (!item.text.empty() && (selected || item.action != kActionReset)) {
			drawText(_screen, item.text, (item.rect.left + item.rect.right) / 2, (item.rect.top + item.rect.bottom) / 2, selected ? yellow : white);
		}
	}
	_output.simpleBlitFrom(_screen);
}

void Menu::selectItem(int item) {
	_selected = (item + _items.size()) % _items.size();
}

Menu::Action Menu::waitForAction(bool scrollSideways) {
	SystemStub *stub = _engine->_stub;
	PlayerInput &pi = stub->_pi;
	Action action = kActionNone;

	pi.clear();
	CursorMan.showMouse(true);
	drawItems();

	while (action == kActionNone && !pi.quit) {
		_engine->_graphics->drawBitmapOverlay(_output.rawSurface(), FMT_RGBA, stub);
		stub->sleep(FRAME_DELAY);
		stub->processEvents();

		const int previous = _selected;
		if (pi.mouseMoved || pi.mouseClicked) {
			const int item = getItemAt(pi.mouseX, pi.mouseY);
			if (item >= 0) {
				selectItem(item);
				if (pi.mouseClicked) {
					action = _items[item].action;
				}
			}
		} else if (scrollSideways && (pi.dirMask & PlayerInput::DIR_LEFT)) {
			action = kActionPrevious;
		} else if (scrollSideways && (pi.dirMask & PlayerInput::DIR_RIGHT)) {
			action = kActionNext;
		} else if (pi.dirMask & (PlayerInput::DIR_UP | PlayerInput::DIR_LEFT)) {
			selectItem(_selected - 1);
		} else if (pi.dirMask & (PlayerInput::DIR_DOWN | PlayerInput::DIR_RIGHT)) {
			selectItem(_selected + 1);
		} else if (pi.action) {
			action = _items[_selected].action;
		} else if (pi.back || pi.pause) {
			action = kActionBack;
		}
		pi.clear();

		if (_selected != previous) {
			drawItems();
		}
	}

	CursorMan.showMouse(false);
	if (pi.quit) {
		return kActionQuit;
	}

	const char *sound = SOUND_CLICK;
	if (action == kActionBack || action == kActionNo) {
		sound = SOUND_BACK;
	} else if (action == kActionYes) {
		sound = SOUND_RESET;
	}
	_engine->_sound->playMenuSound(sound);
	return action;
}

int Menu::runMainMenu() {
	_engine->_sound->playMusic(MUSIC_MENU, true);
	_selected = 0;

	int checkpoint = -1;
	while (checkpoint < 0 && !_engine->_stub->_pi.quit) {
		setBackground("ppal");
		_page.simpleBlitFrom(_background);
		_items.clear();
		addItem(kActionPlay, "aw_main_button", "play", 760, 440, 266, 86);
		addItem(kActionSettings, "aw_main_button", "settings_title", 760, 540, 266, 86);
		addItem(kActionQuit, "aw_main_button", "quit_app_button", 760, 640, 266, 86);

		switch (waitForAction()) {
		case kActionPlay:
			checkpoint = runLevelSelection();
			_selected = 0;
			break;
		case kActionSettings:
			runSettings();
			_selected = 1;
			break;
		case kActionQuit:
			_engine->_stub->_pi.quit = true;
			break;
		default:
			break;
		}
	}

	_engine->_sound->stopMusic();
	_engine->_stub->_pi.clear();
	return checkpoint;
}

bool Menu::runPauseMenu() {
	_selected = 0;
	Action action = kActionNone;

	while (action != kActionResume && action != kActionBack && action != kActionQuit) {
		setBackground("pause");
		_page.simpleBlitFrom(_background);
		drawText(_page, getText("desc_in_game_menu"), SCREEN_W / 2, 60, _screen.format.RGBToColor(255, 255, 255));
		_items.clear();
		addItem(kActionResume, "aw_button_pause", "resume_game_button", 890, 260, 316, 61);
		addItem(kActionSettings, "aw_button_pause", "settings_button", 890, 355, 316, 61);
		addItem(kActionQuit, "aw_button_pause", "quit_game_button", 890, 450, 316, 61);

		action = waitForAction();
		if (action == kActionSettings) {
			runSettings();
			_selected = 1;
		}
	}

	_engine->_stub->_pi.clear();
	return action != kActionQuit;
}

int Menu::runLevelSelection() {
	// There is nothing to choose from the first time
	if (findCheckpoint(0, 1) == Engine::NUM_CHECKPOINTS) {
		return 0;
	}

	setBackground("mission");
	_selected = 0;
	while (true) {
		_page.simpleBlitFrom(_background);
		drawCheckpoint(_checkpoint);

		_items.clear();
		addItem(kActionPlay, "", nullptr, 640, 380, 662, 417);
		if (findCheckpoint(_checkpoint, -1) >= 0) {
			addItem(kActionPrevious, "aw_arrow_left", nullptr, 210, 380, 100, 100);
		}
		if (findCheckpoint(_checkpoint, 1) < Engine::NUM_CHECKPOINTS) {
			addItem(kActionNext, "aw_arrow_right", nullptr, 1070, 380, 100, 100);
		}
		addItem(kActionBack, "aw_back", nullptr, 120, 740, 155, 47);
		_selected = 0;

		int checkpoint = _checkpoint;
		switch (waitForAction(true)) {
		case kActionPlay:
			return _checkpoint;
		case kActionPrevious:
			checkpoint = findCheckpoint(_checkpoint, -1);
			break;
		case kActionNext:
			checkpoint = findCheckpoint(_checkpoint, 1);
			break;
		default:
			return -1;
		}
		if (checkpoint >= 0 && checkpoint < Engine::NUM_CHECKPOINTS) {
			_checkpoint = checkpoint;
		}
	}
}

void Menu::runSettings() {
	static const char *const DIFFICULTIES[] = { "difficulty_easy", "difficulty_normal", "difficulty_hard" };

	setBackground("settings");
	_selected = 0;
	bool done = false;
	while (!done) {
		const bool dosGraphics = ConfMan.getBool("dos_graphics");
		const bool remasteredAudio = ConfMan.getBool("remastered_audio");
		const int difficulty = _engine->_script._difficulty;

		_page.simpleBlitFrom(_background);
		_items.clear();
		addItem(kActionDifficulty, "aw_btn_option", DIFFICULTIES[difficulty], 500, 230, 437, 102);
		addItem(kActionGraphics, "aw_btn_option", dosGraphics ? "high_resolution_disabled" : "high_resolution_enabled", 500, 370, 437, 102);
		addItem(kActionSound, "aw_btn_option", remasteredAudio ? "music_remastering_enabled" : "music_remastering_disabled", 500, 510, 437, 102);
		addItem(kActionReset, "aw_btn_reset", "reset_save", 995, 552, 195, 248);
		addItem(kActionBack, "aw_back", nullptr, 230, 680, 155, 47);

		switch (waitForAction()) {
		case kActionDifficulty:
			ConfMan.setInt("difficulty", (difficulty + 1) % ARRAYSIZE(DIFFICULTIES));
			break;
		case kActionGraphics:
			ConfMan.setBool("dos_graphics", !dosGraphics);
			break;
		case kActionSound:
			ConfMan.setBool("remastered_audio", !remasteredAudio);
			break;
		case kActionReset:
			if (confirmReset()) {
				resetProgress();
			}
			_selected = 3;
			break;
		default:
			done = true;
			break;
		}
		_engine->applySettings();
	}
	ConfMan.flushToDisk();
}

bool Menu::confirmReset() {
	_page.simpleBlitFrom(_background);
	drawText(_page, getText("reset_save_question"), SCREEN_W / 2, 300, _screen.format.RGBToColor(255, 255, 255));
	_items.clear();
	addItem(kActionYes, "aw_btn_option", "yes", 400, 430, 437, 102);
	addItem(kActionNo, "aw_btn_option", "no", 880, 430, 437, 102);
	_selected = 1;
	return waitForAction() == kActionYes;
}

int Menu::findCheckpoint(int start, int step) const {
	int checkpoint = start + step;
	while (checkpoint >= 0 && checkpoint < Engine::NUM_CHECKPOINTS && !isReached(checkpoint)) {
		checkpoint += step;
	}
	return checkpoint;
}

Common::U32String Menu::getCheckpointName(int checkpoint) const {
	for (uint i = 0; i < ARRAYSIZE(CHECKPOINT_GROUPS); ++i) {
		const CheckpointGroup &group = CHECKPOINT_GROUPS[i];
		if (checkpoint >= group.first && checkpoint <= group.last) {
			Common::U32String name = getText(group.text);
			if (group.first != group.last) {
				name += Common::U32String(Common::String::format(" - %d", checkpoint - group.first + 1));
			}
			return name;
		}
	}
	return Common::U32String();
}

void Menu::drawCheckpoint(int checkpoint) {
	// One for each part of the game
	static const char *const NAMES[] = { "Intro", "Arrival", "Jail", "Citadel", "Arena", "Palace", "End" };

	const uint16 *restartPos = &Engine::RESTART_POS[(checkpoint + 1) * 2];
	const Common::String path = Common::String::format("thumbs/%s_%d.png", NAMES[restartPos[0] - kPartIntro], restartPos[1]);
	Graphics::ManagedSurface thumbnail;
	if (loadImage(path, thumbnail, 662, 417)) {
		_page.blendBlitFrom(thumbnail, Common::Point(309, 171));
	}
	// The thumbnails have a dark band for the name
	drawText(_page, getCheckpointName(checkpoint), 430, 507, _screen.format.RGBToColor(255, 255, 255));
}

void Menu::setReachedCheckpoint(int checkpoint) {
	if (checkpoint == _checkpoint) {
		return;
	}

	_checkpoint = checkpoint;
	_reachedCheckpoints.setChar('1', checkpoint);
	ConfMan.set("reached_checkpoints", _reachedCheckpoints);
	ConfMan.setInt("last_checkpoint", checkpoint);
	ConfMan.flushToDisk();
}

void Menu::resetProgress() {
	_reachedCheckpoints = "1";
	while (_reachedCheckpoints.size() < Engine::NUM_CHECKPOINTS) {
		_reachedCheckpoints += '0';
	}
	_checkpoint = 0;
	ConfMan.set("reached_checkpoints", _reachedCheckpoints);
	ConfMan.setInt("last_checkpoint", 0);
}

} // namespace Awe
