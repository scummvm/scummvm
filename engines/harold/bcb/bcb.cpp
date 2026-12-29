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

#include "harold/bcb/bcb.h"
#include "common/config-manager.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "engines/util.h"
#include "graphics/blit.h"
#include "graphics/cursorman.h"
#include "graphics/font.h"
#include "graphics/fonts/ttf.h"
#include "graphics/screen.h"
#include "graphics/sjis.h"
#include "graphics/surface.h"
#include "harold/bcb/debugger.h"
#include "harold/bcb/cinema.h"
#include "harold/bcb/script.h"
#include "harold/bcb/static_data.h"
#include "video/avi_decoder.h"

namespace BCB {

GameScreen::GameScreen() {
	if (_display.w > 640)
		_display.clear(_display.format.RGBToColor(0, 0, 0));
	setWide(false);
}

void GameScreen::setWide(bool wide) {
	const int margin = wide ? 0 : (_display.w - 640) / 2;
	const Common::Rect view(margin, 0, _display.w - margin, _display.h);
	if (w == view.width())
		return;

	create(_display, view);
	_clearMargins = margin != 0;
}

void GameScreen::copyRevealLine(const Graphics::Surface &source, int y) {
	const int margin = getOffsetFromOwner().x;
	const int width = MIN<int>(source.w, w);
	Graphics::Surface &dst = *_display.surfacePtr();
	if (margin) {
		const uint32 black = format.RGBToColor(0, 0, 0);
		dst.hLine(0, y, margin - 1, black);
		dst.hLine(margin + w, y, dst.w - 1, black);
		_clearMargins = false;
	}
	dst.copyRectToSurface(source.getBasePtr(0, y), source.pitch, margin, y, width, 1);
	_display.addDirtyRect(Common::Rect(0, y, dst.w, y + 1));
}

void GameScreen::update() {
	if (_clearMargins) {
		const int margin = getOffsetFromOwner().x;
		const uint32 black = format.RGBToColor(0, 0, 0);
		_display.fillRect(Common::Rect(0, 0, margin, h), black);
		_display.fillRect(Common::Rect(margin + w, 0, _display.w, h), black);
		_clearMargins = false;
	}
	_display.update();
}

#ifdef USE_FREETYPE2
static const int kCaptionTextNativeCharacterHeight = 18;
static const int kOwnerDrawUiTextNativeCharacterHeight = 16;

static Graphics::Font *loadLocalizedCjkFont(Common::Language language, int size, Graphics::TTFSizeMode sizeMode) {
	if (language == Common::KO_KOR) {
		Graphics::Font *font = Graphics::loadTTFFontFromArchive("NotoSansKR-Regular.otf", size, sizeMode, 0, 0, Graphics::kTTFRenderModeNormal);
		if (font)
			return font;
		font = Graphics::loadTTFFontFromArchive("NotoSansJP-Regular.otf", size, sizeMode, 0, 0, Graphics::kTTFRenderModeNormal);
		if (font)
			return font;
		return Graphics::loadTTFFontFromArchive("VL-Gothic-Regular.ttf", size, sizeMode, 0, 0, Graphics::kTTFRenderModeNormal);
	}

	Graphics::Font *font = Graphics::loadTTFFontFromArchive("VL-Gothic-Regular.ttf", size, sizeMode, 0, 0, Graphics::kTTFRenderModeNormal);
	if (font)
		return font;
	return Graphics::loadTTFFontFromArchive("NotoSansJP-Regular.otf", size, sizeMode, 0, 0, Graphics::kTTFRenderModeNormal);
}

static Graphics::Font *loadLocalizedOwnerDrawFont(Common::Language language) {
	if (language == Common::KO_KOR) {
		Graphics::Font *font = Graphics::loadTTFFontFromArchive("NotoSansKR-Regular.otf", kOwnerDrawUiTextNativeCharacterHeight, Graphics::kTTFSizeModeCharacter, 0, 0, Graphics::kTTFRenderModeNormal);
		if (font)
			return font;
	}

	Graphics::Font *font = Graphics::loadTTFFontFromArchive("NotoSansJP-Regular.otf", kOwnerDrawUiTextNativeCharacterHeight, Graphics::kTTFSizeModeCharacter, 0, 0, Graphics::kTTFRenderModeNormal);
	if (font)
		return font;
	return Graphics::loadTTFFontFromArchive("VL-Gothic-Regular.ttf", kOwnerDrawUiTextNativeCharacterHeight, Graphics::kTTFSizeModeCharacter, 0, 0, Graphics::kTTFRenderModeNormal);
}
#endif

void BCBEngine::loadFonts() {
#ifdef USE_FREETYPE2
	_captionTextFont = loadLocalizedCjkFont(_gameDescription->desc.language, kCaptionTextNativeCharacterHeight, Graphics::kTTFSizeModeCharacter);
	_captionHighResFont = loadLocalizedCjkFont(_gameDescription->desc.language, kCaptionTextNativeCharacterHeight * 4, Graphics::kTTFSizeModeCharacter);
	if (_cinematicLayout)
		_clockFont = Graphics::loadTTFFontFromArchive("LiberationSans-Bold.ttf", 18, Graphics::kTTFSizeModeCharacter, 96);
	_subtitleFont = Graphics::loadTTFFontFromArchive("LiberationSans-Regular.ttf", 14, Graphics::kTTFSizeModeCharacter, 96);
	_subtitleHighResFont = Graphics::loadTTFFontFromArchive("LiberationSans-Regular.ttf", 14 * 4, Graphics::kTTFSizeModeCharacter, 96);
	const bool cjk = _subtitleLanguage == "ja" || _subtitleLanguage == "ko" || _subtitleLanguage.hasPrefix("zh");
	_useLiberationSansForSrt = !cjk && _subtitleFont && _subtitleHighResFont;
	_gameOverTextFont = loadLocalizedCjkFont(_gameDescription->desc.language, 20, Graphics::kTTFSizeModeCell);
	_ownerDrawUiTextFont = loadLocalizedOwnerDrawFont(_gameDescription->desc.language);
#endif
}

BCBEngine::BCBEngine(OSystem *syst, const HaroldGameDescription *desc)
	: Engine(syst),
	  _gameDescription(desc) {
}

BCBEngine::~BCBEngine() {
	_gameplayThumbnail.free();
	stopActiveMovie();
	delete _cinemaMenu;
	if (_engineDataAvailable)
		SearchMan.remove("data");
	delete _screen;
	if (_uiBitmap) {
		_uiBitmap->free();
		delete _uiBitmap;
	}
	if (_mapBitmap) {
		_mapBitmap->free();
		delete _mapBitmap;
	}
	if (_chipBitmap) {
		_chipBitmap->free();
		delete _chipBitmap;
	}
	if (_computerBitmap) {
		_computerBitmap->free();
		delete _computerBitmap;
	}
	delete _mapMoveVideo;
	delete _sceneIdleVideo;
	delete _gameOverVideo;
	freeSceneChoiceBacking();
	if (_computerDetailBacking) {
		_computerDetailBacking->free();
		delete _computerDetailBacking;
	}
	delete _sjisFont;
	delete _captionTextFont;
	delete _captionHighResFont;
	delete _clockFont;
	delete _subtitleFont;
	delete _subtitleHighResFont;
	delete _gameOverTextFont;
	delete _ownerDrawUiTextFont;
	if (_titleBitmap) {
		_titleBitmap->free();
		delete _titleBitmap;
	}
	stopMenuBackgroundMusic();
}

Common::Error BCBEngine::run() {
	const Graphics::PixelFormat screenFormat = Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24);

