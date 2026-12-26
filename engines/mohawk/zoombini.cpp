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

#include "mohawk/zoombini_resource.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/keymapper.h"
#include "backends/keymapper/standard-actions.h"

#include "common/archive.h"
#include "common/compression/stuffit.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/error.h"
#include "common/events.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/gui_options.h"
#include "common/language.h"
#include "common/str.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "gui/message.h"

#include "mohawk/cursors.h"
#include "mohawk/dialogs.h"
#include "mohawk/resource.h"
#include "mohawk/sound.h"
#include "mohawk/video.h"
#include "mohawk/zoombini_console.h"

#include "mohawk/zoombini.h"
#include "mohawk/zoombini_debug.h"
#include "mohawk/zoombini_graphics.h"
#include "mohawk/zoombini_metaengine.h"
#include "mohawk/zoombini_page.h"
#include "mohawk/zoombini_pages/dialog_credits.h"
#include "mohawk/zoombini_pages/dialog_debug.h"
#include "mohawk/zoombini_pages/dialog_help.h"
#include "mohawk/zoombini_pages/dialog_load.h"
#include "mohawk/zoombini_pages/dialog_msgbox.h"
#include "mohawk/zoombini_pages/dialog_options.h"
#include "mohawk/zoombini_pages/dialog_save.h"
#include "mohawk/zoombini_pages/dialog_version.h"
#include "mohawk/zoombini_pages/easteregg_sa.h"
#include "mohawk/zoombini_pages/easteregg_sb.h"
#include "mohawk/zoombini_pages/interactive_base.h"
#include "mohawk/zoombini_pages/interactive_rodmap.h"
#include "mohawk/zoombini_pages/puzzle_bridge.h"
#include "mohawk/zoombini_pages/puzzle_caves.h"
#include "mohawk/zoombini_pages/puzzle_ferry.h"
#include "mohawk/zoombini_pages/puzzle_fleens.h"
#include "mohawk/zoombini_pages/puzzle_hotel.h"
#include "mohawk/zoombini_pages/puzzle_lilly.h"
#include "mohawk/zoombini_pages/puzzle_maze.h"
#include "mohawk/zoombini_pages/puzzle_net.h"
#include "mohawk/zoombini_pages/puzzle_pizza.h"
#include "mohawk/zoombini_pages/puzzle_slides.h"
#include "mohawk/zoombini_pages/puzzle_smoke.h"
#include "mohawk/zoombini_pages/puzzle_tunnels.h"
#include "mohawk/zoombini_pages/shelter_basecamp1.h"
#include "mohawk/zoombini_pages/shelter_basecamp2.h"
#include "mohawk/zoombini_pages/shelter_picker.h"
#include "mohawk/zoombini_pages/shelter_town.h"
#include "mohawk/zoombini_pages/transition_logo.h"
#include "mohawk/zoombini_pages/transition_xfer.h"
#include "mohawk/zoombini_random.h"
#include "mohawk/zoombini_sound.h"
#include "mohawk/zoombini_state.h"
#include "mohawk/zoombini_text.h"

namespace Mohawk {

constexpr uint16 MohawkEngine_Zoombini::kBuiltinMidiTestResourceIds[18];
constexpr uint16 MohawkEngine_Zoombini::kBuiltinTlcMidiTestSoundResourceId;

static void showSaveLoadUnavailableMessage() {
	GUI::MessageDialog dialog(_c("Saving or loading is not available right now.", "zoombini-save-load"));
	dialog.runModal();
}

bool MohawkEngine_Zoombini::parsePracticeBootParam(int32 bootParam, ZoombiniPageType &pageType, uint16 &level) {
	if (bootParam <= 0)
		return false;

	int32 levelVal = bootParam % 100;
	int32 pageVal = bootParam / 100;
	if (levelVal < 1 || 4 < levelVal)
		return false;
	if (pageVal < static_cast<int32>(ZoombiniPageType::kPicker) ||
		static_cast<int32>(ZoombiniPageType::kMaze) < pageVal)
		return false;

	pageType = static_cast<ZoombiniPageType>(pageVal);
	level = static_cast<uint16>(levelVal);
	return true;
}

void MohawkEngine_Zoombini::addSearchDirectoryIfPresent(const Common::FSNode &node, int priority, int depth) {
	if (!node.exists() || !node.isDirectory())
		return;
	Common::String path = node.getPath().toString();
	if (!SearchMan.hasArchive(path))
		SearchMan.addDirectory(path, node, priority, depth);
}

static bool hasRegisteredSubDirectoryMatching(const Common::FSNode &root, const Common::String &name) {
	Common::FSList children;
	if (!root.getChildren(children, Common::FSNode::kListDirectoriesOnly))
		return false;

	for (const Common::FSNode &child : children) {
		if (child.getName().equalsIgnoreCase(name) && SearchMan.hasArchive(child.getName()))
			return true;
	}

	return false;
}

bool MohawkEngine_Zoombini::hasSubDirectoryMatching(const Common::FSNode &root, const Common::String &name) {
	if (!root.exists() || !root.isDirectory())
		return false;

	Common::FSList children;
	if (!root.getChildren(children, Common::FSNode::kListDirectoriesOnly))
		return false;

	for (const Common::FSNode &child : children) {
		if (child.getName().equalsIgnoreCase(name))
			return true;
	}

	return false;
}

bool MohawkEngine_Zoombini::hasEuropeLanguageDirectories(const Common::FSNode &root) {
	return (hasSubDirectoryMatching(root, "english") &&
			hasSubDirectoryMatching(root, "french") &&
			hasSubDirectoryMatching(root, "german")) ||
		   hasSubDirectoryMatching(root, "italian");
}

bool MohawkEngine_Zoombini::tryAddZoombiniIsoRootSearchPath(const Common::FSNode &root) {
	if (hasEuropeLanguageDirectories(root)) {
		addSearchDirectoryIfPresent(root, 0, 2);
		return true;
	}

	if (!hasSubDirectoryMatching(root, "data"))
		return false;

	addSearchDirectoryIfPresent(root, 0, 4);
	if (!hasRegisteredSubDirectoryMatching(root, "data"))
		SearchMan.addSubDirectoryMatching(root, "data", 0, 1);
	SearchMan.addSubDirectoryMatching(root, "setup/data1/data32", 0, 1);
	SearchMan.addSubDirectoryMatching(root, "setup/data1/data16", 0, 1);
	SearchMan.addSubDirectoryMatching(root, "install/hd", 0, 1);
	return true;
}

MohawkEngine_Zoombini::MohawkEngine_Zoombini(OSystem *syst, const MohawkGameDescription *gameDesc)
	: MohawkEngine(syst, gameDesc), _relInfo(*gameDesc) {
	// Japanese packages always start in their detected language; their switches are session-only.
	// Other multilingual EU releases use the target's language setting.
	if (_relInfo.hasLauncherLangSelection()) {
		Common::Language language = Common::UNK_LANG;
		if (ConfMan.hasKey("language"))
			language = Common::parseLanguage(ConfMan.get("language"));
		// Convert EN_ANY to EN_GRB, as English for these releases is specific to the British (v1.xBR).
		if (language == Common::EN_ANY)
			language = Common::EN_GRB;
		if (!_relInfo.isMultilingualReleaseLang(language))
			language = Common::EN_GRB;
		_relInfo.setLanguage(language);
	}

	_paletteFilter = getConfiguredPaletteFilter();

#if ZOOMBINI_ENABLE_IME_COMPOSITION
	// Opt in before page initialization so ordinary pages use direct key events.
	// Editable text fields enable composition only while they own keyboard input.
	syst->acquireImeCompositionControl();
#endif

	DebugMan.addDebugChannel(MohawkEngine_Zoombini::kDebugSaveLoad01, "SaveLoad", "Log Zoombini save and roster I/O");
	DebugMan.addDebugChannel(MohawkEngine_Zoombini::kDebugState03, "State", "Log Zoombini persistent game-state transitions");
	DebugMan.addDebugChannel(MohawkEngine_Zoombini::kDebugPage02, "Page", "Log Zoombini page lifecycle and puzzle-state transitions");

	assert(!_mainMenuDialog);
	_mainMenuDialog = new ZoombiniMenuDialog(this);
}

MohawkEngine_Zoombini::~MohawkEngine_Zoombini() {
	while (!_dialogPageStack.empty())
		delete _dialogPageStack.pop();

	delete _activePage;
	delete _sysMhk;
	delete _helpMhk;
	delete _musicMhk;
	delete _midiMhk;
	delete _snoidShapeOffsetRegs;
	delete _smallSnoidShapeOffsetRegs;
	delete _snoidScriptShapeRegs;

	delete _midi;
	delete _sound;
	delete _video;
	delete _gfx;
	delete _rnd;
	delete _state;
	delete _text;
#if ZOOMBINI_ENABLE_IME_COMPOSITION
	_system->releaseImeCompositionControl();
#endif
}

Common::Error MohawkEngine_Zoombini::run() {
	MohawkEngine::run();

	if (!_mixer->isReady()) {
		return Common::kAudioDeviceInitFailed;
	}

	setDebugger(new ZoombiniConsole(this));
	initSearchPaths();

	selectArchiveRoot();

	_gfx = new ZoombiniGraphics(this);
	_gfx->showStartupLoadingScreen();
	_video = new VideoManager(this);
	_sound = new ZoombiniSound(this);
	_midi = new ZoombiniMidiPlayer(this);
	_rnd = new ZoombiniRandom(getGameId());
	_state = new ZoombiniGameState(this, _saveFileMan);
	_text = new ZoombiniText(this);
	applyGameSettings();

	// Load system MHK archives.
	_sysMhk = loadSystemArchive();
	_text->initNameGenMode();
	if (_relInfo.isFamily(ZmbReleaseInfo::Family::kTlcV20)) { // v2.0TLC
		_helpMhk = loadHelpArchive();
		if (!_relInfo.isDemo())
			_musicMhk = loadMusicArchive();
	} else { // v1.x
		loadMidiArchive();
	}

	ZoombiniCursorManager *zmbCursor = new ZoombiniCursorManager(this);
	zmbCursor->preloadCursors();
	_cursor = zmbCursor;
	_cursor->setDefaultCursor();
	_cursor->showCursor();

	loadSystemShapeOffsets();

	// Load a roster of game saves
	_state->loadRoster();

	// Load default page or a direct practice-mode target encoded as page*100+level.
	setActiveResourceKind(ZmbResource::kPage);
	ZoombiniPageType bootPracticePage = ZoombiniPageType::kNone;
	uint16 bootPracticeLevel = 0;
	int32 bootParam = ConfMan.getInt("boot_param");
	if (parsePracticeBootParam(bootParam, bootPracticePage, bootPracticeLevel)) {
		_state->_practiceLevel = bootPracticeLevel;
		_state->beginPracticeState();
		_state->generateRandomPack();
		_state->markGameStateReady();
		debug(1, "engine: boot_param %d selects practice page %d at level %u",
			  bootParam, static_cast<int32>(bootPracticePage), bootPracticeLevel);
		debugC(1, MohawkEngine_Zoombini::kDebugPage02, "engine: boot_param %d selects practice page %d at level %u",
			   bootParam, static_cast<int32>(bootPracticePage), bootPracticeLevel);
		setNextPage(bootPracticePage);
	} else {
		if (bootParam != 0) {
			warning("engine: ignoring unsupported boot_param %d (expected practicePage*100 + level, e.g. 401 for Basecamp 1)",
					bootParam);
		}
		ZoombiniPageType startPage = ZoombiniPageType::kLogo;
		if (_relInfo.isDemo(ZmbReleaseInfo::Family::kEuropeV1x, Common::EN_GRB)) {
			_state->_practiceLevel = 1;
			_state->beginPracticeState();
			_state->generateRandomPack();
			_state->markGameStateReady();
			startPage = ZoombiniPageType::kPizza;
		} else if (_relInfo.hasDemoPracticeMap()) {
			_state->_practiceLevel = 1;
			_state->beginPracticeState();
			_state->markGameStateReady();
			startPage = ZoombiniPageType::kRodMap;
		} else if (_relInfo.isDemo(ZmbReleaseInfo::Family::kTlcV20)) {
			_state->_practiceLevel = 1;
			_state->markGameStateReady();
		} else if (_state->_r._nextSaveFileNameCounter == 0) {
			_state->markGameStateReady();
		}
		setNextPage(startPage);
	}
	loadNextPage();

	// Main game loop
	while (!mustQuit()) {
		doFrame();
	}

	return Common::kNoError;
}

void MohawkEngine_Zoombini::selectArchiveRoot() {
	_mhkArchiveRoot = _relInfo.getArchiveRoot(_relInfo.getLanguage());
}

bool MohawkEngine_Zoombini::hasLanguageArchives(Common::Language lang) const {
	const Common::Path root(_relInfo.getArchiveRoot(lang));
	const char *const archiveNames[] = {
		MohawkMetaEngine_Zoombini::getMidiArchiveName(_midiSoundtrackKind),
		ZMB_MHK_ZOOMBINI,
		ZMB_MHK_TEXTSTR};
	for (const char *archiveName : archiveNames) {
		MohawkArchive archive;
		if (!archive.openFile(root.append(archiveName)))
			return false;
	}
	return true;
}

void MohawkEngine_Zoombini::loadSystemShapeOffsets() {
	delete _snoidShapeOffsetRegs;
	delete _smallSnoidShapeOffsetRegs;
	delete _snoidScriptShapeRegs;

	// Load global registration-point offsets for snoid body-part shapes.
	// Loaded from REGS 100+101 in ZOOMBINI.MHK.
	// Each resource is a paired-axis table: one big-endian int16 per entry,
	// with a reserved entry 0 and one entry per tBMP 3000 sub-image.
	// Snoid rendering subtracts the pair as the layer's width and height.
	_snoidShapeOffsetRegs = new ZmbShapeOffsetRegs();
	_snoidShapeOffsetRegs->parseStreams(this, ZmbResource::kSystem, 100, 101);

	// Load REGS 3200+3201 for small snoid shapes (tBMP 3200).
	// Same paired-axis form as REGS 100+101, again consumed as width and height.
	// Load these after swapping body-part tables.
	_smallSnoidShapeOffsetRegs = new ZmbShapeOffsetRegs();
	_smallSnoidShapeOffsetRegs->parseStreams(this, ZmbResource::kSystem, 3200, 3201);

	// Load REGS 102+103 for SCRS-rendered Snoids using shape archive tBMP 3100.
	// Same paired-axis form as REGS 100+101, sized for the script shape set.
	// Selected for state 9 NORMAL playback, which is what Ferry's reject-flight (case 1's SCRS 1900-1906) needs.
	_snoidScriptShapeRegs = new ZmbShapeOffsetRegs();
	_snoidScriptShapeRegs->parseStreams(this, ZmbResource::kSystem, 102, 103);
}

void MohawkEngine_Zoombini::resetFidgetActivity() {
	// Activity restarts both idle timers without ending an active fidget suppression.
	_lastActivityFrame = getAnimationFrameCounter(getTotalPlayTime());
	_lastFidgetIntervalFrame = _lastActivityFrame;
	if (_fidgetThreshold)
		_fidgetThreshold = 64;
}

uint32 MohawkEngine_Zoombini::getActivityIdleFrames() const {
	if (hasDialogOpened())
		return 0;
	return getAnimationFrameCounter(getTotalPlayTime()) - _lastActivityFrame;
}

void MohawkEngine_Zoombini::setArrivalTurnDirection(ArrivalTurnDirection dir) {
	// Map movement direction to the post-arrival turn state.
	// State 1 settles facing left, state 2 settles facing right, and state 0 remains idle.
	if (dir == ArrivalTurnDirection::kLeft)
		_arrivalTurnState = kSnoidAnimState001_TurnLeft;
	else if (dir == ArrivalTurnDirection::kRight)
		_arrivalTurnState = kSnoidAnimState002_TurnRight;
	else
		_arrivalTurnState = kSnoidAnimState000_Idle;
}

void MohawkEngine_Zoombini::processEvents(ZoombiniPage *page) {
	// Set the debug keymap before polling because the keymapper resolves Ctrl+Z before page dispatch.
	// Interactive and Xfer pages use Ctrl+Z to toggle the runner backdrop in built-in debug mode.
	// This exact game binding takes priority on hosts that bind the global Quit action to Ctrl+Z.
	Common::Keymap *debugKeymap = _system->getEventManager()->getKeymapper()->getKeymap(MohawkMetaEngine_Zoombini::kBuiltinDebugKeymapId);
	if (debugKeymap) {
		if (!isBuiltinDebugMode() || !page) {
			debugKeymap->setEnabled(false);
		} else {
			debugKeymap->setEnabled(page->getPageCategory() == ZoombiniPageCategory::kInteractive || page->getPageType() == ZoombiniPageType::kXfer);
		}
	}

	Common::Event event;

	// If a fade is queued or running, defer event processing until it is done.
	if (_gfx->isFading()) {
		// @ref Common::EventManager::pollEvent() must be called to keep the mouse cursor moving.
		while (_system->getEventManager()->pollEvent(event))
			_deferredEventQueue.push(event);

		return;
	}

	// Process deferred events first
	while (!_deferredEventQueue.empty()) {
		event = _deferredEventQueue.front();
		_deferredEventQueue.pop();
		processEvent(page, event);
	}

	// Process new events
	while (_system->getEventManager()->pollEvent(event))
		processEvent(page, event);
}

void MohawkEngine_Zoombini::processEvent(ZoombiniPage *page, const Common::Event &event) {
	// Reset the fidget threshold and idle timing on user input.
	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_LBUTTONUP:
	case Common::EVENT_RBUTTONDOWN:
	case Common::EVENT_RBUTTONUP:
	case Common::EVENT_MOUSEMOVE:
	case Common::EVENT_KEYDOWN:
	case Common::EVENT_KEYUP:
#if ZOOMBINI_ENABLE_IME_COMPOSITION
	case Common::EVENT_IME_COMPOSITION:
#endif
		resetFidgetActivity();
		break;
	default:
		break;
	}
	if (page && page->isBuiltinDebugInputWaitActive() &&
		(event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_LBUTTONDOWN ||
		 event.type == Common::EVENT_RBUTTONDOWN))
		page->releaseBuiltinDebugInputWait();

