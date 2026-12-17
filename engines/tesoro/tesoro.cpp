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
#include "common/debug-channels.h"
#include "common/events.h"
#include "common/scummsys.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/framelimiter.h"
#include "graphics/managed_surface.h"
#include "graphics/paletteman.h"

#include "tesoro/console.h"
#include "tesoro/core/level.h"
#include "tesoro/core/levelnumber.h"
#include "tesoro/core/namekey.h"
#include "tesoro/core/screen.h"
#include "tesoro/detection.h"
#include "tesoro/kinds/cursor.h"
#include "tesoro/kinds/jim.h"
#include "tesoro/kinds/menuitem.h"
#include "tesoro/kinds/spriteobject.h"
#include "tesoro/metaengine.h"
#include "tesoro/tesoro.h"

namespace Tesoro {

TesoroEngine *g_engine;

TesoroEngine::TesoroEngine(OSystem *syst, const ADGameDescription *gameDesc) : Engine(syst),
		_gameDescription(gameDesc), _clock(syst->getMillis()), _randomSource("Tesoro"), _world(*this), _video(*this) {
	g_engine = this;
	ConfMan.registerDefault("subtitles", true);
}

TesoroEngine::~TesoroEngine() {
	g_engine = nullptr;
	_world.mainList().clear();
	delete _interface;
	delete _mainMenu;
	delete _newGameMenu;
	delete _screen;
}

uint32 TesoroEngine::getFeatures() const {
	return _gameDescription->flags;
}

Common::String TesoroEngine::getGameId() const {
	return _gameDescription->gameId;
}

void TesoroEngine::syncSoundSettings() {
	Engine::syncSoundSettings();
	_world.showSubtitleSetting();
}

Common::Error TesoroEngine::run() {
	// 640x480 with 16-bit (RGB565) colour, as the original runs
	const Graphics::PixelFormat format = screenFormat();
	initGraphics(kScreenWidth, kScreenHeight, &format);
	_screen = new Graphics::Screen(kScreenWidth, kScreenHeight, format);

	if (!_archive.open("TESORO.DAT", "TESORO.TRE")) {
		GUIErrorMessage("Could not open TESORO.DAT and TESORO.TRE");
		return Common::kReadingFailed;
	}

	if (!_world.loadGameData())
		return Common::kReadingFailed;

	// The music is on the disc's audio tracks, ripped or in the drive.
	if (!existExtractedCDAudioFiles() && !isDataAndCDAudioReadFromSameCD())
		warnMissingExtractedCDAudio();
	g_system->getAudioCDManager()->open();

	// Set the engine's debugger console
	setDebugger(new Console());

	Graphics::FrameLimiter limiter(g_system, 60);

	_mainMenu = loadLevel("PRINCIPAL.LVL");
	_newGameMenu = loadLevel("NUEVO.LVL");
	if (!_mainMenu || !_newGameMenu)
		return Common::kReadingFailed;
	hookMenuItems(_mainMenu);
	hookMenuItems(_newGameMenu);
	_level = _mainMenu;
	_level->camera().moveTo(0, 0, 0, gameTime());

	// The interface level holds the pointer.
	_interface = loadLevel("INTERFACE.LVL");
	if (_interface) {
		ObjectList &objects = _interface->objects();
		for (uint i = 0; i < objects.size(); ++i) {
			if (objects[i]->kindId() == kKindCursor)
				_cursor = static_cast<Cursor *>(objects[i]);
		}
	}
	_world.setInterface(_interface);
	_world.setCursor(_cursor);
	if (_cursor)
		_cursor->setSurroundings(&_pointer, _level);

	// The pointer, the interface level and the level the player is in take their turns in this order.
	if (_cursor)
		_world.mainList().insertByPriority(_cursor, kPriorityCursor);
	if (_interface)
		_world.mainList().insertByPriority(_interface, kPriorityInterface);
	_world.mainList().insertByPriority(_level, kPriorityLevel);

	int saveSlot = ConfMan.getInt("save_slot");
	if (saveSlot != -1) {
		const Common::Error loaded = loadGameState(saveSlot);
		if (loaded.getCode() != Common::kNoError)
			return loaded;
	} else {
		_world.startMovie(0);	// introduction movie, then main menu
	}

	while (runFrame()) {
		limiter.delayBeforeSwap();
		_screen->update();
		limiter.startFrame();
	}

	return Common::kNoError;
}


void TesoroEngine::setButton(PointerState::Button button, bool down) {
	if (_buttonsDown[button] == down)
		return;
	_buttonsDown[button] = down;
	const uint32 now = _system->getMillis();
	if (down)
		_pointer.buttons[button] |= now - _pointer.releasedAt[button] < PointerState::kDoublePressDelay ? PointerState::kDoublePress : PointerState::kPressed;
	else {
		_pointer.buttons[button] |= PointerState::kReleased;
		_pointer.releasedAt[button] = now;
	}
}

void TesoroEngine::handleEvent(const Common::Event &e) {
	switch (e.type) {
	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		if (e.customType == kActionFastMode)
			_clock.setSpeed(_clock.speed() == 1 ? kFastModeSpeed : 1);
		else if (e.customType == kActionMenuKey)
			_escape |= PointerState::kPressed;
		break;
	case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
		if (e.customType == kActionMenuKey)
			_escape |= PointerState::kReleased;
		break;
	case Common::EVENT_MOUSEMOVE:
		// The original's mouse counts from the middle of the window.
		_pointer.x = e.mouse.x - kScreenHalfWidth;
		_pointer.y = e.mouse.y - kScreenHalfHeight;
		break;
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_LBUTTONUP:
		setButton(PointerState::kLeft, e.type == Common::EVENT_LBUTTONDOWN);
		break;
	case Common::EVENT_RBUTTONDOWN:
	case Common::EVENT_RBUTTONUP:
		setButton(PointerState::kRight, e.type == Common::EVENT_RBUTTONDOWN);
		break;
	case Common::EVENT_MBUTTONDOWN:
	case Common::EVENT_MBUTTONUP:
		_buttonsDown[2] = e.type == Common::EVENT_MBUTTONDOWN;
		break;
	default:
		break;
	}
}

bool TesoroEngine::runFrame() {
	_world.runPendingLoad();

	_pointer.buttons[0] = _pointer.buttons[1] = 0;
	_escape = 0;
	Common::Event e;
	while (g_system->getEventManager()->pollEvent(e))
		handleEvent(e);

	// The clock is frozen for the rest of the frame, so every object sees the same time.
	_clock.freeze(_system->getMillis());
	_world.updateSound();

	_display.startFrame();
	const int32 now = gameTime();
	if (_interface)
		_interface->setFrameTime(now);
	if (_level)
		_level->setFrameTime(now);

	// A script can take Jim into another level: that level is then the one shown.
	if (!_inMenu && _world.jimLevel() && _world.jimLevel() != _level) {
		_level = _world.jimLevel();
		if (_cursor)
			_cursor->setSurroundings(&_pointer, _level);
	}
	// The first pass moves things; the second, unless the first asked to stop, draws the picture.
	if (_world.mainList().runUpdate() != kUpdateEndFrame)
		_world.mainList().runUpdate2();

	// Without a level nothing composes the frame, so the pointer is shown on its own.
	if (!_level)
		presentFrame();

	if (_showOutlines) {
		if (_interface)
			drawOutlines(*_interface);
		if (_level)
			drawOutlines(*_level);
	}
	_clock.unfreeze();

	// The game ends when the main list has been emptied (the menus' exit does that).
	if (_world.mainList().count() == 0)
		return false;

	return !shouldQuit();
}

void TesoroEngine::hookMenuItems(Level *level) {
	ObjectList &objects = level->objects();
	for (uint i = 0; i < objects.size(); ++i) {
		if (objects[i]->kindId() == kKindMenuItem)
			static_cast<MenuItem *>(objects[i])->setEngine(this);
	}
}

void TesoroEngine::pollEvents(uint32 milliseconds) {
	const uint32 end = g_system->getMillis() + milliseconds;
	do {
		Common::Event event;
		while (g_system->getEventManager()->pollEvent(event))
			handleEvent(event);
		g_system->delayMillis(10);
	} while (g_system->getMillis() < end && !shouldQuit());
}

void TesoroEngine::fadeOut(int steps, int delayMs) {
	_display.fadeOut(steps, delayMs, _screen);
}

void TesoroEngine::enterMainMenu() {
	showMenu(_mainMenu);
}

void TesoroEngine::enterNewGameMenu() {
	showMenu(_newGameMenu);
}

void TesoroEngine::showMenu(Level *menu) {
	_world.removeFromMainList(_level);
	_inMenu = true;
	_world.insertInMainList(menu, kPriorityLevel);
	menu->camera().moveTo(0, 0, 0, gameTime());
	_level = menu;
	if (_cursor)
		_cursor->setSurroundings(&_pointer, _level);
}

void TesoroEngine::startScript(const char *block, const char *label) {
	_world.startScriptAt(_level, block, label, nullptr);
}

void TesoroEngine::startGame() {
	_world.removeFromMainList(_level);
	Level *port = _world.startGame();
	if (!port) {
		warning("the game cannot be started");
		_world.insertInMainList(_level, kPriorityLevel);
		return;
	}
	_inMenu = false;
	_level = port;
	if (_cursor)
		_cursor->setSurroundings(&_pointer, _level);
}

void TesoroEngine::openSavedGames() {
	if (_cursor)
		_cursor->openSaveLoadMenu();
}

void TesoroEngine::clearHoverText() {
	setHoverText(nullptr);
}

uint16 TesoroEngine::screenColour(byte r, byte g, byte b) const {
	return (uint16)_screen->format.RGBToColor(r, g, b);
}

void TesoroEngine::drawOutlines(Level &level) {
	const Camera &camera = level.camera();
	const uint16 hitter = screenColour(0xff, 0x40, 0x40), collidable = screenColour(0xff, 0xe0, 0x40);
	const uint16 plain = screenColour(0x90, 0x90, 0x90), outline = screenColour(0x40, 0xff, 0xff);

	ObjectList &objects = level.objects();
	for (uint i = 0; i < objects.size(); ++i) {
		const Object *object = objects[i];
		if (!(object->flags() & Object::kActive))
			continue;

		// World coordinates point up and are relative to the object; the screen is centred on the camera.
		const int32 ox = object->x() - camera.scaledX() + kScreenHalfWidth;
		const int32 oy = camera.scaledY() - object->y() + kScreenHalfHeight;

		const ObjectRect &r = object->hitRect();
		const uint16 colour = (object->flags() & Object::kHitter) ? hitter : (object->flags() & Object::kCollidable) ? collidable : plain;
		if (r.x1 != r.x2 || r.y1 != r.y2) {
			_screen->drawLine(ox + r.x1, oy - r.y1, ox + r.x2, oy - r.y1, colour);
			_screen->drawLine(ox + r.x2, oy - r.y1, ox + r.x2, oy - r.y2, colour);
			_screen->drawLine(ox + r.x2, oy - r.y2, ox + r.x1, oy - r.y2, colour);
			_screen->drawLine(ox + r.x1, oy - r.y2, ox + r.x1, oy - r.y1, colour);
		}

		// The outline of the current step: points, with the last joined back to the first.
		const AnimPlayer *player = const_cast<Object *>(object)->currentPlayer();
		if (!player || !player->bank())
			continue;
		const AnimStep &step = player->bank()->step(player->current());
		if (step.type != 4 || step.entries.size() < 2)
			continue;
		for (uint p = 0; p < step.entries.size(); ++p) {
			const uint32 a = step.entries[p], b = step.entries[(p + 1) % step.entries.size()];
			_screen->drawLine(ox + (int16)(a & 0xffff), oy - (int16)(a >> 16), ox + (int16)(b & 0xffff), oy - (int16)(b >> 16), outline);
		}
	}
}

void TesoroEngine::presentFrame() {
	_display.compose();
	_screen->copyRectToSurface(_display.frame(), kScreenWidth * 2, 0, 0, kScreenWidth, kScreenHeight);
	_screen->addDirtyRect(Common::Rect(kScreenWidth, kScreenHeight));
}

int TesoroEngine::levelSecondStep(Level &level) {
	level.drawRooms(gameTime(), _display);
	// The interface level only draws: the level the player is in composes the frame.
	if (&level != _interface)
		presentFrame();
	return kUpdateDone;
}

void TesoroEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	if (pause)
		_clock.suspend();
	else
		_clock.resume(_system->getMillis());
}

