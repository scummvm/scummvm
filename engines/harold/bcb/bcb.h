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

#ifndef BCB_H
#define BCB_H

#include "audio/mixer.h"
#include "common/archive.h"
#include "common/array.h"
#include "common/events.h"
#include "common/fs.h"
#include "common/macresman.h"
#include "common/rect.h"
#include "common/str-enc.h"
#include "common/ustr.h"
#include "engines/engine.h"
#include "graphics/screen.h"
#include "graphics/surface.h"
#include "harold/bcb/captions.h"
#include "harold/bcb/text_renderer.h"
#include "harold/bcb/translation.h"
#include "harold/bcb/ui.h"
#include "harold/detection.h"

namespace Graphics {
class Font;
class FontSJIS;
} // namespace Graphics

namespace Video {
class AVIDecoder;
}

namespace BCB {

enum {
	kBCBDebugGeneral = 1
};

enum DisplayState {
	kDisplayTitle,
	kDisplayScene,
	kDisplayMap,
	kDisplaySystem,
	kDisplayComputer,
	kDisplayComputerDetail,
	kDisplayStill,
	kDisplaySceneReplay,
	kDisplayMapReplay,
	kDisplayGameOver,
	kDisplayLogo
};

enum BCBAction {
	kBCBActionInteract,
	kBCBActionEscape,
	kBCBActionSkip,
	kBCBActionPause,
	kBCBActionUp,
	kBCBActionDown,
	kBCBActionLeft,
	kBCBActionRight,
	kBCBActionSelect,
	kBCBActionChoice1,
	kBCBActionChoice2,
	kBCBActionChoice3,
	kBCBActionChoice4,
	kBCBActionChoice5,
	kBCBActionChoice6,
	kBCBActionChoice7,
	kBCBActionChoice8,
	kBCBActionChoice9
};

class Debugger;
class CinemaViewer;

class GameScreen : public Graphics::ManagedSurface {
public:
	GameScreen();
	void setWide(bool wide);
	void copyRevealLine(const Graphics::Surface &source, int y);
	void update();

private:
	Graphics::Screen _display;
	bool _clearMargins = false;
};

class BCBEngine : public Engine {
	friend class Debugger;
	friend class CinemaViewer;

public:
	BCBEngine(OSystem *syst, const HaroldGameDescription *desc);
	~BCBEngine();

	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;
	Common::Error loadGameState(int slot) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error saveGameState(int slot, const Common::String &desc, bool isAutosave = false) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveAutosaveCurrently() override;
	const Graphics::Surface &getGameplayThumbnail() const { return _gameplayThumbnail; }

private:
	void runCinemaViewer();
	void pauseEngineIntern(bool paused) override;
	void loadFonts();
	bool initializeSearchPaths();
	bool showInitialLogoScreen();
	bool showTitleScreen();
	bool transitionFromLogoToTitle();
	bool startNewGameFromTitle();
	bool playNumberedMovie(int movieId, bool blankScreenMovie = false);
	Common::SeekableReadStream *createMovieReadStream(int movieId);
	void stopActiveMovie();
	void playUiSound();
	void startMenuBackgroundMusic();
	void updateMenuBackgroundMusic();
	void stopMenuBackgroundMusic();
	void startGameOverMusic();
	void stopGameOverMusic();
	void startSceneIdleMovie();
	void stopSceneIdleMovie();
	void enterSystemMenu();
	bool showSystemScreen();
	void restoreTitleScreenRegion(const Common::Rect &rect, bool present = true);
	void drawSystemSaveLoadSlots(bool present = true);
	void drawSystemSubmodeButtons(bool present = true);
	void drawSystemSubmodeButton(uint buttonIndex, bool selected, bool present = true);
	void drawSystemWaveVolumeIndicator(bool present = true);
	void syncSystemWaveVolumeFromMixer();
	void applySystemWaveVolume();
	bool handleSystemWaveVolumeClick(const Common::Point &mousePosition);
	bool handleSystemClick(const Common::Point &mousePosition);
	void activateSystemExitButton();
	bool readSaveSlot(int slot, uint32 *state, uint32 *playTime = nullptr);
	bool readSaveSlotHeader(int slot, int &savedDay, int &savedClockTicks);
	void writeContinueState();
	bool showSystemConfirmationDialog(const Common::U32String &message, bool showCancelButton);
	void returnFromSystemMenuToPreviousState();
	bool handleSaveLoadSlotClick(const Common::Point &mousePosition);
	bool openMapMoveMovie();
	void startMapMoveMovie();
	void stopMapMoveMovie();
	void resetGameState();
	void resetTransientRuntimeState();
	bool loadScriptData();
	Common::Error loadOriginalText();
	bool loadByteFile(const char *fileName, Common::Array<byte> &data);
	void processGameStateDispatcher(bool runScriptBeforeDispatch);
	bool dispatchGameStateControlCode(uint32 dispatcherControlCode);
	bool dispatchMapMoveControls();
	bool dispatchComputerMainControls();
	bool dispatchComputerDetailControls();
	bool dispatchGameOverScreen();
	bool dispatchEndingStillDisplayState();
	const Graphics::Surface *getComputerBitmap();
	bool showComputerScreen();
	void drawComputerTabs(int selected);
	void drawComputerChoiceGroupControls();
	void drawComputerConditionalChoiceControls(const ButtonControlRecord *choiceButtonRecords, int firstStateIndex, int stateCount);
	void drawComputerButton(const ButtonControlRecord &sourceButton, const ButtonControlRecord &destButton);
	void drawComputerButtonPressed(const ButtonControlRecord &button, int sourceX, int sourceY);
	void drawComputerDetailButtonNormal(const ButtonControlRecord &button);
	void drawComputerUnavailableMarker(const ButtonControlRecord &destButton);
	void drawXorRectangleBorder(const Common::Rect &rect);
	void processXorRectangleBorderAnimation(bool expand, const Common::Rect &sourceRect, const Common::Rect &targetRect);
	bool showComputerDetailScreen(int compositeIndex);
	Graphics::Surface *loadComputerDetailBitmap(const char *path);
	bool hasMediaDisc(int discNumber) const;
	void checkCurrentMediaPathReady();
	void clearDisplayAndResetState();
	void executeCurrentScriptSequence();
	uint32 executeScriptExpression(uint32 &scriptPc, int &branchTokenSeen);
	bool pushScriptValue(uint32 value);
	uint32 popScriptValue();
	void popScriptOperands(uint32 &leftValue, uint32 &rightValue);
	uint32 dereferenceScriptValue(uint32 value);
	uint32 &scriptOperandDword(uint32 encodedOperand);
	uint32 &stateDword(uint byteOffset);
	uint32 stateDword(uint byteOffset) const;
	bool processPendingMovieRequest();
	void loadTimedCaptionRecord(int movieId);
	void initializeSubtitleSearchPaths();
	bool loadSrtCaptions(SrtCaptions &captions, int movieId, int discNumber) const;
	void loadNextTimedCaptionText();
	bool readTimedCaptionLine(Common::String &line);
	const byte *findAllBinRecordData(const Common::String &recordName, uint32 &recordSize) const;
	bool drawTimedVideoTextOverlay();
	void updateMovieScreen();
	void restoreActiveCaptionBackingRect();
	Common::Rect drawCaption(Graphics::ManagedSurface &target, const Common::String &sjis, const Common::U32String &text, Common::Rect rect, bool srt, bool shadow);
	void drawSjisCaption(Graphics::Surface &surface, const Common::String &sjisText, const Common::Rect &rect, uint32 color);
	void restoreCaptionBackingRect(const Common::Rect &rect);
	Common::Point getActiveMoviePosition() const;
	bool shouldDrawMovieControlStrip() const;
	void drawMapSubmodeMovieBackdrop(bool present = true);
	void drawSceneChoiceControlStrip(int sourceX = 0, bool present = true);
	void drawMovieControlStrip(int sourceX = 0, bool present = true);
	void finishActiveMovie(bool skipped);
	void processQueuedMovieSequence();
	bool isMapButtonEnabled(uint buttonIndex) const;
	void drawMapButtonPressed(uint buttonIndex, bool present = true);
	void composeMapControlsToSurface(Graphics::Surface &surface, const Graphics::Surface &mapArt);
	void drawMapControls(bool present = true);
	bool handleMapControlClick(const Common::Point &mousePosition);
	bool showPendingStillImageScreen();
	void completePendingStillImageScreen();
	bool showMainSceneScreen();
	bool drawMainSceneScreen(bool lineReveal);
	bool showMapScreen();
	bool showActiveSceneChoiceControls();
	ButtonControlRecord sceneChoiceButton(int index) const;
	void drawCinematicClock();
	Common::Rect cinematicBounds(int width, int height) const;
	void drawCinematicFrame(const Graphics::Surface &frame, const Common::Rect &rect);
	void captureSceneChoiceBacking();
	void restoreSceneChoiceBacking(bool present = true);
	void freeSceneChoiceBacking();
	void clearSceneChoiceAfterSelection();
	bool isSceneChoiceButtonVisible(int buttonIndex) const;
	void drawSceneChoiceButtons(int sceneChoiceUiSetToShowId, bool present = true, int pressedButtonIndex = -1);
	void handleSceneChoiceClick(const Common::Point &mousePosition);
	void handleSceneChoiceSelection(int buttonIndex);
	bool handleComputerClick(const Common::Point &mousePosition);
	void applyPendingClockTickDelta();
	void notifyGameClockTicksChanged();
	void drawClockAndChipIndicator(bool present = true);
	void drawAnalogClockAndChip(int baseHourOffset, int gameClockTicks, bool present = true);
	void renderClockAndChipToSurface(Graphics::Surface &surface, int baseHourOffset, int gameClockTicks);
	Graphics::Surface *loadBitmap(const char *fileName);
	Graphics::Surface *loadProgramBitmap(const char *fileName);
	const Graphics::Surface *getUiBitmap(const char *fileName);
	Graphics::Surface *loadImageFromStream(Common::SeekableReadStream *stream, const char *fileName) const;
	Graphics::Surface *loadDiscBitmap(const char *relativePath);
	Graphics::Surface *loadDiscBitmapFromAnyDisc(const char *relativePath);
	Common::SeekableReadStream *createProgramReadStream(const char *relativePath);
	Common::SeekableReadStream *createDiscReadStream(int discNumber, const char *relativePath);
	Common::SeekableReadStream *createActiveDiscReadStream(const char *relativePath);
	Common::SeekableReadStream *createDiscImageReadStream(int discNumber, const char *relativePath, Common::String &resolvedPath, bool searchAllDiscs = false);
	void blitScreenWithLineReveal(const Graphics::Surface &surface, bool presentFinalFrame = true);
	void drawTitleButton(uint buttonIndex, bool pressed);
	void handleLeftButtonDown(const Common::Point &mousePosition);
	void handleKeymapperAction(Common::CustomEventType action);
	void handleEscapeAction();
	void handlePauseAction();
	void handleSkipAction();
	void getNavigationControls(Common::Array<Common::Rect> &controls) const;
	void restoreNavigationFocus();
	void handleNavigation(Common::CustomEventType action);
	void focusControl(Common::Rect rect);
	void clearControlFocus(bool present = true);
	void adjustSystemVolume(int delta);
	void handleSceneChoiceKeyboardSelection(int choiceNumber);
	bool parseCheatNumber(const Common::String &text, uint32 &value) const;
	void addCheatTime(int minutes);
	void jumpToCheatSequence(uint sequenceId);
	bool pollInputEvent(Common::Event &event);
	bool pollEvents();
	bool pollEvents(bool handleClicks);
	void serviceCursorRefresh(bool screenUpdated = false);
	void delayWithEventPolling(uint32 millis);
	void delayWithEventPolling(uint32 millis, bool handleClicks);
	Common::U32String translateTextForDisplay(TextTranslationType type, uint primaryId, uint secondaryId, const Common::U32String &originalText, bool *translated = nullptr) const;
	const Common::String &displayString(const Common::String &key) const;
	Common::U32String formatSystemTextForDisplay(const char *key, int arg1) const;
	Common::U32String formatSystemClockTextForDisplay(const char *key, int slot, int savedDay, int savedClockTicks) const;
	void mainLoop();