	if (event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat)
		observeBuiltinCheatKey(event.kbd);

	// Ctrl+S and Ctrl+L are emitted as ordinary key events by the keymapper.
	// Interactive pages own the global shortcuts. Dialogs keep the events in
	// their own input state machines; Options maps them to its Save/Load buttons.
	if (event.type == Common::EVENT_KEYDOWN && !event.kbdRepeat && page &&
		page->getPageCategory() != ZoombiniPageCategory::kDialog &&
		event.kbd.hasFlags(Common::KBD_CTRL) &&
		(event.kbd.keycode == Common::KEYCODE_s || event.kbd.keycode == Common::KEYCODE_l)) {
		if (hasSaveLoadDialogOpened())
			return;

		if (!page->canOpenSaveLoadDialog()) {
			showSaveLoadUnavailableMessage();
			return;
		}
	}

	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
		page->handleLButtonDown(event.mouse, event.relMouse);
		break;
	case Common::EVENT_LBUTTONUP:
		page->handleLButtonUp(event.mouse, event.relMouse);
		break;
	case Common::EVENT_MBUTTONDOWN:
		page->handleMButtonDown(event.mouse, event.relMouse);
		break;
	case Common::EVENT_RBUTTONDOWN:
		page->handleRButtonDown(event.mouse, event.relMouse);
		break;
	case Common::EVENT_RBUTTONUP:
		page->handleRButtonUp(event.mouse, event.relMouse);
		break;
	case Common::EVENT_WHEELUP:
		page->onWheelUp(event.mouse);
		break;
	case Common::EVENT_WHEELDOWN:
		page->onWheelDown(event.mouse);
		break;
	case Common::EVENT_MOUSEMOVE:
		page->onMouseMove(event.mouse, event.relMouse);
		break;
	case Common::EVENT_KEYDOWN:
		if (event.kbd.keycode == Common::KEYCODE_F5) {
			const ZmbEventHandleResult result = page->onKeyDown(event.kbd, event.kbdRepeat);
			if (result != ZmbEventHandleResult::kConsumed)
				openMainMenuDialog();
		} else {
			page->onKeyDown(event.kbd, event.kbdRepeat);
		}
		break;
	case Common::EVENT_KEYUP:
		page->onKeyUp(event.kbd, event.kbdRepeat);
		break;
	case Common::EVENT_FOCUS_LOST:
		page->onInputReset();
		break;
#if ZOOMBINI_ENABLE_IME_COMPOSITION
	case Common::EVENT_IME_COMPOSITION:
		page->onImeComposition(event.imeComposition);
		break;
#endif
	case Common::EVENT_QUIT:
	case Common::EVENT_RETURN_TO_LAUNCHER:
		beginQuitEvent(page);
		break;
	default:
		break;
	}
}

void MohawkEngine_Zoombini::observeBuiltinCheatKey(const Common::KeyState &kbd) {
	if (kbd.ascii == 1 || (kbd.keycode == Common::KEYCODE_a && kbd.hasFlags(Common::KBD_CTRL))) {
		_builtinCheatCaptureArmed = true;
		_builtinCheatCapture.clear();
		return;
	}

	if (!_builtinCheatCaptureArmed)
		return;

	uint32 capturedAscii = kbd.ascii;
	if (kbd.keycode == Common::KEYCODE_SPACE && capturedAscii == 0)
		capturedAscii = ' ';

	// The Windows engine accumulates translated WM_CHAR values only. Physical
	// key messages, including Shift, have values above its character range and
	// leave the sequence unchanged.
	if (capturedAscii < 0x20 || 0x7e < capturedAscii)
		return;
	if (kMaxCheatPhraseLength <= _builtinCheatCapture.size()) {
		_builtinCheatCaptureArmed = false;
		_builtinCheatCapture.clear();
		return;
	}

	_builtinCheatCapture += static_cast<char>(capturedAscii);
}

MohawkEngine_Zoombini::BuiltinCheatPhrase MohawkEngine_Zoombini::getBuiltinCheatPhrase() const {
	if (!_builtinCheatCaptureArmed)
		return BuiltinCheatPhrase::kNone;
	if (_builtinCheatCapture == "go snoids ")
		return BuiltinCheatPhrase::kDebugMode;
	if (_builtinCheatCapture == "midi ")
		return BuiltinCheatPhrase::kMidiTest;
	if (_builtinCheatCapture == "snoid zapper")
		return BuiltinCheatPhrase::kEasterEggSA;
	if (_builtinCheatCapture == "attack the snoids")
		return BuiltinCheatPhrase::kEasterEggSB;
	return BuiltinCheatPhrase::kNone;
}

bool MohawkEngine_Zoombini::handleBuiltinCheatKey(const Common::KeyState &kbd) {
	if (kbd.keycode != Common::KEYCODE_SPACE)
		return false;

	switch (getBuiltinCheatPhrase()) {
	case BuiltinCheatPhrase::kDebugMode:
		setBuiltinDebugMode(true);
		break;
	case BuiltinCheatPhrase::kMidiTest:
		setBuiltinMidiTestMode(!_builtinMidiTestMode);
		break;
	default:
		// Keep unmatched spaces for phrases that contain spaces.
		if (!_builtinMidiTestMode)
			return false;
		playBuiltinMidiTestResource(kbd.hasFlags(Common::KBD_SHIFT));
		return true;
	}

	_builtinCheatCaptureArmed = false;
	_builtinCheatCapture.clear();
	return true;
}

ZoombiniPageType MohawkEngine_Zoombini::getBuiltinCheatMapDest(ZoombiniPageType destination) const {
	if (!_state->inPracticeMode())
		return ZoombiniPageType::kNone;

	const BuiltinCheatPhrase phrase = getBuiltinCheatPhrase();
	if (phrase == BuiltinCheatPhrase::kEasterEggSA && destination == ZoombiniPageType::kFleens)
		return ZoombiniPageType::kEasterEggSA;
	if (phrase == BuiltinCheatPhrase::kEasterEggSB && destination == ZoombiniPageType::kSlides)
		return ZoombiniPageType::kEasterEggSB;
	return ZoombiniPageType::kNone;
}

void MohawkEngine_Zoombini::setBuiltinDebugMode(bool enabled) {
	_state->setDebugEnabled(enabled);
	_state->markDebugStateMutatedSaveSoftBlock();
	_state->markSaveBeforeQuitPending();
	if (!enabled) {
		_btiDbgRtState = ZmbBuiltinDebugRuntimeState();
		if (_activePage)
			_activePage->scheduleForceRedraw();
	}

	showBuiltinNotiBox(Common::U32String("you got it"), false);
}

void MohawkEngine_Zoombini::setBuiltinMidiTestMode(bool enabled) {
	_builtinMidiTestMode = enabled;
	if (enabled)
		_builtinMidiTestResourceIndex = 0;

	showBuiltinNotiBox(Common::U32String(enabled ? "midi test on" : "midi test off"), false);
}

