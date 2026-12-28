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

#include "backends/audiocd/audiocd.h"

#include "common/config-manager.h"
#include "common/crc.h"
#include "common/events.h"
#include "common/memstream.h"
#include "common/serializer.h"
#include "common/system.h"
#include "common/translation.h"

#include "graphics/framelimiter.h"
#include "graphics/scaler.h"
#include "graphics/surface.h"

#include "magicturn/console.h"
#include "magicturn/detection.h"
#include "magicturn/game.h"
#include "magicturn/gfx.h"
#include "magicturn/input.h"
#include "magicturn/magicturn.h"
#include "magicturn/materialmanager.h"
#include "magicturn/overlay.h"
#include "magicturn/scene.h"

namespace MagicTurn {

static const uint kSavegameVersion = 2;

MagicTurnEngine::MagicTurnEngine(OSystem *syst, const ADGameDescription *gameDesc) : Engine(syst),
		_rnd("magicturn"), _gameDescription(gameDesc), _lastUpdateTime(0), _pendingTime(0), _ignoreElapsedTime(true) {
	ConfMan.registerDefault("subtitles", true);
	ConfMan.registerDefault("invert_y", false);
}

MagicTurnEngine::~MagicTurnEngine() {
	_system->lockMouse(false);
}

Common::String MagicTurnEngine::getGameId() const {
	return _gameDescription->gameId;
}

bool MagicTurnEngine::hasFeature(EngineFeature f) const {
	// The TinyGL renderer does not support arbitrary resolutions for now
	const bool softRenderer = determineRendererType() == Graphics::kRendererTypeTinyGL;

	return (f == kSupportsReturnToLauncher) ||
		(f == kSupportsLoadingDuringRuntime) ||
		(f == kSupportsSavingDuringRuntime) ||
		(f == kSupportsChangingOptionsDuringRuntime) ||
		(f == kSupportsSubtitleOptions) ||
		(f == kSupportsArbitraryResolutions && !softRenderer);
}

void MagicTurnEngine::createGame() {
	_materialManager.reset(new MaterialManager(*_gfx));
	_game.reset(new Game(_rnd, *_mixer));
	_scene.reset(new Scene(*_gfx, _game->_world, *_materialManager));
	_overlay.reset(new Overlay(*_gfx, *_materialManager, _game->_textManager.getFont()));
	setDebugger(new Console(this));
}

Common::Error MagicTurnEngine::run() {
	_gfx.reset(createRenderer(_system));
	_gfx->init();
	_gfx->clear();
	createGame();

	if (!existExtractedCDAudioFiles() && !isDataAndCDAudioReadFromSameCD())
		warnMissingExtractedCDAudio();
	_system->getAudioCDManager()->open();
	_system->lockMouse(true);
	syncSoundSettings();
	applyGameSettings();

	// If a savegame was selected from the launcher, load it
	const int saveSlot = ConfMan.getInt("save_slot");
	if (saveSlot >= 0) {
		const Common::Error error = loadGameState(saveSlot);
		if (error.getCode() != Common::kNoError)
			return error;
	}

	mainLoop();
	return Common::kNoError;
}

void MagicTurnEngine::mainLoop() {
	Graphics::FrameLimiter limiter(_system, ConfMan.getInt("engine_speed"));
	while (!shouldQuit() && !isGameFinished()) {
		limiter.startFrame();
		processEvents();
		updateGame();
		drawFrame();
		limiter.delayBeforeSwap();
		_system->updateScreen();
	}
}

void MagicTurnEngine::processEvents() {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
			processAction(event.customType, true);
			break;
		case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
			processAction(event.customType, false);
			break;
		case Common::EVENT_MOUSEMOVE:
			_input.mouseX += event.relMouse.x;
			_input.mouseY += event.relMouse.y;
			break;
		case Common::EVENT_LBUTTONDOWN:
			_input.mouseButtons |= Input::kLeftButton;
			break;
		case Common::EVENT_LBUTTONUP:
			_input.mouseButtons &= ~Input::kLeftButton;
			break;
		case Common::EVENT_RBUTTONDOWN:
			_input.mouseButtons |= Input::kRightButton;
			break;
		case Common::EVENT_RBUTTONUP:
			_input.mouseButtons &= ~Input::kRightButton;
			break;
		case Common::EVENT_SCREEN_CHANGED:
			_gfx->computeScreenViewport();
			break;
		default:
			break;
		}
	}
}

void MagicTurnEngine::processAction(uint action, bool pressed) {
	if (action == kActionMenu) {
		if (pressed)
			openMainMenuDialog();
		return;
	}
	_input.keys[action] = pressed;
	if (pressed)
		_pressedKeys.push(action);
}