	setDebugger(new Debugger(this));

	if (!initializeSearchPaths())
		return Common::kPathDoesNotExist;

	_cinematicLayout = ConfMan.hasKey("bcb_cinematic_layout") && ConfMan.getBool("bcb_cinematic_layout");
	const Common::String languageCode = ConfMan.get("bcb_text_language");
	if (!languageCode.empty() && !loadTranslationPackage(Common::FSNode(ConfMan.getPath("path")), languageCode, _textTranslation))
		warning("BCB: Translation package '%s' is unavailable; using original text", languageCode.c_str());
	initializeSubtitleSearchPaths();

	initGraphics(_cinematicLayout ? 854 : 640, 480, &screenFormat);
	_screen = new GameScreen();
	CursorMan.lock(false);
	CursorMan.setDefaultArrowCursor();
	CursorMan.showMouse(true);
	_screen->update();
	_lastCursorRefreshMillis = g_system->getMillis();
	_lastMouseActivityMillis = _lastCursorRefreshMillis;
	_sjisFont = Graphics::FontSJIS::createFont();
	loadFonts();
	if (!_sjisFont && !_captionTextFont && !_gameOverTextFont && !_ownerDrawUiTextFont)
		warning("BCBEngine::run(): No CJK font available; captions and choice text will not render");