uint16 MohawkEngine_Zoombini::getBuiltinMidiTestResource() const {
	return kBuiltinMidiTestResourceIds[_builtinMidiTestResourceIndex];
}

uint16 MohawkEngine_Zoombini::playBuiltinMidiTestResource(bool advance) {
	if (advance) {
		_builtinMidiTestResourceIndex += 1;
		if (ARRAYSIZE(kBuiltinMidiTestResourceIds) <= _builtinMidiTestResourceIndex)
			_builtinMidiTestResourceIndex = 0;
	}

	const uint16 resourceId = getBuiltinMidiTestResource();
	const Common::U32String notiText = Common::U32String::format("midi test:%u", resourceId);
	showBuiltinNotiBox(notiText, true);

	if (!_state || _state->getEnableMusic()) {
		if (_relInfo.isFamily(ZmbReleaseInfo::Family::kTlcV20)) {
			const ZmbResource musicResource(ZmbResource::kSystem, static_cast<int16>(resourceId));
			if (resourceId == kBuiltinTlcMidiTestSoundResourceId && hasResource(ID_SND, musicResource) && !_sound->isSoundPlaying(musicResource)) {
				if (_sound->playSound(musicResource, Audio::Mixer::kMusicSoundType) && _btiDbgRtState._soundQueueNotifications)
					showBuiltinNotiBox(Common::U32String::format("s-snd:%u", resourceId), true);
			}
		} else if (_midi->getPlayingResourceId() != resourceId) {
			_midi->playMidi(ZmbResource(ZmbResource::kSystem, static_cast<int16>(resourceId)));
		}
	}

	return resourceId;
}

void MohawkEngine_Zoombini::showBuiltinNotiBox(const Common::U32String &text, bool persistent) {
	if (hasDialogOpened())
		return;

	ZoombiniPage *page = getActivePage();
	if (!page || (page->getPageCategory() != ZoombiniPageCategory::kInteractive && page->getPageType() != ZoombiniPageType::kXfer))
		return;
	if (persistent)
		page->showNotiBoxMediumPersistent(text);
	else
		page->showNotiBoxMedium(text);
}

void MohawkEngine_Zoombini::beginQuitEvent(ZoombiniPage *page) {
	if (_quitEventState != kQuitEventNone)
		return;

	// Run the save-before-quit prompt before releasing the active puzzle.
	// Set the prompting state first so the modal dialog's nested frame loop cannot re-enter the quit path.
	_quitEventState = kQuitEventPrompting;
	askSaveBeforeQuit();
	if (_quitEventState != kQuitEventPrompting)
		return;

	if (page && page != _activePage) {
		page->onQuit();
		page->close();
	}

	if (_activePage) {
		_activePage->onQuit();
		_activePage->closeForQuit();
	}

	_quitEventState = kQuitEventRunning;
	_gfx->startMouseCursorEyeAnimation();
}

void MohawkEngine_Zoombini::processPendingQuitRequest() {
	switch (_pendingQuitRequest) {
	case kPendingQuitCloseOptions:
		if (!_dialogPageStack.empty()) {
			_dialogPageStack.top()->close();
			_pendingQuitRequest = kPendingQuitWaitForOptionsClose;
			break;
		}
		// fall through
	case kPendingQuitWaitForOptionsClose:
		if (_dialogPageStack.empty()) {
			_pendingQuitRequest = kPendingQuitNone;
			if (!finishV10BrDemoComponent())
				queueQuitEvent();
		}
		break;
	case kPendingQuitNone:
		break;
	}
}

bool MohawkEngine_Zoombini::shouldAskSaveBeforeQuit() const {
	// The runtime save-exit marker gates this prompt.
	// It is not limited to an unsaved new game: Basecamp setup also sets it after loading a save.
	if (_relInfo.isDemo() || !_state->isGameStateReady() || _state->inPracticeMode() ||
		_state->hasDebugStateMutatedSaveHardBlock() || !_state->needsSaveBeforeQuit() || !_dialogPageStack.empty() || !_activePage)
		return false;

	const ZoombiniPageType pageType = _activePage->getPageType();
	return ZoombiniPageType::kRodMap <= pageType && pageType <= ZoombiniPageType::kMaze;
}

void MohawkEngine_Zoombini::askSaveBeforeQuit() {
	if (!shouldAskSaveBeforeQuit())
		return;

	if (openMsgBoxDialog(ZoombiniMsgBoxType::kAskSaveBeforeQuit) == ZoombiniDialogResult::kYes)
		openSaveDialog();
}

void MohawkEngine_Zoombini::doFrame() {
	// The integer animation clock gates logic work; the presentation rate only sets display opportunities.
	uint32 frameStartTime = getTotalPlayTime();
	bool isDialogOpened = !_dialogPageStack.empty();
	const bool interpolate = !isDialogOpened && _activePage && !_activePage->isClosed() && isPosInterpolationEnabled() && !_gfx->isFading() &&
							 !_btiDbgRtState._stepMode && !_btiDbgRtState._runnerBackdropMode && !_activePage->isBuiltinDebugInputWaitActive();
	const uint32 logicFrame = getAnimationFrameCounter(frameStartTime);
	const uint32 presentationRate = interpolate ? getTargetFrameRate() : kAnimateFrameRate;
	if (interpolate && _lastPresentationLogicFrame == logicFrame) {
		// Between logic ticks, reuse frozen drawing commands and update selected positions without advancing controllers or events.
		_activePage->onInterpolationFrame(frameStartTime);
		_gfx->flushScreens();
		_system->updateScreen();
		delayPresentationFrame(presentationRate);
		return;
	}
	_lastPresentationLogicFrame = interpolate ? logicFrame : UINT32_MAX;

	_sound->updateSoundQueue();

	// When idle > 3600 ticks (~60s at 60fps), halve the fidget threshold (minimum 1) to increase fidget frequency.
	// Modal time does not count toward this idle interval.
	if (_fidgetThreshold && !isDialogOpened) {
		uint32 curFrame = getAnimationFrameCounter(frameStartTime);
		if (3600 < curFrame - _lastFidgetIntervalFrame) {
			_lastFidgetIntervalFrame = curFrame;
			_fidgetThreshold /= 2;
			if (!_fidgetThreshold)
				_fidgetThreshold = 1;
		}
	}

	ZoombiniPage *page = nullptr;
	if (isDialogOpened)
		page = _dialogPageStack.top();
	else
		page = _activePage;

	processPendingQuitRequest();

	// A shared GUI may have accepted a quit request and consumed its event inside a modal loop.
	// Enter the same close/fade state before treating a closed page as a normal transition.
	if (shouldQuit() && _quitEventState == kQuitEventNone)
		beginQuitEvent(page);

	// The debugger console is spawned in @ref Common::EventManager::pollEvent() when requested.
	processEvents(page);
	if (mustQuit())
		return;

	processPendingMainMenuSaveLoadDialog();
	if (mustQuit())
		return;
	if (page->isBuiltinDebugInputWaitActive()) {
		_gfx->flushScreens();
		_system->updateScreen();
		// Pace the wait loop on the exact 60 Hz epoch grid with integer arithmetic.
		const uint32 elapsed = getTotalPlayTime() - _animationClockEpochTimeMs;
		_system->delayMillis(getPresentationDelay(elapsed, kAnimateFrameRate));
		return;
	}

	// @ref ZoombiniConsole::CmdSub_DrawMsgBox() closes the debugger before queuing this key.
	// Open the modal on the following frame so the debugger cannot cover it.
	if (_pendingTextMsgBoxKey != 0) {
		const uint32 textKey = _pendingTextMsgBoxKey;
		_pendingTextMsgBoxKey = 0;
		openConfirmMsgBoxDialog(_text->getLocalizedString(textKey));
	}
	if (mustQuit())
		return;

	// The underlying page freezes rendering, input, and puzzle controllers while a modal owns the frame.
	// Interactive pages retain only their ambient scheduler in this branch.
	if (isDialogOpened && _activePage)
		_activePage->onModalFrame();

	// Dialog-owned animation and audio continue through the selected page below.
	// Page frame update
	page->onFrame();
	// Logic ticks can fall between sprite-pose changes, so this frame also needs the current interpolated position.
	// Normal drawing has already written pixels and captured commands before this display-only adjustment.
	if (interpolate && page == _activePage && _dialogPageStack.empty())
		page->onInterpolationFrame(frameStartTime);

	// Copy any changed compositor regions before the backend presents this frame.
	_gfx->flushScreens();
	bool inFade = _gfx->applyFadeEffect(frameStartTime);
	// Process the page-loading cursor with the authored pose timing.
	if (_gfx->isMouseCursorEyeAnimationActive()) {
		uint32 currentFrame = getAnimationFrameCounter(frameStartTime);
		if (inFade || (_relInfo.isFamily(ZmbReleaseInfo::Family::kTlcV20) && currentFrame <= _pageLoadingCursorStopFrame))
			_gfx->runMouseCursorEyeAnimationFrame(currentFrame);
		else
			_gfx->stopMouseCursorEyeAnimation();
	}

	// The backend owns software-cursor dirtiness in addition to the page
	// compositor. Let it inspect and present both on each target-rate main-loop frame.
	_system->updateScreen();

	// Check if page is finished
	if (!inFade && page->isClosed()) {
		if (isDialogOpened) {
			closeActiveDialog();
			if (_quitEventState == kQuitEventRunning)
				_quitEventState = kQuitEventDone;
		} else {
			loadNextPage();
		}
		page = nullptr;
	}

	// Cut down on CPU usage
	// Preserve the original frame budget when position interpolation is disabled.
	if (interpolate) {
		delayPresentationFrame(presentationRate);
		return;
	}
	// Pace the main loop on the exact 60Hz epoch grid with integer arithmetic.
	const uint32 elapsed = getTotalPlayTime() - _animationClockEpochTimeMs;
	_system->delayMillis(getPresentationDelay(elapsed, kAnimateFrameRate));
}

void MohawkEngine_Zoombini::delayRunningFrames(uint32 ms) {
	uint32 startTime = _system->getMillis();

	while (_system->getMillis() < startTime + ms && !mustQuit()) {
		doFrame();
	}
}

void MohawkEngine_Zoombini::initSearchPaths() {
	Common::FSNode candidate(ConfMan.getPath("path"));
	if (_relInfo.isDemo(ZmbReleaseInfo::Family::kEuropeV1x, Common::EN_GRB)) {
		const Common::FSNode nestedComponent = candidate.getChild("PIZZA");
		if (nestedComponent.getChild("ENGLISH").getChild("ZOOMBINI.MHK").exists())
			candidate = nestedComponent;
		addSearchDirectoryIfPresent(candidate, 0, 2);
		return;
	}

	for (int depth = 0; depth < 4 && candidate.exists() && candidate.isDirectory(); depth++) {
		if (tryAddZoombiniIsoRootSearchPath(candidate))
			break;

		Common::FSNode parent = candidate.getParent();
		if (parent.getPath().equals(candidate.getPath()))
			break;
		candidate = parent;
	}

	if (_relInfo.getPlatform() == Common::kPlatformMacintosh && _relInfo.isFamily(ZmbReleaseInfo::Family::kTlcV20)) {
		Common::Archive *installer = Common::createStuffItArchive(Common::Path(kMacV20InstallerName), true);
		if (installer)
			SearchMan.add(kMacV20InstallerName, installer);
	}
}

ZoombiniPage *MohawkEngine_Zoombini::getCurrentPage() const {
	if (!_dialogPageStack.empty())
		return _dialogPageStack.top();
	return _activePage;
}

void MohawkEngine_Zoombini::pauseEngineIntern(bool pause) {
	MohawkEngine::pauseEngineIntern(pause);
	if (pause && getCurrentPage())
		getCurrentPage()->onInputReset();
}

void MohawkEngine_Zoombini::syncSoundSettings() {
	Engine::syncSoundSettings();

	const bool musicEnabled = !_state || _state->getEnableMusic();
	const bool sfxEnabled = !_state || _state->getEnableSound();
	if (!musicEnabled)
		_mixer->muteSoundType(Audio::Mixer::kMusicSoundType, true);
	if (!sfxEnabled) {
		_mixer->muteSoundType(Audio::Mixer::kSFXSoundType, true);
		_mixer->muteSoundType(Audio::Mixer::kSpeechSoundType, true);
	}

	if (_midi)
		_midi->syncBgmVolume(musicEnabled);
}