// The original's save screen doesnt open while the pointer is switched off, on the board or in a movie.
bool TesoroEngine::saveScreenAllowed() {
	if (_video.isPlaying() || (_cursor && !(_cursor->flags() & Object::kActive)))
		return false;
	return _world.place() != World::kBoard;
}

bool TesoroEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	return saveScreenAllowed();
}

// Only the first 23 levels can be saved: the maze and the closing scenes can only load.
bool TesoroEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	return saveScreenAllowed() && !_inMenu && _world.jimLevel() && _world.jimLevelIndex() < kEntrance;
}

Common::Error TesoroEngine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	// Saved from ScummVM's own dialog, the original's save screen never took the scene's picture.
	if (_world.interfaceCameraX() >= 0)
		_world.captureThumbnail();
	_world.saveGame(*stream);
	return stream->err() ? Common::kWritingFailed : Common::kNoError;
}

Common::Error TesoroEngine::loadGameStream(Common::SeekableReadStream *stream) {
	Level *where = _world.loadGame(*stream);
	if (!where)
		return Common::kReadingFailed;

	// Jim's entry already put the level in the main list; only a menu that was showing still has to leave it.
	if (_level != where)
		_world.removeFromMainList(_level);
	_level = where;
	_inMenu = false;
	if (_cursor)
		_cursor->setSurroundings(&_pointer, _level);
	return Common::kNoError;
}

Level *TesoroEngine::loadLevel(const char *name) {
	return _world.loadLevelFile(name, AnimBank::kLoadNow);
}

void TesoroEngine::setHoverText(const char *text) {
	if (_cursor)
		_cursor->setLabel(text, text ? 0xffff : 0);	// names are shown in white
}

} // End of namespace Tesoro