	if (!loadScriptData())
		return Common::kReadingFailed;

	const Common::Error textError = loadOriginalText();
	if (textError.getCode() != Common::kNoError)
		return textError;

	resetGameState();

	if (!showInitialLogoScreen())
		return Common::kReadingFailed;

	if (_cinematicLayout) {
		getUiBitmap("16mmap.bmp");
		getUiBitmap("16mchip.bmp");
	}

	mainLoop();
	return Common::kNoError;
}

void BCBEngine::clearDisplayAndResetState() {
	_currentDisplayState = kDisplayTitle;
	stateDword(kStateRequiredDiscIndex) = 0;
	stopSceneIdleMovie();
	stopMapMoveMovie();
	restoreActiveCaptionBackingRect();
	freeSceneChoiceBacking();
	_sceneChoiceActive = false;
	_mapControlsActive = false;

	Graphics::Surface *screen = _screen->surfacePtr();
	if (screen) {
		const uint32 black = screen->format.RGBToColor(0, 0, 0);
		screen->fillRect(Common::Rect(0, 0, 640, 480), black);
		_screen->markAllDirty();
	}
	_screen->update();
}

void BCBEngine::processGameStateDispatcher(bool runScriptBeforeDispatch) {
	_screen->setWide(false);
	_scriptStopFlag = false;

	while (!shouldQuit() && !_scriptStopFlag) {
		checkCurrentMediaPathReady();
		if (_scriptStopFlag)
			return;
		if (showPendingStillImageScreen())
			return;

		if (processPendingMovieRequest())
			return;

		if (runScriptBeforeDispatch)
			executeCurrentScriptSequence();

		if (_scriptStopFlag)
			return;

		const uint32 control = stateDword(kStateDispatcherControlCode);
		if (dispatchGameStateControlCode(control))
			return;
		if (!runScriptBeforeDispatch) {
			warning("BCB: Cannot resume dispatcher control %u", control);
			return;
		}
	}
}

bool BCBEngine::dispatchGameStateControlCode(uint32 dispatcherControlCode) {
	switch (dispatcherControlCode) {
	case 0:
		return false;
	case 1:
		return showActiveSceneChoiceControls();
	case 2:
		return dispatchMapMoveControls();
	case 3:
		return dispatchComputerMainControls();
	case 4:
		return dispatchComputerDetailControls();
	case 5:
		return dispatchGameOverScreen();
	case 6:
		return dispatchEndingStillDisplayState();
	default:
		warning("BCBEngine::dispatchGameStateControlCode(): Unhandled dispatcher control code %u", dispatcherControlCode);
		_scriptStopFlag = true;
		return true;
	}
}

Common::Rect BCBEngine::cinematicBounds(int width, int height) const {
	const int w = MIN<int>(_screen->w, _screen->h * width / height);
	const int h = MIN<int>(_screen->h, _screen->w * height / width);
	Common::Rect rect(w, h);
	rect.moveTo((_screen->w - w) / 2, (_screen->h - h) / 2);
	return rect;
}

void BCBEngine::drawCinematicFrame(const Graphics::Surface &frame, const Common::Rect &rect) {
	Graphics::Surface &screen = *_screen->surfacePtr();
	Graphics::scaleBlitBilinear((byte *)screen.getBasePtr(rect.left, rect.top), (const byte *)frame.getPixels(),
		screen.pitch, frame.pitch, rect.width(), rect.height(), frame.w, frame.h, screen.format);
	_screen->addDirtyRect(rect);
}