MohawkMetaEngine_Zoombini::PaletteFilter MohawkEngine_Zoombini::getConfiguredPaletteFilter() const {
	// The original Macintosh binaries does not apply any palette filter.
	if (_relInfo.getPlatform() == Common::kPlatformMacintosh)
		return MohawkMetaEngine_Zoombini::PaletteFilter::kRawPalette;

	const int paletteFilterVal = ConfMan.getInt(MohawkMetaEngine_Zoombini::kOptionPaletteFilter);
	return static_cast<MohawkMetaEngine_Zoombini::PaletteFilter>(paletteFilterVal);
}

void MohawkEngine_Zoombini::applyGameSettings() {
	// Check MIDI settings
	if (_midiMhk && _midi) {
		const int midiSoundtrackVal = ConfMan.getInt(MohawkMetaEngine_Zoombini::kOptionMidiSoundtrack);
		const MohawkMetaEngine_Zoombini::MidiSoundtrack midiSoundtrack = MohawkMetaEngine_Zoombini::normalizeMidiSoundtrack(midiSoundtrackVal, getPlatform());
		// Detect MIDI archive selection change.
		if (_midiSoundtrackKind != midiSoundtrack) {
			// Reload MIDI archive then restart the BGM song if any was being played.
			const int16 songId = _midi->getPlayingResourceId();
			_midi->stop();

			loadMidiArchive();

			if (songId != ZmbResource::RESOURCE_NONE)
				_midi->playMidi(ZmbResource(ZmbResource::kSystem, songId));
		}
	}

	// Check if PRNG requires a reset.
	if (_rnd) {
		const int prngAlgorithmVal = ConfMan.getInt(MohawkMetaEngine_Zoombini::kOptionPrngAlgorithm);
		const MohawkMetaEngine_Zoombini::PrngAlgorithm prngAlgorithm = static_cast<MohawkMetaEngine_Zoombini::PrngAlgorithm>(prngAlgorithmVal);
		_rnd->setAlgorithm(prngAlgorithm);
	}

	// Check if the screen requires redraw.
	bool needsRedraw = false;
	if (_text && _text->applyFontSmoothing())
		needsRedraw = true;

	const MohawkMetaEngine_Zoombini::PaletteFilter paletteFilter = getConfiguredPaletteFilter();
	if (_paletteFilter != paletteFilter) {
		_paletteFilter = paletteFilter;
		if (_gfx) {
			_gfx->refreshPalette();
			needsRedraw = true;
		}
	}

	const int tickRateVal = ConfMan.getInt(MohawkMetaEngine_Zoombini::kOptionTickRate);
	const MohawkMetaEngine_Zoombini::TickRate tickRate = static_cast<MohawkMetaEngine_Zoombini::TickRate>(tickRateVal);
	if (_tickRate != tickRate) {
		const uint32 now = getTotalPlayTime();
		const uint32 currentFrame = getAnimationFrameCounter(now);
		_animationClockEpochTimeMs = now;
		_animationClockEpochFrame = currentFrame;
		_tickRate = tickRate;
		_lastPresentationLogicFrame = UINT32_MAX;
		if (tickRate == MohawkMetaEngine_Zoombini::TickRate::kAccurate60FPS)
			debug(1, "engine: using exact 60fps animation clock");
		else
			debug(1, "engine: using %u ms integer animation tick", kOriginalAnimateFrameTimeMs);

		needsRedraw = true;
	}

	const bool interpolationWasEnabled = isPosInterpolationEnabled();
	const bool posInterpolation = ConfMan.getBool(MohawkMetaEngine_Zoombini::kOptionPositionInterpolation);
	const MohawkMetaEngine_Zoombini::TargetFrameRate targetFrameRate =
		MohawkMetaEngine_Zoombini::normalizeTargetFrameRate(ConfMan.getInt(MohawkMetaEngine_Zoombini::kOptionTargetFrameRate));
	if (_posInterpolation != posInterpolation || _targetFrameRate != targetFrameRate) {
		_posInterpolation = posInterpolation;
		_targetFrameRate = targetFrameRate;
		_lastPresentationLogicFrame = UINT32_MAX;
		// Inactive interpolation options must not force an extra animation render pass.
		if (interpolationWasEnabled || isPosInterpolationEnabled())
			needsRedraw = true;
	}

	const bool colorBlindMode = ConfMan.getBool(MohawkMetaEngine_Zoombini::kOptionColorBlindMode);
	if (_colorBlindMode != colorBlindMode) {
		_colorBlindMode = colorBlindMode;
		needsRedraw = true;
	}

	_enhancedKbdShortcuts = ConfMan.getBool(MohawkMetaEngine_Zoombini::kOptionEnhancedKbdShortcuts);

	if (_state)
		updateMazeLayoutVariants();

	if (needsRedraw) {
		ZoombiniPage *page = getCurrentPage();
		if (page)
			page->scheduleForceRedraw();
	}
}

Common::KeymapArray MohawkEngine_Zoombini::initKeymaps(const char *target) {
	using namespace Common;

	// We cannot use _vm instance here, as this function is called from MetaEngine.
	const String guiOptions = ConfMan.get("guioptions", target);
	const String extra = ConfMan.get("extra", target);
	Common::Platform platform = parsePlatform(ConfMan.get("platform", target));
	const ZmbReleaseInfo::ShortcutLayout layout = ZmbReleaseInfo::getShortcutLayout(extra);

	// Remapping actions keep Options semantics even when the original gameplay shortcuts are selected.
	const Array<KeyCode> &keysSound = ZmbReleaseInfo::getShortcutKeys(ZmbReleaseInfo::ShortcutKind::kOptionsSound, layout);
	const Array<KeyCode> &keysMusic = ZmbReleaseInfo::getShortcutKeys(ZmbReleaseInfo::ShortcutKind::kOptionsMusic, layout);
	const Array<KeyCode> &keysStickyMouse = ZmbReleaseInfo::getShortcutKeys(ZmbReleaseInfo::ShortcutKind::kStickyMouse, layout);

	Keymap *defaultKeymap = new Keymap(Keymap::kKeymapTypeGame, "engine-default", _("Default game keymappings"));
	defaultKeymap->setPartialMatchAllowed(false);

	// The global keymap supplies left-stick cursor movement and RB cursor slowdown.
	// Start remains reserved for the global menu.
	Action *act;

	act = new Action(kStandardActionLeftClick, _("Left click"));
	act->setLeftClickEvent();
	act->addDefaultInputMapping("MOUSE_LEFT");
	act->addDefaultInputMapping("JOY_A");
	act->addDefaultInputMapping("JOY_RIGHT_TRIGGER");
	defaultKeymap->addAction(act);

	act = new Action(kStandardActionMiddleClick, _("Middle click"));
	act->setMiddleClickEvent();
	act->addDefaultInputMapping("MOUSE_MIDDLE");
	defaultKeymap->addAction(act);

	act = new Action(kStandardActionRightClick, _("Right click"));
	act->setRightClickEvent();
	act->addDefaultInputMapping("MOUSE_RIGHT");
	act->addDefaultInputMapping("JOY_LEFT_TRIGGER");
	defaultKeymap->addAction(act);

	act = new Action(kStandardActionOpenMainMenu, _("Ingame menu"));
	// Keep F5 as a page-visible key so original page handlers can own it first.
	// @ref MohawkEngine_Zoombini::processEvent opens the menu when the page leaves it unconsumed.
	act->setKeyEvent(KEYCODE_F5);
	act->addDefaultInputMapping("F5");
	defaultKeymap->addAction(act);

	act = new Action(kStandardActionSkip, _("Skip"));
	act->setKeyEvent(KeyState(KEYCODE_ESCAPE, ASCII_ESCAPE));
	act->addDefaultInputMapping("ESCAPE");
	act->addDefaultInputMapping("JOY_B");
	act->addDefaultInputMapping("JOY_Y");
	act->allowKbdRepeats();
	defaultKeymap->addAction(act);

	// Keep every "zoombini-keymap" context argument as a string literal.
	// xgettext cannot extract contextual translations when _c() receives
	// a variable or named constant.
	act = new Action(MohawkMetaEngine_Zoombini::kActionConfirm, _c("OK", "zoombini-keymap"));
	// JP release distinguishes the physical Return character from controller confirmation.
	if (layout == ZmbReleaseInfo::ShortcutLayout::kJapanese) {
		act->setKeyEvent(KeyState(KEYCODE_RETURN, 0));
	} else {
		act->setKeyEvent(KeyState(KEYCODE_RETURN, ASCII_RETURN));
		act->addDefaultInputMapping("RETURN");
	}
	act->addDefaultInputMapping("JOY_X");
	act->allowKbdRepeats();
	defaultKeymap->addAction(act);

	act = new Action(kStandardActionMoveUp, _("Up"));
	act->setKeyEvent(KEYCODE_UP);
	act->addDefaultInputMapping("UP");
	act->addDefaultInputMapping("JOY_UP");
	act->allowKbdRepeats();
	defaultKeymap->addAction(act);

	act = new Action(kStandardActionMoveDown, _("Down"));
	act->setKeyEvent(KEYCODE_DOWN);
	act->addDefaultInputMapping("DOWN");
	act->addDefaultInputMapping("JOY_DOWN");
	act->allowKbdRepeats();
	defaultKeymap->addAction(act);

	act = new Action(kStandardActionMoveLeft, _("Left"));
	act->setKeyEvent(KEYCODE_LEFT);
	act->addDefaultInputMapping("LEFT");
	act->addDefaultInputMapping("JOY_LEFT");
	act->allowKbdRepeats();
	defaultKeymap->addAction(act);

	act = new Action(kStandardActionMoveRight, _("Right"));
	act->setKeyEvent(KEYCODE_RIGHT);
	act->addDefaultInputMapping("RIGHT");
	act->addDefaultInputMapping("JOY_RIGHT");
	act->allowKbdRepeats();
	defaultKeymap->addAction(act);

	Keymap *shortcutKeymap = new Keymap(Keymap::kKeymapTypeGame, "zoombini", _c("Ingame Shortcuts", "zoombini-keymap"));
	shortcutKeymap->setPartialMatchAllowed(false);

	// Remappable shortcuts emit their original key events instead of changing engine state here.
	// The active page or dialog remains the authority for release, context, and state checks.
	act = new Action(kStandardActionOpenSettings, _c("Ingame Options", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_SLASH, '/'));
	act->addDefaultInputMapping("SLASH");
	act->addDefaultInputMapping("QUESTION");
	act->addDefaultInputMapping("JOY_LEFT_SHOULDER");
	shortcutKeymap->addAction(act);

	act = new Action(MohawkMetaEngine_Zoombini::kActionToggleDialogAndSfx, _c("Toggle SFX", "zoombini-keymap"));
	act->setKeyEvent(KeyState(keysSound[0], keysSound[0], KBD_CTRL));
	for (KeyCode key : keysSound)
		act->addDefaultInputMapping(String::format("C+%c", static_cast<char>(key)));
	shortcutKeymap->addAction(act);

	act = new Action(MohawkMetaEngine_Zoombini::kActionToggleMusic, _c("Toggle BGM", "zoombini-keymap"));
	act->setKeyEvent(KeyState(keysMusic[0], keysMusic[0], KBD_CTRL));
	for (KeyCode key : keysMusic)
		act->addDefaultInputMapping(String::format("C+%c", static_cast<char>(key)));
	shortcutKeymap->addAction(act);

	act = new Action(MohawkMetaEngine_Zoombini::kActionToggleStickyMouse, _c("Toggle sticky mouse", "zoombini-keymap"));
	act->setKeyEvent(KeyState(keysStickyMouse[0], keysStickyMouse[0], KBD_CTRL));
	for (KeyCode key : keysStickyMouse)
		act->addDefaultInputMapping(String::format("C+%c", static_cast<char>(key)));
	shortcutKeymap->addAction(act);

	act = new Action(MohawkMetaEngine_Zoombini::kActionToggleAutoStickyMouse, _c("Toggle auto sticky mouse", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_u, 'u', KBD_CTRL));
	act->addDefaultInputMapping("C+u");
	shortcutKeymap->addAction(act);

	act = new Action(MohawkMetaEngine_Zoombini::kActionToggleTransitions, _c("Toggle transitions", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_t, 't', KBD_CTRL));
	act->addDefaultInputMapping("C+t");
	shortcutKeymap->addAction(act);

	act = new Action(MohawkMetaEngine_Zoombini::kActionToggleLessMoreAction, _c("Toggle action level", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_g, 'g', KBD_CTRL));
	act->addDefaultInputMapping("C+g");
	shortcutKeymap->addAction(act);

	act = new Action(MohawkMetaEngine_Zoombini::kActionToggleCursor, _c("Toggle cursor", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_h, 'h', KBD_CTRL));
	act->addDefaultInputMapping("C+h");
	shortcutKeymap->addAction(act);

	if (guiOptions.contains(getGameGUIOptionsDescriptionLanguage(JA_JPN))) { // v1.0JP only
		// Ctrl+M toggles future name generation language (Japanese vs Latin); Ctrl+D/E/F/J changes the game language.
		act = new Action(MohawkMetaEngine_Zoombini::kActionToggleJapaneseNames, _c("Toggle Japanese/Latin name generation", "zoombini-keymap"));
		act->setKeyEvent(KeyState(KEYCODE_m, 'm', KBD_CTRL));
		act->addDefaultInputMapping("C+m");
		shortcutKeymap->addAction(act);
	}

	// F1 replays the puzzle instruction voice selected for the current page.
	act = new Action(MohawkMetaEngine_Zoombini::kActionReplayPuzzleInstructions, _c("Replay puzzle instructions SFX", "zoombini-keymap"));
	act->setKeyEvent(KEYCODE_F1);
	act->addDefaultInputMapping("F1");
	act->addDefaultInputMapping("JOY_RIGHT_STICK");
	shortcutKeymap->addAction(act);

	if (ZmbReleaseInfo::isExtraFamily(extra, ZmbReleaseInfo::Family::kTlcV20)) {
		// TLC v2 adds page narration to the Help dialog and exposes its Ctrl+A toggle.
		act = new Action(MohawkMetaEngine_Zoombini::kActionToggleHelpDialogNarration, _c("Toggle Help dialog narration", "zoombini-keymap"));
		act->setKeyEvent(KeyState(KEYCODE_a, 'a', KBD_CTRL));
		act->addDefaultInputMapping("C+a");
		shortcutKeymap->addAction(act);

		// ScummVM preserves the TLC v2 toggle state and notifications, but does
		// not implement TouchSense hardware feedback.
		act = new Action(MohawkMetaEngine_Zoombini::kActionToggleTouchSense, _c("Toggle Immersion TouchSense (not implemented)", "zoombini-keymap"));
		act->setKeyEvent(KeyState(KEYCODE_k, 'k', KBD_CTRL));
		act->addDefaultInputMapping("C+k");
		shortcutKeymap->addAction(act);
	}

	act = new Action(MohawkMetaEngine_Zoombini::kActionPracticeMode, _c("Toggle practice mode (Map)", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_p, 'p', KBD_CTRL));
	act->addDefaultInputMapping("C+p");
	shortcutKeymap->addAction(act);

	// The keymapper emits Ctrl+N/L/S/Q for New, Load, Save, and Quit on every target.
	// A target configured for Macintosh also binds Command+N/L/S/Q to those
	// actions, so both inputs use the same gameplay and Options handlers.
	act = new Action(MohawkMetaEngine_Zoombini::kActionNewGame, _c("New game", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_n, 'n', KBD_CTRL));
	act->addDefaultInputMapping("C+n");
	if (platform == kPlatformMacintosh)
		act->addDefaultInputMapping("M+n");
	shortcutKeymap->addAction(act);

	act = new Action(kStandardActionLoad, _c("Load game", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_l, 'l', KBD_CTRL));
	act->addDefaultInputMapping("C+l");
	if (platform == kPlatformMacintosh)
		act->addDefaultInputMapping("M+l");
	shortcutKeymap->addAction(act);

	act = new Action(kStandardActionSave, _c("Save game", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_s, 's', KBD_CTRL));
	act->addDefaultInputMapping("C+s");
	if (platform == kPlatformMacintosh)
		act->addDefaultInputMapping("M+s");
	shortcutKeymap->addAction(act);

	act = new Action(MohawkMetaEngine_Zoombini::kActionRemoveSave, _c("Delete game", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_r, 'r', KBD_CTRL));
	act->addDefaultInputMapping("C+r");
	shortcutKeymap->addAction(act);

	act = new Action(MohawkMetaEngine_Zoombini::kActionQuit, _c("Quit", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_q, 'q', KBD_CTRL));
	act->addDefaultInputMapping("C+q");
	if (platform == kPlatformMacintosh)
		act->addDefaultInputMapping("M+q");
	shortcutKeymap->addAction(act);

	// In built-in debug mode this exact game binding takes priority over the host's Ctrl+Z quit binding.
	Keymap *debugKeymap = new Keymap(Keymap::kKeymapTypeGame, MohawkMetaEngine_Zoombini::kBuiltinDebugKeymapId, _("Debug"));
	debugKeymap->setEnabled(false);
	debugKeymap->setPartialMatchAllowed(false);
	act = new Action("TOGGLE_RUNNER_BACKDROP", _c("Toggle runner backdrop", "zoombini-keymap"));
	act->setKeyEvent(KeyState(KEYCODE_z, 'z', KBD_CTRL));
	act->addDefaultInputMapping("C+z");
	debugKeymap->addAction(act);

	KeymapArray keymaps;
	keymaps.push_back(defaultKeymap);
	keymaps.push_back(shortcutKeymap);
	keymaps.push_back(debugKeymap);
	return keymaps;
}

