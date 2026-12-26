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

#include "audio/audiostream.h"
#include "audio/decoders/mac_snd.h"
#include "audio/decoders/wave.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "graphics/cursorman.h"
#include "graphics/screen.h"
#include "graphics/surface.h"
#include "harold/bcb/bcb.h"
#include "harold/bcb/script.h"
#include "harold/bcb/static_data.h"
#include "video/avi_decoder.h"

namespace BCB {

bool BCBEngine::playNumberedMovie(int movieId, bool blankScreenMovie) {
	stopSceneIdleMovie();
	stopMapMoveMovie();
	stopActiveMovie();
	_sceneChoiceActive = false;
	_mapControlsActive = false;

	const Common::String movieName = Common::String::format("mov%04d.avi", movieId);
	Common::SeekableReadStream *stream = createMovieReadStream(movieId);
	if (!stream) {
		warning("BCBEngine::playNumberedMovie(): Missing %s", movieName.c_str());
		stream = createMovieReadStream(0);
	}
	if (!stream)
		return false;

	_activeMovieVideo = new Video::AVIDecoder();
	_activeMovieVideo->setSoundType(Audio::Mixer::kSFXSoundType);
	if (!_activeMovieVideo->loadStream(stream)) {
		warning("BCB: Cannot decode movie %d", movieId);
		delete _activeMovieVideo;
		_activeMovieVideo = nullptr;
		return false;
	}

	_activeMovieOnBlankScreen = blankScreenMovie || stateDword(kStateClearDisplayBeforeMediaCheckFlag) != 0;
	loadTimedCaptionRecord(movieId);
	_activeMovieVideo->setOutputPixelFormat(g_system->getScreenFormat());
	_activeMovieVideo->start();
	_activeMoviePaused = false;

	if (_cinematicLayout && _activeMovieVideo->getWidth() && _activeMovieVideo->getHeight()) {
		const int w = _activeMovieVideo->getWidth();
		const int h = _activeMovieVideo->getHeight();
		const int width = MIN(640, 360 * w / h);
		const int height = MIN(360, 640 * h / w);
		_cinematicFrame = Common::Rect(width, height);
		_cinematicFrame.moveTo((640 - width) / 2, (480 - height) / 2);
		if (_currentDisplayState != kDisplayScene)
			_movieBacking.copyFrom(*_screen->surfacePtr());
		_screen->fillRect(Common::Rect(640, 480), g_system->getScreenFormat().RGBToColor(0, 0, 0));
		_screen->update();
		_activeMovieOnBlankScreen = true;
	}
	if (blankScreenMovie || _currentDisplayState == kDisplayTitle || !_cinematicFrame.isEmpty()) {
		_activeMovieCursorWasVisible = CursorMan.showMouse(false);
		_activeMovieCursorHidden = true;
	}
	drawMovieControlStrip();
	return true;
}

Common::Point BCBEngine::getActiveMoviePosition() const {
	if (_currentDisplayState == kDisplayTitle)
		return Common::Point(0x78, 0x64);
	if (_currentDisplayState == kDisplayMapReplay)
		return Common::Point(0x78, 0x38);
	return Common::Point(0x10, 0x30);
}

bool BCBEngine::shouldDrawMovieControlStrip() const {
	return !_activeMovieOnBlankScreen && (_currentDisplayState == kDisplayScene || _currentDisplayState == kDisplaySceneReplay || _currentDisplayState == kDisplayMapReplay);
}

void BCBEngine::drawMapSubmodeMovieBackdrop(bool present) {
	const Graphics::Surface *map = getUiBitmap("16mmap.bmp");
	if (map) {
		const Common::Rect sourceRect(kMapSubmodeMovieBackdropSourceX, kMapSubmodeMovieBackdropSourceY,
			kMapSubmodeMovieBackdropSourceX + 0x1a4, kMapSubmodeMovieBackdropSourceY + 0x11e);
		if (sourceRect.right <= map->w && sourceRect.bottom <= map->h)
			_screen->copyRectToSurface(map->getBasePtr(sourceRect.left, sourceRect.top), map->pitch,
				kMapSubmodeMovieBackdropRect.left, kMapSubmodeMovieBackdropRect.top,
				sourceRect.width(), sourceRect.height());
	} else {
		Graphics::Surface *screen = _screen->surfacePtr();
		if (!screen)
			return;

		const uint32 backingColor = screen->format.RGBToColor(0, 0, 0);
		_screen->fillRect(kMapSubmodeMciControlHitRect, backingColor);
	}

	if (present)
		_screen->update();
}

void BCBEngine::drawMovieControlStrip(int sourceX, bool present) {
	if (!shouldDrawMovieControlStrip())
		return;

	const Graphics::Surface *chip = getUiBitmap("16mchip.bmp");
	if (chip) {
		if (sourceX + 0x98 <= chip->w && 0xe0 + 0x30 <= chip->h)
			_screen->copyRectToSurface(chip->getBasePtr(sourceX, 0xe0), chip->pitch, 0x104, 0x199, 0x98, 0x30);
		if (present)
			_screen->update();
	}
}

void BCBEngine::drawSceneChoiceControlStrip(int sourceX, bool present) {
	const Graphics::Surface *chip = getUiBitmap("16mchip.bmp");
	if (chip) {
		if (sourceX + 0x98 <= chip->w && 0xb0 + 0x30 <= chip->h)
			_screen->copyRectToSurface(chip->getBasePtr(sourceX, 0xb0), chip->pitch, 0x104, 0x199, 0x98, 0x30);
		if (present)
			_screen->update();
	}
}

void BCBEngine::processQueuedMovieSequence() {
	const int movieHistoryCount = stateDword(kStateMovieHistoryCount);
	while (_queuedMoviePlaybackIndex < movieHistoryCount) {
		const int movieId = stateDword(kStateMovieHistory + _queuedMoviePlaybackIndex * 4);
		++_queuedMoviePlaybackIndex;
		if (playNumberedMovie(movieId))
			return;
	}

	if (_previousDisplayStateBeforeSystem == kDisplayScene) {
		drawSceneChoiceControlStrip();
	} else if (_previousDisplayStateBeforeSystem == kDisplayMap) {
		Graphics::Surface *map = loadBitmap("16mmap.bmp");
		if (map) {
			applyPendingClockTickDelta();
			renderClockAndChipToSurface(*map, 0, stateDword(kStateGameClockTicks));
			composeMapControlsToSurface(*map, *map);
			_screen->copyRectToSurface(map->getPixels(), map->pitch, 0, 0, MIN<int>(map->w, 640), MIN<int>(map->h, 480));
			map->free();
			delete map;
		}
		drawSceneChoiceControlStrip(0, false);
		_screen->update();
	}

	processGameStateDispatcher(false);
}

void BCBEngine::stopActiveMovie() {
	if (_activeMovieCursorHidden) {
		CursorMan.showMouse(_activeMovieCursorWasVisible);
		_activeMovieCursorHidden = false;
	}
	if (!_activeMovieVideo)
		return;

	clearControlFocus(false);
	if (!_activeCaptionBackingRect.isEmpty())
		restoreActiveCaptionBackingRect();
	if (!_cinematicFrame.isEmpty()) {
		if (_movieBacking.getPixels()) {
			_screen->copyRectToSurface(_movieBacking.getPixels(), _movieBacking.pitch, 0, 0, _movieBacking.w, _movieBacking.h);
			_movieBacking.free();
		}
		_cinematicFrame = Common::Rect();
	}
	_activeMovieVideo->stop();
	delete _activeMovieVideo;
	_activeMovieVideo = nullptr;
	_activeMovieOnBlankScreen = false;
	_activeMoviePaused = false;
}

void BCBEngine::finishActiveMovie(bool skipped) {
	if (!_activeMovieVideo)
		return;

	stopActiveMovie();
	if (skipped)
		playUiSound();

	if (_currentDisplayState == kDisplaySceneReplay || _currentDisplayState == kDisplayMapReplay) {
		processQueuedMovieSequence();
		return;
	}
	if (_currentDisplayState == kDisplayScene)
		drawMainSceneScreen(false);
	else if (_currentDisplayState == kDisplayMap)
		drawClockAndChipIndicator();
	processGameStateDispatcher(true);
}

bool BCBEngine::processPendingMovieRequest() {
	const int movieId = stateDword(kStateMovieToPlayId);
	if (movieId == 0)
		return false;

	stateDword(kStateMovieToPlayId) = 0;
	if (!playNumberedMovie(movieId))
		return false;

	uint32 &movieHistoryCount = stateDword(kStateMovieHistoryCount);
	stateDword(kStateMovieHistory + MIN<uint32>(movieHistoryCount, 15) * 4) = movieId;
	if (movieHistoryCount < 15)
		++movieHistoryCount;

	return true;
}

void BCBEngine::playUiSound() {
	Audio::SeekableAudioStream *sound = nullptr;
	if (Common::SeekableReadStream *wav = createProgramReadStream("se.wav"))
		sound = Audio::makeWAVStream(wav, DisposeAfterUse::YES);
	else if (_macApplication.hasResFork()) {
		if (Common::SeekableReadStream *snd = _macApplication.getResource(MKTAG('s', 'n', 'd', ' '), 128))
			sound = Audio::makeMacSndStream(snd, DisposeAfterUse::YES);
	}
	if (sound)
		_mixer->playStream(Audio::Mixer::kSFXSoundType, &_uiSoundHandle, sound, -1, Audio::Mixer::kMaxChannelVolume);
}

void BCBEngine::startMenuBackgroundMusic() {
	stopMenuBackgroundMusic();

	Common::SeekableReadStream *stream = createDiscReadStream(1, "bgm/system.avi");
	if (!stream)
		return;

	_menuBackgroundVideo = new Video::AVIDecoder();
	_menuBackgroundVideo->setSoundType(Audio::Mixer::kMusicSoundType);
	if (!_menuBackgroundVideo->loadStream(stream)) {
		delete _menuBackgroundVideo;
		_menuBackgroundVideo = nullptr;
		return;
	}

	_menuBackgroundVideo->decodeNextFrame();
	_menuBackgroundVideo->start();
}

void BCBEngine::updateMenuBackgroundMusic() {
	if (!_menuBackgroundVideo)
		return;
	if (_menuBackgroundVideo->endOfVideo()) {
		_menuBackgroundVideo->stop();
		_menuBackgroundVideo->rewind();
		_menuBackgroundVideo->decodeNextFrame();
		_menuBackgroundVideo->start();
	}
	if (_menuBackgroundVideo->needsUpdate())
		_menuBackgroundVideo->decodeNextFrame();
}

void BCBEngine::stopMenuBackgroundMusic() {
	if (_menuBackgroundVideo) {
		delete _menuBackgroundVideo;
		_menuBackgroundVideo = nullptr;
	}
}

void BCBEngine::startGameOverMusic() {
	stopGameOverMusic();

	Common::SeekableReadStream *stream = createActiveDiscReadStream("bgm/gameover.avi");
	if (!stream) {
		warning("BCBEngine::startGameOverMusic(): Missing gameover.avi for active media disc %d", _activeMediaDiscNumber);
		return;
	}

	_gameOverVideo = new Video::AVIDecoder();
	_gameOverVideo->setSoundType(Audio::Mixer::kMusicSoundType);
	if (!_gameOverVideo->loadStream(stream)) {
		warning("BCBEngine::startGameOverMusic(): Could not load gameover.avi");
		delete _gameOverVideo;
		_gameOverVideo = nullptr;
		return;
	}

	_gameOverVideo->decodeNextFrame();
	_gameOverVideo->start();
}

void BCBEngine::stopGameOverMusic() {
	if (!_gameOverVideo)
		return;

	_gameOverVideo->stop();
	delete _gameOverVideo;
	_gameOverVideo = nullptr;
}

void BCBEngine::startSceneIdleMovie() {
	if (_sceneIdleVideo || _activeMovieVideo || _currentDisplayState != kDisplayScene)
		return;

	const char *idleMoviePath = stateDword(kStateMainSceneNightFlag) != 0 ? "bgm/night.avi" : "bgm/day.avi";
	Common::SeekableReadStream *stream = nullptr;
	for (int discNumber = 1; discNumber <= 5 && !stream; ++discNumber)
		stream = createDiscReadStream(discNumber, idleMoviePath);
	if (!stream)
		return;

	_sceneIdleVideo = new Video::AVIDecoder();
	_sceneIdleVideo->setSoundType(Audio::Mixer::kMusicSoundType);
	if (!_sceneIdleVideo->loadStream(stream)) {
		delete _sceneIdleVideo;
		_sceneIdleVideo = nullptr;
		return;
	}

	_sceneIdleVideo->setOutputPixelFormat(g_system->getScreenFormat());
	_sceneIdleVideo->start();
	_sceneIdleMovieTimerTicks = 0;
}

void BCBEngine::stopSceneIdleMovie() {
	if (!_sceneIdleVideo)
		return;

	_sceneIdleVideo->stop();
	delete _sceneIdleVideo;
	_sceneIdleVideo = nullptr;
}

} // End of namespace BCB