	const HaroldGameDescription *_gameDescription;
	GameScreen *_screen = nullptr;
	Graphics::ManagedSurface _cinematicCaption;
	Graphics::ManagedSurface _captionBacking;
	bool _cinematicLayout = false;
	Common::Rect _cinematicFrame;
	Graphics::ManagedSurface _movieBacking;
	Common::SearchSet _programFiles;
	Common::SearchSet _discFiles[5];
	Common::SearchSet _sharedImages;
	Common::Array<byte> _scriptData;
	Common::Array<byte> _locationTableData;
	Common::Array<byte> _locationTimingData;
	Common::Array<byte> _allBinData;
	Common::Array<byte> _timedCaptionRecordData;
	SrtCaptions _movieSrt;
	bool _movieSrtLoaded = false;
	Common::String _subtitleLanguage;
	bool _allowNativeCaptions = false;
	Common::SearchSet _standaloneSubtitleSources;
	CaptionRenderer _captionRenderer;
	Common::Array<Common::Array<Common::U32String>> _sceneChoiceText;
	Common::CodePage _captionEncoding = Common::kWindows932;
	Common::Array<Common::String> _mapButtonTextSjis;
	Common::Array<Common::U32String> _mapButtonText;
	Common::Array<Common::U32String> _gameOverText;
	TextStringTable _originalStrings;
	TextTranslationData _textTranslation;
	Graphics::FontSJIS *_sjisFont = nullptr;
	const Graphics::Font *_captionTextFont = nullptr;
	const Graphics::Font *_captionHighResFont = nullptr;
	const Graphics::Font *_clockFont = nullptr;
	const Graphics::Font *_subtitleFont = nullptr;
	const Graphics::Font *_subtitleHighResFont = nullptr;
	bool _useLiberationSansForSrt = false;
	const Graphics::Font *_gameOverTextFont = nullptr;
	const Graphics::Font *_ownerDrawUiTextFont = nullptr;
	Video::AVIDecoder *_menuBackgroundVideo = nullptr;
	Video::AVIDecoder *_gameOverVideo = nullptr;
	Video::AVIDecoder *_sceneIdleVideo = nullptr;
	Video::AVIDecoder *_mapMoveVideo = nullptr;
	Video::AVIDecoder *_activeMovieVideo = nullptr;
	Graphics::Surface *_titleBitmap = nullptr;
	CinemaViewer *_cinemaViewer = nullptr;
	CinemaViewer *_cinemaMenu = nullptr;
	bool _engineDataAvailable = false;
	bool _cinemaAvailable = false;
	Graphics::Surface *_uiBitmap = nullptr;
	Common::String _uiBitmapName;
	Graphics::Surface *_chipBitmap = nullptr;
	Graphics::Surface *_mapBitmap = nullptr;
	Graphics::Surface *_sceneChoiceBacking = nullptr;
	Common::Rect _sceneChoiceBackingRect;
	Graphics::Surface *_computerBitmap = nullptr;
	bool _preferComputerPict = false;
	Graphics::Surface *_computerDetailBacking = nullptr;
	Graphics::Surface _gameplayThumbnail;
	struct PreparedComputerCard {
		const char *path = nullptr;
		int disc = 0;
		Common::ScopedPtr<Graphics::Surface, Graphics::SurfaceDeleter> bitmap;
	} _preparedComputerCard;
	Audio::SoundHandle _uiSoundHandle;
	Common::MacResManager _macApplication;
	uint32 _gameState[0x100] = {};
	uint32 _scriptValueStack[0x100] = {};
	int _scriptStackDepth = 0;
	bool _scriptStopFlag = false;
	DisplayState _currentDisplayState = kDisplayTitle;
	int _initialLogoElapsedTimerTicks = 0;
	int _pendingStillElapsedTimerTicks = 0;
	int _gameOverElapsedTimerTicks = 0;
	int _pendingStillDurationIndex = 0;
	int _pendingClockTickDelta = 0;
	int _sceneIdleMovieTimerTicks = 0;
	int _activeMediaDiscNumber = 1;
	uint _timedCaptionCursorOffset = 0;
	int _nextTimedCaptionThreshold = 99999;
	int _queuedMoviePlaybackIndex = 0;
	DisplayState _previousDisplayStateBeforeSystem = kDisplayTitle;
	int _computerChoiceGroupIndex = 0;
	int _computerDetailVariantIndex = 0;
	int _sceneChoiceTerminatorButtonIndex = 0;
	int _sceneChoiceEnabledButtonLimit = 0;
	bool _computerControlsActive = false;
	bool _computerDetailControlsActive = false;
	bool _computerDetailNextVariantEnabled = false;
	Common::Array<int> _computerActiveChoiceIds;
	Common::Array<Common::Rect> _computerActiveChoiceRects;
	Common::Rect _computerSelectionXorRect;
	Common::U32String _timedCaptionText;
	Common::String _timedCaptionTextSjis;
	Common::Rect _activeCaptionBackingRect;
	uint32 _lastTimerTick = 0;
	int _lastLoggedGameClockTicks = -1;
	uint32 _lastCursorRefreshMillis = 0;
	uint32 _lastMouseActivityMillis = 0;
	Common::Point _mousePosition;
	bool _navigationActive = false;
	Common::Rect _lastTitleControl;
	Common::Rect _lastSystemControl;
	Common::Rect _lastSlotControl;
	Common::Rect _lastMapLocation;
	Common::Array<Common::Rect> _mapNavigationBounds;
	int _lastComputerChoiceId = -1;
	int _lastConversationId = 0;
	int _lastConversationButton = 0;
	Common::Rect _focusedControl;
	Graphics::ManagedSurface _focusBacking;
	bool _activeMovieOnBlankScreen = false;
	bool _activeMovieCursorHidden = false;
	bool _activeMovieCursorWasVisible = false;
	bool _activeMoviePaused = false;
	bool _sceneChoiceActive = false;
	bool _mapControlsActive = false;
	bool _titleButtonsActive = false;
	int _systemSaveLoadSlotActionMode = 0;
	int _systemWaveVolume = 0xffff;
	bool _titleLoadSlotsActive = false;
};

} // End of namespace BCB

#endif // BCB_H