bool MohawkEngine_Zoombini::useEnhancedKbdShortcuts() const {
	return _enhancedKbdShortcuts;
}

void MohawkEngine_Zoombini::updateMazeLayoutVariants() {
	ZoombiniGameState::MazeLayoutVariantState &variants = _state->getMazeLayoutVariantState();
	const bool randomizeInitialLayout = ConfMan.getBool(MohawkMetaEngine_Zoombini::kOptionMazeRandomizeInitialLayout);
	const bool restoreUnusedL4Layout = ConfMan.getBool(MohawkMetaEngine_Zoombini::kOptionMazeRestoreUnusedL4Layout);
	const bool resetAllVariants = !variants._initialVariantsSelected || variants._randomizeInitialLayout != randomizeInitialLayout;
	if (!resetAllVariants && variants._restoreUnusedL4Layout == restoreUnusedL4Layout)
		return;

	// Use system time so layout selection does not consume gameplay RNG state.
	const uint32 entryMillis = randomizeInitialLayout ? _system->getMillis() : 0;
	const int16 baseAltVariant = static_cast<int16>(entryMillis % 2);
	if (resetAllVariants) {
		// Practice mode can switch levels, so each level needs its own selector.
		variants._level1 = baseAltVariant;
		variants._level2 = baseAltVariant;
		variants._level3 = baseAltVariant;
	}

	if (randomizeInitialLayout) {
		if (restoreUnusedL4Layout) {
			// Level 4 uses 0 for Base, 1 for Restored, and 2 for Alt.
			variants._level4 = static_cast<int16>(entryMillis % 3);
		} else {
			// Without Restored, map the shared Alt choice from 1 to Level 4's index 2.
			variants._level4 = static_cast<int16>(baseAltVariant * 2);
		}
	} else {
		variants._level4 = 0;
	}

	variants._initialVariantsSelected = true;
	variants._randomizeInitialLayout = randomizeInitialLayout;
	variants._restoreUnusedL4Layout = restoreUnusedL4Layout;
}

uint32 MohawkEngine_Zoombini::getAnimationFrameCounter(uint32 timeMs) const {
	// Let's avoid floating-point math, since ScummVM can be ported to everywhere.
	const uint32 elapsed = timeMs - _animationClockEpochTimeMs;
	switch (_tickRate) {
	case MohawkMetaEngine_Zoombini::TickRate::kAccurate60FPS: // 16.6667ms mode (perfect 60FPS for modern displays)
		return _animationClockEpochFrame + static_cast<uint32>((static_cast<uint64>(elapsed) * kAnimateFrameRate) / kAnimationClockTimeBaseMs);
		break;
	case MohawkMetaEngine_Zoombini::TickRate::kOriginal17ms: // 17ms mode (faithful to original Zoombini engine, 58.8235FPS)
	default:
		return _animationClockEpochFrame + elapsed / kOriginalAnimateFrameTimeMs;
		break;
	}
}

uint64 MohawkEngine_Zoombini::getAnimationFrameTime(uint32 timeMs) const {
	// Keep the fraction discarded by the integer tick counter: 1000 units per logic tick, or 60 units per elapsed millisecond.
	const uint32 elapsed = timeMs - _animationClockEpochTimeMs;
	return static_cast<uint64>(_animationClockEpochFrame) * kAnimationClockTimeBaseMs + static_cast<uint64>(elapsed) * kAnimateFrameRate;
}

bool MohawkEngine_Zoombini::isPosInterpolationEnabled() const {
	return _posInterpolation && _tickRate == MohawkMetaEngine_Zoombini::TickRate::kAccurate60FPS;
}

uint32 MohawkEngine_Zoombini::getTargetFrameRate() const {
	return isPosInterpolationEnabled() ? static_cast<uint32>(_targetFrameRate) : kAnimateFrameRate;
}

void MohawkEngine_Zoombini::delayPresentationFrame(uint32 rate) {
	const uint32 elapsed = getTotalPlayTime() - _animationClockEpochTimeMs;
	_system->delayMillis(getPresentationDelay(elapsed, rate));
}

uint32 MohawkEngine_Zoombini::getPresentationDelay(uint32 elapsed, uint32 rate) {
	const uint64 nextSlot = static_cast<uint64>(elapsed) * rate / kAnimationClockTimeBaseMs + 1;
	const uint64 deadline = (nextSlot * kAnimationClockTimeBaseMs + rate - 1) / rate;
	return static_cast<uint32>(deadline - elapsed);
}

MohawkArchive *MohawkEngine_Zoombini::loadSystemArchive() {
	MohawkArchive *mhkArchive = new MohawkArchive();

	Common::Path mhkPath = Common::Path(_mhkArchiveRoot).append(ZMB_MHK_ZOOMBINI);
	if (mhkArchive->openFile(mhkPath))
		return mhkArchive;

	delete mhkArchive;
	error("engine: cannot open or parse required resource file '%s'", mhkPath.toString().c_str());
	return nullptr;
}

MohawkArchive *MohawkEngine_Zoombini::loadHelpArchive() {
	MohawkArchive *mhkArchive = new MohawkArchive();
	if (!mhkArchive->openFile(Common::Path(ZMB_MHK_HELP))) {
		delete mhkArchive;
		warning("engine: cannot open TLC help voice archive '%s'", ZMB_MHK_HELP);
		return nullptr;
	}

	return mhkArchive;
}

MohawkArchive *MohawkEngine_Zoombini::loadMusicArchive() {
	MohawkArchive *mhkArchive = new MohawkArchive();
	const Common::Path archivePath = Common::Path(_mhkArchiveRoot).append(ZMB_MHK_MUSIC);
	if (mhkArchive->openFile(archivePath))
		return mhkArchive;

	delete mhkArchive;
	error("engine: cannot open or parse required resource file '%s'", archivePath.toString().c_str());
	return nullptr;
}

MohawkArchive *MohawkEngine_Zoombini::loadMidiArchive() {
	if (!_relInfo.isV1())
		return nullptr;

	const int midiSoundtrackVal = ConfMan.getInt(MohawkMetaEngine_Zoombini::kOptionMidiSoundtrack);
	MohawkMetaEngine_Zoombini::MidiSoundtrack midiSoundtrack = MohawkMetaEngine_Zoombini::normalizeMidiSoundtrack(midiSoundtrackVal, getPlatform());

	// MIDI archive is loaded, and the selected MIDI archive config have not changed.
	if (_midiMhk && _midiSoundtrackKind == midiSoundtrack)
		return _midiMhk; // Reuse the cached _midiMhk.

	// Create a new _midiMhk archive instance.
	if (_midiMhk) {
		delete _midiMhk;
		_midiMhk = nullptr;
	}

	const char *archiveName = MohawkMetaEngine_Zoombini::getMidiArchiveName(midiSoundtrack);
	const Common::Path archivePath = Common::Path(_mhkArchiveRoot).append(archiveName);

	MohawkArchive *mhkArchive = new MohawkArchive();
	if (!mhkArchive->openFile(archivePath)) {
		delete mhkArchive;
		error("engine: cannot open or parse required resource file '%s'", archivePath.toString().c_str());
		return nullptr;
	}

	_midiMhk = mhkArchive;
	_midiSoundtrackKind = midiSoundtrack;
	return _midiMhk;
}

