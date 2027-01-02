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
#include "common/system.h"
#include "engines/util.h"
#include "graphics/cursorman.h"
#include "hollywood/tnbt/engine.h"
#include "video/video_decoder.h"

namespace Hollywood {
namespace NextBigThing {

NextBigThingEngine::NextBigThingEngine(OSystem *system) : RunawayEngineBase(system, "tnbt", 0), _random("tnbt"),
		_limiter(system, 60), _audio(_mixer), _strings(Common::EN_ANY),
		_menu(_strings, _texts, _font, _state.statistics, _random) {
}

bool NextBigThingEngine::hasFeature(EngineFeature feature) const {
	return feature == kSupportsReturnToLauncher || feature == kSupportsSubtitleOptions ||
		feature == kSupportsSavingDuringRuntime || feature == kSupportsLoadingDuringRuntime;
}

void NextBigThingEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	if (_movie)
		_movie->pauseVideo(pause);
	// The clock of the game stops.
	if (pause)
		_pauseTime = _system->getMillis();
	else
		_pausedTime += _system->getMillis() - _pauseTime;
}

bool NextBigThingEngine::running() const {
	return !shouldQuit() && _error.getCode() == Common::kNoError;
}

void NextBigThingEngine::fail(const char *message) {
	if (_error.getCode() == Common::kNoError)
		_error = Common::Error(Common::kReadingFailed, message);
}

Common::Error NextBigThingEngine::run() {
	const Graphics::PixelFormat format = Graphics::PixelFormat::createFormatRGBA32();
	initGraphics(kWidth, kHeight, &format);
	if (_system->getScreenFormat() != format)
		return Common::kUnsupportedColorMode;
	_limiter.initialize();
	_screen.create(kWidth, kHeight, format);
	_actor.create(kPlayerSize + 2, kPlayerSize + 2, format);
	if (!loadInterface())
		return Common::Error(Common::kReadingFailed, "Cannot load the interface");
	syncSoundSettings();
	// Until the mouse moves nobody knows where it is.
	_mouse = Common::Point(kWidth / 2, kHeight / 2);
	_time = gameTime();
	if (ConfMan.hasKey("save_slot"))
		_error = loadGameState(ConfMan.getInt("save_slot"));
	else if (ConfMan.hasKey("boot_param"))
		startChapter1(ConfMan.getInt("boot_param"));
	else
		startGame();
	while (running()) {
		poll(true);
		if (running())
			tick();
		if (_inventory || _summary)
			continue;
		if (_exitSpot && gameTime() - _clickTime >= kDoubleClickTime) {
			startAction(_exitSpot, kGo);
			_exitSpot = 0;
		}
		if (_action.spot && !_walk.active())
			runAction();
	}
	return _error;
}

void NextBigThingEngine::startGame() {
	// Like the original, go on without the logos that are not there.
	static const char *const logos[] = {"VZ02", "VZ01"};
	for (const char *logo : logos) {
		if (Common::File::exists(Common::Path(Common::String(logo) + ".000")))
			playMovie(logo);
	}
	if (chooseDifficulty())
		startChapter1(0);
}

bool NextBigThingEngine::poll(bool interactive) {
	RunawayAction action;
	bool advance = false;
	while (pollGameInput(action)) {
		if (isClick(action))
			_state.statistics.count(Statistics::kClicks);
		if (action == kPauseGame)
			pauseGame();
		else if (!interactive)
			advance |= isSkipInput(action);
		else if (isClick(action))
			click(action == kRightClick);
		else
			pressKey(action);
		if (!running())
			break;
	}
	return advance;
}

void NextBigThingEngine::pressKey(RunawayAction action) {
	const bool open = _inventory || _summary;
	switch (action) {
	case kSkip:
		click(false);
		break;
	case kCancelAction:
		if (_summary)
			closeSummary();
		else if (_inventory)
			toggleInventory();
		else
			_toolbarCalled = true;
		break;
	case kToggleInventory:
		if (!_summary)
			pressButton(kInventoryButton);
		break;
	case kShowHints:
		if (!open)
			pressButton(kHelpButton);
		break;
	case kToggleHotspots:
		if (!open)
			pressButton(kHotspotsButton);
		break;
	case kShowAlmanac:
		if (!open)
			pressButton(kSummaryButton);
		break;
	case kPauseMenu:
		if (!open)
			pressButton(kMenuButton);
		break;
	default:
		break;
	}
}

void NextBigThingEngine::pauseGame() {
	// The screen gets darker, with a picture in the middle, until the same key comes again.
	const uint kPauseChunk = 63, kPauseSound = 6, kDark = 95;
	ChunkArchive archive;
	Graphics::ManagedSurface picture;
	if (!openArchive(archive, "RESOURCE.IFZ") || !loadPicture(archive, kPauseChunk, picture)) {
		fail("Cannot load the picture of the pause");
		return;
	}
	// The picture has its own dark background.
	Common::Rect area(picture.w, picture.h);
	area.moveTo((kWidth - picture.w) / 2, (kHeight - picture.h) / 2);
	for (int y = 0; y < kHeight; ++y) {
		uint32 *pixel = (uint32 *)_screen.getBasePtr(0, y);
		for (int x = 0; x < kWidth; ++x, ++pixel) {
			if (area.contains(x, y))
				continue;
			byte r, g, b;
			_screen.format.colorToRGB(*pixel, r, g, b);
			*pixel = _screen.format.RGBToColor(r * kDark / 255, g * kDark / 255, b * kDark / 255);
		}
	}
	_screen.transBlitFrom(picture, Common::Point(area.left, area.top));
	present(_screen);
	const bool pointer = CursorMan.showMouse(false);
	PauseToken pause = pauseEngine();
	playInterfaceSound(kPauseSound);
	bool paused = true;
	while (running() && paused) {
		RunawayAction action;
		while (pollGameInput(action)) {
			if (action == kPauseGame)
				paused = false;
		}
		_system->updateScreen();
		_system->delayMillis(10);
	}
	pause.clear();
	playInterfaceSound(kPauseSound);
	CursorMan.showMouse(pointer);
}

void NextBigThingEngine::tick() {
	_limiter.startFrame();
	const uint32 now = gameTime();
	advanceScene(MIN<uint32>(now - _time, 100));
	if (now / 1000 != _time / 1000)
		_state.statistics.count(Statistics::kSeconds);
	_time = now;
	updatePointer();
	draw();
	_limiter.delayBeforeSwap();
	present(_screen);
}

void NextBigThingEngine::advanceScene(uint elapsed) {
	advanceSounds(elapsed);
	advanceInterface(elapsed);
	if (_helpMovie)
		advanceHelp(elapsed);
	if (_inventory || _closeup.w)
		return;
	if (_walk.active()) {
		const uint left = _walk.stepsLeft(), steps = _walk.advance(elapsed, _state.position, _state.facing);
		_state.statistics.count(Statistics::kSteps, left - _walk.stepsLeft());
		if (_fading) {
			_ghostWalk.advance(elapsed, _ghost.position, _ghost.facing);
			_ghost.frame = _ghostWalk.frame();
			if (const byte zone = _map.firstZone(_ghost.position))
				_ghost.zone = zone;
			_fading = _walk.active();
		} else if (steps) {
			playStep((float)(_state.position.x - _camera.x) / kWidth, -1, !_walk.frame());
		}
		updatePlace();
	}
	if (_event && gameTime() >= _eventTime) {
		_scene->runDialogueEvent(*this, _event);
		_event = 0;
	}
	// Like in the original there is at most one step for each picture: who waits for a state of a character always sees it.
	_actorTime = MIN<uint>(_actorTime + elapsed, 2 * kFrameTime - 1);
	if (_actorTime < kFrameTime)
		return;
	_actorTime -= kFrameTime;
	_light = _light < _lightWanted ? MIN(_light + _lightStep, _lightWanted) : MAX(_light - _lightStep, _lightWanted);
	if (_busy)
		_idleTime = 0;
	else
		advancePlayerIdle();
	_scene->advance(*this);
}

void NextBigThingEngine::wait(uint duration) {
	const uint32 start = gameTime();
	while (running() && gameTime() - start < duration && !poll(false))
		tick();
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