uint MagicTurnEngine::countSteps(uint stepMillis) {
	const uint32 kMaxElapsedTime = 200;
	const uint32 now = _system->getMillis();
	if (_ignoreElapsedTime) {
		_ignoreElapsedTime = false;
		_lastUpdateTime = now;
		_pendingTime = 0;
	}
	_pendingTime += MIN(now - _lastUpdateTime, kMaxElapsedTime);
	_lastUpdateTime = now;
	const uint count = _pendingTime / stepMillis;
	_pendingTime %= stepMillis;
	return count;
}

Input MagicTurnEngine::takeInput() {
	Input input = _input;
	input.pressedKey = _pressedKeys.empty() ? 0 : _pressedKeys.pop();
	_input.mouseX = 0;
	_input.mouseY = 0;
	return input;
}

void MagicTurnEngine::updateGame() {
	for (uint count = countSteps(Game::kStepMillis); count > 0; count--)
		_game->step(takeInput());
	_game->prepareFrame();
}

void MagicTurnEngine::drawFrame() {
	_gfx->clear();
	_scene->draw(_game->_camera, _game->_stepCount);
	_overlay->draw(*_game);
	_gfx->flipBuffer();
}

bool MagicTurnEngine::isGameFinished() const {
	return _game->_finished;
}

void MagicTurnEngine::syncSoundSettings() {
	Engine::syncSoundSettings();
	if (_game)
		_game->_subtitles = ConfMan.getBool("subtitles");
}

void MagicTurnEngine::applyGameSettings() {
	_game->_invertY = ConfMan.getBool("invert_y");
}

void MagicTurnEngine::pauseEngineIntern(bool pause) {
	Engine::pauseEngineIntern(pause);
	if (!_gfx) {
		// This method may be called before the engine is fully initialized
		return;
	}

	_system->lockMouse(!pause);
	if (!pause) {
		// The user may have released the keys or resized the window while the engine was paused
		_input = Input();
		_pressedKeys.clear();
		_gfx->computeScreenViewport();
		_ignoreElapsedTime = true;
	}
}

bool MagicTurnEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	// The thumbnail needs a frame
	return _game->_frameCount > 0;
}

Common::Error MagicTurnEngine::syncGame(Common::Serializer &s) {
	if (!s.syncVersion(kSavegameVersion))
		return Common::Error(Common::kReadingFailed, _("Saved game was created with a newer version of ScummVM. Unable to load."));
	// The first version of the format does not tell which release of the game it comes from
	if (!_game->_script.syncCodeSize(s, 2))
		return Common::Error(Common::kReadingFailed, _("This saved game was created with a different version of the game, unable to load it"));
	_game->syncGame(s);
	return Common::kNoError;
}

static uint32 computeChecksum(const byte *data, uint32 size) {
	return Common::CRC32().crcFast(data, size);
}

// The data is stored with its size and its checksum, so that a damaged savegame can be refused before changing the game
Common::Error MagicTurnEngine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	Common::MemoryWriteStreamDynamic data(DisposeAfterUse::YES);
	Common::Serializer s(nullptr, &data);
	const Common::Error error = syncGame(s);
	if (error.getCode() != Common::kNoError)
		return error;

	// With some sizes the beginning of the file would look like the one of a compressed file
	const uint kAlignment = 16;
	while (data.size() % kAlignment)
		data.writeByte(0);

	stream->writeUint32LE(data.size());
	stream->writeUint32LE(computeChecksum(data.getData(), data.size()));
	stream->write(data.getData(), data.size());
	return stream->err() ? Common::kWritingFailed : Common::kNoError;
}

Common::Error MagicTurnEngine::loadGameStream(Common::SeekableReadStream *stream) {
	const uint32 kMaxSize = 1024 * 1024;
	const uint32 size = stream->readUint32LE();
	const uint32 checksum = stream->readUint32LE();
	if (stream->eos() || stream->err() || size == 0 || size > kMaxSize)
		return Common::kReadingFailed;
	Common::Array<byte> data(size);
	if (stream->read(data.data(), size) != size || computeChecksum(data.data(), size) != checksum)
		return Common::kReadingFailed;

	Common::MemoryReadStream dataStream(data.data(), size);
	Common::Serializer s(&dataStream, nullptr);
	const Common::Error error = syncGame(s);
	if (error.getCode() != Common::kNoError)
		return error;
	if (dataStream.eos())
		return Common::kReadingFailed;

	// Prepare the first frame, without running any step
	_ignoreElapsedTime = true;
	updateGame();
	return Common::kNoError;
}

void MagicTurnEngine::drawThumbnail(Graphics::Surface &thumbnail) {
	// The screen may already contain the menu
	drawFrame();
	typedef Common::ScopedPtr<Graphics::Surface, Graphics::SurfaceDeleter> SurfacePtr;
	SurfacePtr screenshot(_gfx->getScreenshot());
	SurfacePtr scaledScreenshot(screenshot->scale(kThumbnailWidth, kThumbnailHeight2, true));
	scaledScreenshot->convertToInPlace(Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0));
	thumbnail.copyFrom(*scaledScreenshot);
}

} // End of namespace MagicTurn