bool MohawkEngine_Zoombini::debugRetryPuzzle() {
	if (!_state->isGameStateReady())
		return false;

	// Active page is not a puzzle.
	if (!dynamic_cast<ZoombiniPuzzle *>(_activePage))
		return false;

	// The page is in a transition, or a dialog is open.
	if (!_pageQueue.empty() || _activePage->isClosed() || hasDialogOpened())
		return false;

	// Do not retry while quitting is requested or already in progress.
	if (_quitEventState != kQuitEventNone || _pendingQuitRequest != kPendingQuitNone || shouldQuit())
		return false;

	// Preserve every current party member.
	_activePage->saveSnoidsToPack(true);

	// Journey mode retains ordinary dirty tracking and offers to save before quitting.
	if (!_state->inPracticeMode()) {
		_state->getCurrentState()._isDirty = true;
		_state->markSaveBeforeQuitPending();
	}

	// Reopen the same puzzle through the normal page lifecycle.
	// Keep the destination unchanged even in the v1.0US demo's practice mode.
	queueNextPage(_activePage->getPageType());
	_activePage->close();
	return true;
}

void MohawkEngine_Zoombini::loadNextPage() {
	// Finish an in-progress quit at the page boundary before loading another page.
	if (_quitEventState == kQuitEventRunning) {
		_quitEventState = kQuitEventDone;
		return;
	}

	// Remember whether there was an active page before clearing _activePage.
	// Used in the loading cursor check.
	const bool replacingPage = _activePage != nullptr;

	// Page picker needs to know whether the outgoing page is the map.
	const bool leavingToMap = replacingPage && _activePage->getPageType() == ZoombiniPageType::kRodMap;

	// Release the outgoing page, then recheck IME composition with that page gone.
	if (_activePage) {
		delete _activePage;
		_activePage = nullptr;
		updateImeCompositionState();
	}

	// Clear the outgoing page's pixels before presenting the loading screen.
	_gfx->clearScreens();

	// GraphicsManager's page-image caches are keyed only by the 16-bit resource id.
	// Page archives reuse those ids, so invalidate both page tBMP caches between page replacement.
	// @ref ZoombiniGraphics keeps system-archive images in separate caches.
	_gfx->clearCache();

	// Apply a deferred language switch, if any has been requested.
	if (_pendingLangSwitch != Common::UNK_LANG)
		applyPendingLanguageSwitch();

	// On the last fade-out frame, the event manager can flag a quit or launcher-return while the engine still defers handling the event.
	// For example, the v1.0BR demo can close a puzzle this way without queuing another page.
	// So in that case, complete the shutdown before popping the queue.
	if (_pageQueue.empty() && shouldQuit()) {
		_quitEventState = kQuitEventDone;
		return;
	}

	// Show the busy cursor during a page replacement.
	if (replacingPage) {
		_gfx->startMouseCursorEyeAnimation();
		_pageLoadingCursorStopFrame = 0;
		// Advance the persistent busy-cursor schedule at the page boundary before archive and page init begins.
		const uint32 currentFrame = getAnimationFrameCounter(getTotalPlayTime());
		_gfx->runMouseCursorEyeAnimationFrame(currentFrame);
		// Present the black loading boundary with the pose selected by that tick.
		_system->updateScreen();
	}

	// Read the palette filter before the new page loads its first palette.
	_paletteFilter = getConfiguredPaletteFilter();

	assert(!_pageQueue.empty());
	ZoombiniPageType nextPageType = _pageQueue.pop();

	// A new page resumes ordinary rendering and starts its own path inspection.
	_btiDbgRtState._stepMode = false;
	_btiDbgRtState._stepAdvanceRequested = false;
	_btiDbgRtState._stepRunnerPosition = 0;
	_btiDbgRtState._runnerBackdropMode = false;
	_btiDbgRtState._pathCycleIndex = 0;

	// End the active practice session before returning to the map.
	if (nextPageType == ZoombiniPageType::kRodMap)
		_state->endPracticeState();

	// Construct the new page instance for the queued next page.
	ZoombiniPage *page;
	switch (nextPageType) {
	case ZoombiniPageType::kLogo:
		page = new ZoombiniTransitionLogo(this);
		break;
	case ZoombiniPageType::kRodMap:
		page = new ZoombiniInteractiveRodMap(this);
		break;
	case ZoombiniPageType::kXfer:
		page = new ZoombiniTransitionXfer(this);
		break;
	case ZoombiniPageType::kPicker:
		page = new ZoombiniShelterPicker(this, leavingToMap);
		break;
	case ZoombiniPageType::kEasterEggSA:
		page = new ZoombiniEasterEggSA(this);
		break;
	case ZoombiniPageType::kEasterEggSB:
		page = new ZoombiniEasterEggSB(this);
		break;
	case ZoombiniPageType::kBasecamp1:
		page = new ZoombiniShelterBasecampOne(this);
		break;
	case ZoombiniPageType::kTown:
		page = new ZoombiniShelterTown(this);
		break;
	case ZoombiniPageType::kBasecamp2:
		page = new ZoombiniShelterBasecampTwo(this);
		break;
	case ZoombiniPageType::kBridge:
		page = new ZoombiniPuzzleBridge(this);
		break;
	case ZoombiniPageType::kCaves:
		page = new ZoombiniPuzzleCaves(this);
		break;
	case ZoombiniPageType::kPizza:
		page = new ZoombiniPuzzlePizza(this);
		break;
	case ZoombiniPageType::kFerry:
		page = new ZoombiniPuzzleFerry(this);
		break;
	case ZoombiniPageType::kLilly:
		page = new ZoombiniPuzzleLilly(this);
		break;
	case ZoombiniPageType::kSlides:
		page = new ZoombiniPuzzleSlides(this);
		break;
	case ZoombiniPageType::kFleens:
		page = new ZoombiniPuzzleFleens(this);
		break;
	case ZoombiniPageType::kHotel:
		page = new ZoombiniPuzzleHotel(this);
		break;
	case ZoombiniPageType::kNet:
		// The v2.0US demo starts a page instance with a fresh active pack.
		if (_relInfo.isDemo(ZmbReleaseInfo::Family::kTlcV20))
			_state->generateRandomPack();
		page = new ZoombiniPuzzleNet(this);
		break;
	case ZoombiniPageType::kTunnels:
		page = new ZoombiniPuzzleTunnels(this);
		break;
	case ZoombiniPageType::kSmoke:
		page = new ZoombiniPuzzleSmoke(this);
		break;
	case ZoombiniPageType::kMaze:
		page = new ZoombiniPuzzleMaze(this);
		break;
	default:
		error("engine: invalid queued page: %d", static_cast<int32>(nextPageType));
		break;
	}

	// Make the new page the target for frame updates and game input before initializing it.
	_activePage = page;

	// Record the gameplay location in the active Journey or Practice state for route tracking.
	// Journey saves use this location to resume at the map, a shelter, or a puzzle.
	if (page->getPageCategory() == ZoombiniPageCategory::kInteractive)
		_state->getCurrentState().setCurrentPageType(nextPageType);

	// Start tracking a perfect clear when entering the first puzzle of a oute.
	if (_state->inPracticeMode()) {
		// In practice mode, always clear.
		_state->_perfectRouteClearFlag = false;
	} else {
		// Set to true when entering the first puzzle of a route.
		// Do not touch it in other puzzles.
		switch (nextPageType) {
		case ZoombiniPageType::kBridge:
		case ZoombiniPageType::kFerry:
		case ZoombiniPageType::kFleens:
		case ZoombiniPageType::kCaves:
			_state->_perfectRouteClearFlag = true;
			break;
		default:
			break;
		}
	}

	// Init the page instance before activating it.
	page->open();
	page->setBackgroundMusic();
	page->setBackgroundBitmap();
	page->initStates();
	page->loadFeatures();
	page->initSfxGroupFlags();
	if (page->requiresFidgetActivityResetOnLoad())
		resetFidgetActivity();
	page->initHelpPrompt();
	page->activatePage();

	page->onFadeIn();

	// TLC v2.0 keeps the loading cursor through the post-load delay.
	// Other releases restore the default here for pages without a fade.
	// The frame loop handles restoration at the end of a queued fade.
	if (replacingPage && _relInfo.isFamily(ZmbReleaseInfo::Family::kTlcV20)) {
		uint32 currentFrame = getAnimationFrameCounter(getTotalPlayTime());
		_pageLoadingCursorStopFrame = currentFrame + kTlcV2BusyCursorStopDelay;
	} else if (replacingPage && !_gfx->isFading()) {
		_gfx->stopMouseCursorEyeAnimation();
	}

	// Apply the new input owner's IME composition preference.
	updateImeCompositionState();
}

void MohawkEngine_Zoombini::addPageArchive(Archive *archive) {
	_mhk.push_back(archive);
	debugC(2, MohawkEngine_Zoombini::kDebugPage02, "engine: added page archive; active archive count is %u", _mhk.size());
}

void MohawkEngine_Zoombini::removePageArchive(Archive *archive) {
	for (uint i = 0; i < _mhk.size(); i++) {
		if (archive != _mhk[i])
			continue;
		_mhk.remove_at(i);
		delete archive;
		debugC(2, MohawkEngine_Zoombini::kDebugPage02, "engine: removed page archive; active archive count is %u", _mhk.size());
		return;
	}

	error("engine: removeArchive didn't find archive %p, now size: %u", reinterpret_cast<void *>(archive), _mhk.size());
	return;
}

void MohawkEngine_Zoombini::clearPageArchives() {
	MohawkEngine::closeAllArchives();
}

bool MohawkEngine_Zoombini::consumeDemoStartupLogoReveal() {
	if (!_relInfo.isDemo(ZmbReleaseInfo::Family::kTlcV20) || !_demoStartupLogoRevealPending)
		return false;

	_demoStartupLogoRevealPending = false;
	return true;
}

Common::Language MohawkEngine_Zoombini::getLanguage() const {
	return _relInfo.getLanguage();
}

void MohawkEngine_Zoombini::requestLanguageSwitch(Common::Language destLang) {
	if (!_relInfo.hasLangSwitch() || destLang == getLanguage())
		return;
	if (hasDialogOpened() || !_pageQueue.empty() || shouldQuit())
		return;
	if (_pendingLangSwitch != Common::UNK_LANG)
		return;

	if (_state->inPracticeMode()) {
		const Common::U32String message = _text->getLocalizedString(ZoombiniText::kDialogBodyCannotSwitchLangInPractice);
		loadModalDialog(new ZoombiniDialogMsgBox(this, message, ZoombiniText::kDialogButtonLangSwitchCancel, ZoombiniText::kNone));
		return;
	}

	ZoombiniText::Key messageKey = ZoombiniText::kDialogBodySwitchLang;
	if (_state->needsSaveBeforeQuit())
		messageKey = ZoombiniText::kDialogBodySwitchLangUnsaved;
	const Common::U32String message = _text->getLocalizedString(messageKey);
	ZoombiniDialog *dialog = new ZoombiniDialogMsgBox(this, message, ZoombiniText::kDialogButtonLangSwitchChange, ZoombiniText::kDialogButtonLangSwitchCancel);
	const ZoombiniDialogResult result = loadModalDialog(dialog);
	if (result != ZoombiniDialogResult::kYes || shouldQuit())
		return;

	ZoombiniText::Key failureKey = ZoombiniText::kNone;
	if (!_relInfo.hasMultipleLangResources())
		failureKey = ZoombiniText::kSvmDialogBodyLangSwitchUnsupported;
	else if (!hasLanguageArchives(destLang))
		failureKey = ZoombiniText::kSvmDialogBodyLangSwitchMissingArchives;
	if (failureKey != ZoombiniText::kNone) {
		const Common::U32String msgStr = _text->getLocalizedString(failureKey);
		loadModalDialog(new ZoombiniDialogMsgBox(this, msgStr));
		return;
	}

	_pendingLangSwitch = destLang;
	// The EU release replays the title movie before opening a fresh Picker.
	setNextPage(ZoombiniPageType::kLogo);
	_activePage->close();
}