void BCBEngine::mainLoop() {
	while (!shouldQuit()) {
		restoreNavigationFocus();
		bool screenUpdated = false;

		if (!pollEvents())
			return;

		if (_currentDisplayState == kDisplayLogo) {
			const uint32 now = g_system->getMillis();
			while (now - _lastTimerTick >= 50 && _currentDisplayState == kDisplayLogo) {
				_lastTimerTick += 50;
				++_initialLogoElapsedTimerTicks;
				if (_initialLogoElapsedTimerTicks > 0x3c)
					transitionFromLogoToTitle();
			}
		} else if (_currentDisplayState == kDisplayScene && !_activeMovieVideo && !_sceneIdleVideo) {
			const uint32 now = g_system->getMillis();
			while (now - _lastTimerTick >= 50 && _currentDisplayState == kDisplayScene && !_activeMovieVideo && !_sceneIdleVideo) {
				_lastTimerTick += 50;
				++_sceneIdleMovieTimerTicks;
				if (_sceneIdleMovieTimerTicks > 200)
					startSceneIdleMovie();
			}
		} else if (_currentDisplayState == kDisplayStill) {
			const uint32 now = g_system->getMillis();
			while (now - _lastTimerTick >= 50 && _currentDisplayState == kDisplayStill) {
				_lastTimerTick += 50;
				++_pendingStillElapsedTimerTicks;
				if (kStillImageDurationTicks[_pendingStillDurationIndex] < _pendingStillElapsedTimerTicks)
					completePendingStillImageScreen();
			}
		} else if (_currentDisplayState == kDisplayGameOver) {
			const uint32 now = g_system->getMillis();
			while (now - _lastTimerTick >= 50 && _currentDisplayState == kDisplayGameOver) {
				_lastTimerTick += 50;
				++_gameOverElapsedTimerTicks;
				if (stateDword(kStateClearDisplayBeforeMediaCheckFlag) != 0 || _gameOverElapsedTimerTicks > 300) {
					resetGameState();
					showTitleScreen();
					startMenuBackgroundMusic();
				}
			}
		}

		updateMenuBackgroundMusic();

		if (_sceneIdleVideo && !_sceneIdleVideo->isPaused()) {
			if (_sceneIdleVideo->endOfVideo()) {
				_sceneIdleVideo->stop();
				_sceneIdleVideo->rewind();
				_sceneIdleVideo->decodeNextFrame();
				_sceneIdleVideo->start();
			}

			if (_sceneIdleVideo->needsUpdate()) {
				const Graphics::Surface *frame = _sceneIdleVideo->decodeNextFrame();
				if (frame && !_cinematicLayout) {
					_screen->copyRectToSurface(frame->getPixels(), frame->pitch, 0x10, 0x30, frame->w, frame->h);
					_screen->update();
					screenUpdated = true;
				}
			}
		}

		if (_mapMoveVideo) {
			if (_mapMoveVideo->endOfVideo()) {
				_mapMoveVideo->stop();
				_mapMoveVideo->rewind();
				_mapMoveVideo->decodeNextFrame();
				_mapMoveVideo->start();
			}

			if (_mapMoveVideo->needsUpdate())
				_mapMoveVideo->decodeNextFrame();
		}

		if (_gameOverVideo) {
			if (_gameOverVideo->needsUpdate())
				_gameOverVideo->decodeNextFrame();
			if (_gameOverVideo->endOfVideo())
				stopGameOverMusic();
		}

		if (_activeMovieVideo && !_activeMoviePaused) {
			bool movieUpdated = false;
			if (_activeMovieVideo->needsUpdate()) {
				const Graphics::Surface *frame = _activeMovieVideo->decodeNextFrame();
				if (frame) {
					if (!_cinematicFrame.isEmpty()) {
						drawCinematicFrame(*frame, _cinematicFrame);
					} else {
						const Common::Point moviePosition = getActiveMoviePosition();
						_screen->copyRectToSurface(frame->getPixels(), frame->pitch, moviePosition.x, moviePosition.y, frame->w, frame->h);
					}
					movieUpdated = true;
				}
			}
			if (drawTimedVideoTextOverlay())
				movieUpdated = true;
			if (movieUpdated) {
				updateMovieScreen();
				screenUpdated = true;
			}

			if (_activeMovieVideo->endOfVideo())
				finishActiveMovie(false);
		}

		serviceCursorRefresh(screenUpdated);

		delayWithEventPolling(10);
	}
}

} // End of namespace BCB