void MohawkEngine_Zoombini::applyPendingLanguageSwitch() {
	// Consume the request after the previous page and its dialogs have been destroyed.
	assert(!_activePage && _dialogPageStack.empty());
	const Common::Language language = _pendingLangSwitch;
	_pendingLangSwitch = Common::UNK_LANG;
	const ZoombiniText::NameGenMode nameGenerationMode = _text->getNameGenMode();

	// Stop playback and release the previous language's MIDI archive and text/font state.
	_video->stopVideos();
	_sound->releaseAllLoadedSounds();
	_midi->stopMidi();
	delete _midiMhk;
	_midiMhk = nullptr;
	delete _text;
	_text = nullptr;

	// Invalidate system images and decoded scripts before closing their archive.
	_gfx->clearCommonCache();
	_systemDecodedScrbCache.clear();
	_systemDecodedScrsCache.clear();
	delete _sysMhk;
	_sysMhk = nullptr;

	// Select the new resource directory and reload archives, shape offsets, text and fonts.
	if (!_relInfo.setLanguage(language))
		error("engine: invalid pending language change");
	selectArchiveRoot();

	// Reload MIDI first, preserving the behavior of original releases.
	loadMidiArchive();
	_sysMhk = loadSystemArchive();
	loadSystemShapeOffsets();
	_text = new ZoombiniText(this);
	_text->initNameGenMode();
	_text->setNameGenMode(nameGenerationMode);

	// Reload cursor resources from the new system archive.
	delete _cursor;
	ZoombiniCursorManager *cursor = new ZoombiniCursorManager(this);
	cursor->preloadCursors();
	_cursor = cursor;
	_cursor->setDefaultCursor();
	_cursor->showCursor();

	// Reset built-in debug modes and start a fresh journey without clearing the save roster.
	_btiDbgRtState = ZmbBuiltinDebugRuntimeState();
	_builtinMidiTestMode = false;
	_state->resetForNewGame();

	// Japanese packages return to Japanese on the next launch without changing the target setting.
	if (_relInfo.hasLauncherLangSelection()) {
		Common::Language configLanguage = language;
		if (configLanguage == Common::EN_GRB) // Normalize EN_GRB into EN_ANY.
			configLanguage = Common::EN_ANY;
		ConfMan.set("language", Common::getLanguageCode(configLanguage));
		ConfMan.flushToDisk();
	}
	debugC(1, kDebugPage02, "engine: changed language to %s", Common::getLanguageCode(language));
}

void MohawkEngine_Zoombini::setNextPage(ZoombiniPageType type) {
	// Demo practice pages return to their route map instead of entering an archive that the demo does not ship.
	// Preserve direct debugger jumps to the demo's SA and SB minigames.
	if (_relInfo.hasDemoPracticeMap() && _state->inPracticeMode() &&
		_activePage && _activePage->getPageType() != ZoombiniPageType::kRodMap &&
		type != ZoombiniPageType::kPicker && type != ZoombiniPageType::kLogo &&
		type != ZoombiniPageType::kEasterEggSA && type != ZoombiniPageType::kEasterEggSB)
		type = ZoombiniPageType::kRodMap;

	// The transition option skips the XFER scene during normal progression.
	if (type == ZoombiniPageType::kXfer &&
		!_debugPreserveActivePackOnXferClose && !_state->getEnableTransitions()) {
		const ZmbXferRouteInfo *routeInfo = ZmbXferRouteInfo::getZmbXferRouteInfo(_xferSrcPage);
		if (routeInfo) {
			const ZmbDestPageKind destPage = routeInfo->destPage;
			_state->markXferContainerArrival(_xferSrcPage, *routeInfo);

			_xferSrcPage = ZmbSrcPageKind::kMinus1;
			type = static_cast<ZoombiniPageType>(destPage);
		}
	}

	// Mark normal interactive page changes as needing the save-before-quit prompt.
	// The load path consumes a one-transition guard.
	// Basecamp 1 and Basecamp 2 then set the marker again in their own setup routines.
	if (_activePage && _activePage->getPageCategory() == ZoombiniPageCategory::kInteractive && !_state->inPracticeMode()) {
		if (!_state->consumeSaveBeforeQuitMarkSuppression())
			_state->markSaveBeforeQuitPending();
	}

	queueNextPage(type);
}

void MohawkEngine_Zoombini::queueNextPage(ZoombiniPageType type) {
	_pageQueue.clear();
	_pageQueue.push(type);
	debugC(2, MohawkEngine_Zoombini::kDebugPage02, "engine: queued page type %d", static_cast<int>(type));

	// A page transition replaces the original engine's shared page and dialog runners.
	// ScummVM dialogs instead own nested synchronous loops, so mark every modal layer
	// closed and let those loops unwind without deleting a dialog from its callback.
	for (uint32 i = 0; i < _dialogPageStack.size(); i++)
		_dialogPageStack[i]->close();
}

bool MohawkEngine_Zoombini::hasDialogOpened() const {
	return !_dialogPageStack.empty();
}

bool MohawkEngine_Zoombini::hasSaveLoadDialogOpened() const {
	for (uint32 i = 0; i < _dialogPageStack.size(); i++) {
		switch (_dialogPageStack[i]->getPageType()) {
		case ZoombiniPageType::kDialogLoad:
		case ZoombiniPageType::kDialogSave:
			return true;
		default:
			break;
		}
	}

	return false;
}

void MohawkEngine_Zoombini::openOptionsDialog() {
	ZoombiniDialog *dialogPage = new ZoombiniDialogOptions(this);
	loadModalDialog(dialogPage);
}

bool MohawkEngine_Zoombini::finishV10BrDemoComponent() {
	if (!_relInfo.isDemo(ZmbReleaseInfo::Family::kEuropeV1x, Common::EN_GRB))
		return false;
	// Return through the main loop so a chained Director launcher can resume.
	ConfMan.setBool("confirm_exit", false, Common::ConfigManager::kTransientDomain);
	Common::Event event;
	event.type = Common::EVENT_RETURN_TO_LAUNCHER;
	_system->getEventManager()->pushEvent(event);
	return true;
}

void MohawkEngine_Zoombini::queueQuitEvent() {
	Common::Event event;
	event.type = Common::EVENT_QUIT;
	_system->getEventManager()->pushEvent(event);
}

void MohawkEngine_Zoombini::requestQuit() {
	if (_quitEventState != kQuitEventNone || _pendingQuitRequest != kPendingQuitNone || shouldQuit())
		return;

	// Open the quit confirmation only for the Options dialog's Quit button.
	// Ctrl+Q and window-close events do not open this first confirmation.
	if (_dialogPageStack.empty() || _dialogPageStack.top()->getPageType() != ZoombiniPageType::kDialogOptions)
		return;

	if (openMsgBoxDialog(ZoombiniMsgBoxType::kAskReallyQuit) != ZoombiniDialogResult::kYes)
		return;

	// Close Options after confirmation, then request shutdown once the matching ScummVM dialog has closed.
	_pendingQuitRequest = kPendingQuitCloseOptions;
}

void MohawkEngine_Zoombini::requestMainMenuSaveLoadDialog(bool loadDialog) {
	_pendingMainMenuSaveLoadDialog = loadDialog ? kPendingMainMenuLoadDialog : kPendingMainMenuSaveDialog;
}

void MohawkEngine_Zoombini::processPendingMainMenuSaveLoadDialog() {
	const PendingMainMenuSaveLoadDialog pendingDialog = _pendingMainMenuSaveLoadDialog;
	_pendingMainMenuSaveLoadDialog = kPendingMainMenuSaveLoadNone;

	if (pendingDialog == kPendingMainMenuSaveDialog)
		openSaveDialog();
	else if (pendingDialog == kPendingMainMenuLoadDialog)
		openLoadDialogWithSavePrompt();
}

bool MohawkEngine_Zoombini::canOpenSaveLoadDialog() const {
	return _activePage && _activePage->canOpenSaveLoadDialog();
}

ZoombiniDialogResult MohawkEngine_Zoombini::openSaveDialog() {
	if (hasSaveLoadDialogOpened())
		return ZoombiniDialogResult::kNo;

	if (!canOpenSaveLoadDialog()) {
		showSaveLoadUnavailableMessage();
		return ZoombiniDialogResult::kNo;
	}

	if (_state->inPracticeMode()) {
		openMsgBoxDialog(ZoombiniMsgBoxType::kAlertCannotSaveInPractice);
		return ZoombiniDialogResult::kNo;
	}

	if (_state->hasDebugStateMutatedSaveHardBlock()) {
		openMsgBoxDialog(Common::U32String("Cannot save after\rShift+Generate.\rStart a new game or load a save."));
		return ZoombiniDialogResult::kNo;
	}

	if (_state->hasDebugStateMutatedSaveSoftBlock()) {
		ZoombiniDialogResult res = openConfirmMsgBoxDialog(_text->getLocalizedString(ZoombiniText::kSvmDialogBodyAskSaveAfterDebugStateMutation));
		if (res != ZoombiniDialogResult::kYes)
			return ZoombiniDialogResult::kNo;
	}

	ZoombiniDialog *dialogPage = new ZoombiniDialogSave(this);
	return loadModalDialog(dialogPage);
}

ZoombiniDialogResult MohawkEngine_Zoombini::openLoadDialog(bool newGameMode) {
	if (hasSaveLoadDialogOpened())
		return ZoombiniDialogResult::kNo;

	if (!canOpenSaveLoadDialog()) {
		showSaveLoadUnavailableMessage();
		return ZoombiniDialogResult::kNo;
	}

	if (_state->inPracticeMode()) {
		openMsgBoxDialog(ZoombiniMsgBoxType::kAlertCannotLoadInPractice);
		return ZoombiniDialogResult::kNo;
	}

	if (_state->_r.getEntryCount() == 0) {
		openMsgBoxDialog(ZoombiniMsgBoxType::kAlertNoSavedGame);
		return ZoombiniDialogResult::kNo;
	}

	ZoombiniDialog *dialogPage = new ZoombiniDialogLoad(this, newGameMode);
	return loadModalDialog(dialogPage);
}

ZoombiniDialogResult MohawkEngine_Zoombini::openLoadDialogWithSavePrompt() {
	if (hasSaveLoadDialogOpened())
		return ZoombiniDialogResult::kNo;

	if (!canOpenSaveLoadDialog()) {
		showSaveLoadUnavailableMessage();
		return ZoombiniDialogResult::kNo;
	}

	if (_state->getGeneratedZoombiniCount() != 0 && !_state->hasDebugStateMutatedSaveHardBlock()) {
		if (openMsgBoxDialog(ZoombiniMsgBoxType::kAskSaveCurrentGame) == ZoombiniDialogResult::kYes)
			openSaveDialog();
	}

	return openLoadDialog();
}

ZoombiniDialogResult MohawkEngine_Zoombini::openMsgBoxDialog(ZoombiniMsgBoxType type) {
	ZoombiniDialog *dialogPage = new ZoombiniDialogMsgBox(this, type);
	return loadModalDialog(dialogPage);
}

ZoombiniDialogResult MohawkEngine_Zoombini::openMsgBoxDialog(const Common::U32String &message) {
	ZoombiniDialog *dialogPage = new ZoombiniDialogMsgBox(this, message);
	return loadModalDialog(dialogPage);
}

ZoombiniDialogResult MohawkEngine_Zoombini::openConfirmMsgBoxDialog(const Common::U32String &message) {
	ZoombiniDialog *dialogPage = new ZoombiniDialogMsgBox(this, message, ZoombiniText::kDialogButtonYes, ZoombiniText::kDialogButtonNo);
	return loadModalDialog(dialogPage);
}

void MohawkEngine_Zoombini::requestMsgBoxDialog(uint32 textKey) {
	// Keep the text key until the next frame has closed the debugger console.
	_pendingTextMsgBoxKey = textKey;
}

void MohawkEngine_Zoombini::openCreditsDialog() {
	ZoombiniDialog *dialogPage = new ZoombiniDialogCredits(this);
	loadModalDialog(dialogPage);
}

void MohawkEngine_Zoombini::openHelpDialog(ZoombiniPageType forPage) {
	if (!supportsOnScreenHelp())
		return;

	ZoombiniDialog *dialogPage = new ZoombiniDialogHelp(this, forPage);
	loadModalDialog(dialogPage);
}

void MohawkEngine_Zoombini::requestPickerUpdateHelp() {
	_pickerUpdateHelpPending = true;
}

bool MohawkEngine_Zoombini::consumePickerUpdateHelpRequest() {
	const bool result = _pickerUpdateHelpPending;
	_pickerUpdateHelpPending = false;
	return result;
}

bool MohawkEngine_Zoombini::supportsOnScreenHelp() const {
	// Only USv1.1 and TLCv2.0 releases provide the on-screen Help dialog.
	return _relInfo.isFamily(ZmbReleaseInfo::Family::kUsV11) || _relInfo.isFamily(ZmbReleaseInfo::Family::kTlcV20);
}

void MohawkEngine_Zoombini::openDebugDialog(const ZoombiniDebugCommand &cmd) {
	ZoombiniDialog *dialogPage = new ZoombiniDialogDebug(this, cmd);
	loadModalDialog(dialogPage);
}

void MohawkEngine_Zoombini::openVersionDialog() {
	loadModalDialog(new ZoombiniDialogVersion(this));
}

ZoombiniDialogResult MohawkEngine_Zoombini::loadModalDialog(ZoombiniDialog *dialogPage) {
	// Pause every active non-music SND instance except for the standard SND 999 button click.
	// The exact streams resume when this dialog closes.
	// A dialog may additionally pause a page music stream that it must resume on close.
	if (dialogPage->pausesSounds())
		_sound->pauseActiveSoundsForDialog();
	// Modal input uses the standard cursor instead of a page-local hover cursor.
	ZoombiniPage *inputPage = _dialogPageStack.empty() ? _activePage : _dialogPageStack.top();
	if (inputPage) {
		inputPage->onInputReset();
		inputPage->clearHoverCursor();
	}
	_cursor->setDefaultCursor();
	dialogPage->open();
	dialogPage->setBackgroundBitmap();
	dialogPage->loadFeatures();
#if ZOOMBINI_ENABLE_IME_COMPOSITION
	if (!_dialogPageStack.empty()) {
		const Common::ImeComposition composition(Common::ImeComposition::kCancelled);
		_dialogPageStack.top()->onImeComposition(composition);
	}
#endif
	_dialogPageStack.push(dialogPage);
	updateImeCompositionState();

	// Loop on a dialog page until the dialog is closed.
	// Do not loop on DebugDialog, as looping here make a debugger console blocking the screen.
	if (dialogPage->getPageType() != ZoombiniPageType::kDialogDebug) {
		uint32 dialogStackSize = _dialogPageStack.size();
		while (!mustQuit() && _dialogPageStack.size() == dialogStackSize)
			doFrame();
	}

	ZoombiniDialogResult result = _lastDialogResult;
	_lastDialogResult = ZoombiniDialogResult::kNone;
	return result;
}

void MohawkEngine_Zoombini::closeActiveDialog() {
	if (_dialogPageStack.empty()) {
		error("engine: there is no modal dialog opened");
		return;
	}

	ZoombiniDialog *dialogPage = _dialogPageStack.pop();
	_lastDialogResult = dialogPage->getResult();
	assert(dialogPage != nullptr);
	const bool pausedSounds = dialogPage->pausesSounds();
	delete dialogPage;
	if (pausedSounds)
		_sound->resumeActiveSoundsAfterDialog();
	resetFidgetActivity();
	updateImeCompositionState();

	if (_dialogPageStack.empty()) {
		// Force a full redraw of the underlying page
		// so dialog-painted pixels on the persistent shape screen are overwritten.
		if (_activePage)
			_activePage->scheduleForceRedraw();
	}
}

void MohawkEngine_Zoombini::updateImeCompositionState() {
#if ZOOMBINI_ENABLE_IME_COMPOSITION
	ZoombiniPage *inputPage = _dialogPageStack.empty() ? _activePage : _dialogPageStack.top();
	const bool enable = inputPage && inputPage->wantsImeComposition();
	g_system->setFeatureState(OSystem::kFeatureImeComposition, enable);
#endif
}

ZmbResource::ArchiveKind MohawkEngine_Zoombini::setActiveResourceKind(ZmbResource::ArchiveKind kind) {
	ZmbResource::ArchiveKind lastKind = _activeResourceKind;
	_activeResourceKind = kind;
	return lastKind;
}

ZmbResource MohawkEngine_Zoombini::resolveLegacySoundResource(int16 soundId) const {
	if (soundId < 1000 || 20000 <= soundId)
		return ZmbResource(ZmbResource::kSystem, soundId);

	return ZmbResource(ZmbResource::kPage, soundId);
}

Common::SeekableReadStream *MohawkEngine_Zoombini::getResource(uint32 tag, uint16 id) {
	if (INT16_MAX < id) {
		error("engine: resource id %u is outside the authored int16 range", id);
		return nullptr;
	}

	const int16 zmbId = static_cast<int16>(id);
	// v1.x BGM: MIDI resources from MIDIMPC.MHK / MIDIMAC.MHK.
	if (tag == ID_TMID)
		return getResource(tag, ZmbResource(ZmbResource::kSystem, zmbId));

	// Resolve bare SND IDs by range: 1000-19999 use page archives, otherwise system archives.
	if (tag == ID_SND)
		return getResource(tag, resolveLegacySoundResource(zmbId));

	// Other resource types use the currently selected archive namespace.
	return getResource(tag, ZmbResource(_activeResourceKind, zmbId));
}

Common::SeekableReadStream *MohawkEngine_Zoombini::getResource(uint32 tag, ZmbResource res) {
	// Pre-check resource existence so the failure message identifies the searched archive.
	// @ref ZmbResource::kPage selects the current page archive.
	// @ref ZmbResource::kSystem selects MIDI(v1)/PCM(v2) music archives for BGM,
	// and selects ZOOMBINI.MHK and the optional TLC HELP.MHK.

	const Common::String tagString = Common::tag2string(tag, true);
	if (res._id < 0) {
		error("engine: negative resource id %d", res._id);
		return nullptr;
	}
	const uint16 resId = static_cast<uint16>(res._id);

	switch (res._archiveKind) {
	case ZmbResource::kSystem:
		// v1.x BGM: MIDI resources from MIDIMPC.MHK / MIDIMAC.MHK.
		if (tag == ID_TMID) {
			if (_midiMhk) {
				if (_midiMhk->hasResource(ID_TMID, resId))
					return _midiMhk->getResource(ID_TMID, resId);
				// v1.0EU Macintosh MIDI payloads use the SND tag.
				if (_midiMhk->hasResource(ID_SND, resId))
					return _midiMhk->getResource(ID_SND, resId);
			}
			error("engine: required MIDI resource id %d (0x%04x) not found in kSystem (MIDI archive)", res._id, res._id);
			return nullptr;
		}
		// v2.0 BGM: One SND resource from MUSIC.MHK.
		if (tag == ID_SND && _relInfo.isFamily(ZmbReleaseInfo::Family::kTlcV20) && ZoombiniPage::kSysResSoundRange30000_MusicBase <= resId) {
			if (_musicMhk && _musicMhk->hasResource(tag, resId))
				return _musicMhk->getResource(tag, resId);
			error("engine: required sound resource id %d (0x%04x) not found in kSystem (MUSIC.MHK)", res._id, res._id);
			return nullptr;
		}
		// ZOOMBINI.MHK
		if (_sysMhk && _sysMhk->hasResource(tag, resId))
			return _sysMhk->getResource(tag, resId);
		// v2.0 Help Voices: HELP.MHK
		if (_helpMhk && _helpMhk->hasResource(tag, resId))
			return _helpMhk->getResource(tag, resId);
		error("engine: required resource '%s' id %d (0x%04x) not found in kSystem (ZOOMBINI.MHK/HELP.MHK)",
			  tagString.c_str(), res._id, res._id);
		return nullptr;
	case ZmbResource::kPage:
		if (MohawkEngine::hasResource(tag, resId))
			return MohawkEngine::getResource(tag, resId);
		error("engine: required resource '%s' id %d (0x%04x) not found in kPage (page archive)",
			  tagString.c_str(), res._id, res._id);
		return nullptr;
	default:
		error("engine: invalid archive kind: %u", static_cast<uint32>(res._archiveKind));
		break;
	}
	return nullptr;
}

bool MohawkEngine_Zoombini::hasResource(uint32 tag, ZmbResource res) {
	if (res._id < 0)
		return false;
	const uint16 archiveId = static_cast<uint16>(res._id);
	switch (res._archiveKind) {
	case ZmbResource::kSystem:
		if (tag == ID_TMID)
			return _midiMhk && (_midiMhk->hasResource(ID_TMID, archiveId) || _midiMhk->hasResource(ID_SND, archiveId));
		if (tag == ID_SND && _relInfo.isFamily(ZmbReleaseInfo::Family::kTlcV20) && ZoombiniPage::kSysResSoundRange30000_MusicBase <= archiveId)
			return _musicMhk && _musicMhk->hasResource(tag, archiveId);
		return (_sysMhk && _sysMhk->hasResource(tag, archiveId)) || (_helpMhk && _helpMhk->hasResource(tag, archiveId));
	case ZmbResource::kPage:
		return MohawkEngine::hasResource(tag, archiveId);
	default:
		warning("Invalid ZmbResourceKind: %u", static_cast<uint32>(res._archiveKind));
		break;
	}
	return false;
}

Common::Array<int16> MohawkEngine_Zoombini::getResourceIDList(ZmbResource::ArchiveKind kind, uint32 tag) const {
	Common::Array<int16> ids;
	Common::Array<uint16> archiveIds;

	switch (kind) {
	case ZmbResource::kSystem:
		if (tag == ID_TMID) {
			if (_midiMhk) {
				archiveIds.push_back(_midiMhk->getResourceIDList(ID_TMID));
				archiveIds.push_back(_midiMhk->getResourceIDList(ID_SND));
			}
			break;
		}
		if (tag == ID_SND && _musicMhk)
			archiveIds.push_back(_musicMhk->getResourceIDList(tag));
		if (_sysMhk)
			archiveIds.push_back(_sysMhk->getResourceIDList(tag));
		if (_helpMhk)
			archiveIds.push_back(_helpMhk->getResourceIDList(tag));
		break;
	case ZmbResource::kPage:
		for (Mohawk::Archive *mhk : _mhk)
			archiveIds.push_back(mhk->getResourceIDList(tag));
		break;
	default:
		error("engine: invalid archive kind: %u", static_cast<uint32>(kind));
		break;
	}

	for (uint16 archiveId : archiveIds) {
		if (0x7FFF < archiveId) {
			error("engine: resource id %u is outside the authored int16 range", archiveId);
			return ids;
		}
		ids.push_back(static_cast<int16>(archiveId));
	}

	return ids;
}

const ZmbScriptDecoder::DecodedScrb *MohawkEngine_Zoombini::getSystemDecodedScrb(int16 scrbResId) {
	Common::StableMap<int16, ZmbScriptDecoder::DecodedScrb>::iterator it = _systemDecodedScrbCache.find(scrbResId);
	if (it != _systemDecodedScrbCache.end())
		return &it->second;

	ZmbScriptDecoder::DecodedScrb decodedScrb;
	if (!ZmbScriptDecoder::decodeScrbResource(this, ZmbResource(ZmbResource::kSystem, scrbResId), decodedScrb))
		return nullptr;

	ZmbScriptDecoder::DecodedScrb &cachedScrb = _systemDecodedScrbCache[scrbResId];
	cachedScrb = decodedScrb;
	return &cachedScrb;
}

const ZmbScriptDecoder::DecodedScrs *MohawkEngine_Zoombini::getSystemDecodedScrs(int16 scrsResId) {
	Common::StableMap<int16, ZmbScriptDecoder::DecodedScrs>::iterator it = _systemDecodedScrsCache.find(scrsResId);
	if (it != _systemDecodedScrsCache.end())
		return &it->second;

	ZmbScriptDecoder::DecodedScrs decodedScrs;
	if (!ZmbScriptDecoder::decodeScrsResource(this, ZmbResource(ZmbResource::kSystem, scrsResId), decodedScrs))
		return nullptr;

	ZmbScriptDecoder::DecodedScrs &cachedScrs = _systemDecodedScrsCache[scrsResId];
	cachedScrs = decodedScrs;
	return &cachedScrs;
}

uint MohawkEngine_Zoombini::getArchiveCount(ZmbResource::ArchiveKind kind) const {
	switch (kind) {
	case ZmbResource::kSystem: {
		uint count = 0;
		if (_sysMhk)
			count += 1;
		if (_helpMhk)
			count += 1;
		return count;
	}
	case ZmbResource::kPage:
		return _mhk.size();
	default:
		error("engine: invalid archive kind: %u", static_cast<uint32>(kind));
		break;
	}
	return 0;
}

Archive *MohawkEngine_Zoombini::getArchive(ZmbResource::ArchiveKind kind, uint archiveIdx) const {
	switch (kind) {
	case ZmbResource::kSystem:
		if (getArchiveCount(kind) <= archiveIdx) {
			error("engine: system archive index %u is out of bounds", archiveIdx);
			return nullptr;
		}
		return (archiveIdx == 0) ? _sysMhk : _helpMhk;
	case ZmbResource::kPage:
		if (_mhk.size() <= archiveIdx) {
			error("engine: page archive index %u is out of bounds", archiveIdx);
			return nullptr;
		}
		return _mhk[archiveIdx];
	default:
		error("engine: invalid archive kind: %u", static_cast<uint32>(kind));
		break;
	}
	return nullptr;
}

bool MohawkEngine_Zoombini::mustQuit() const {
	// When there is a scheduled quit event, wait until the fadeOut is done.
	return shouldQuit() && _quitEventState == kQuitEventDone;
}

} // End of namespace Mohawk
