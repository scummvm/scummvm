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
#include "common/endian.h"
#include "common/events.h"
#include "common/file.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "common/ustr.h"

#include "gui/message.h"

#include "topgun/child_windows.h"
#include "topgun/display.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

TopgunEngine_v1_2_4::TopgunEngine_v1_2_4(OSystem *syst, const ADGameDescription *gameDesc, EngineVersion version) :
	TopgunEngine_v1_2(syst, gameDesc, version) {
	setAudioLibrary(new AudioLibrary_v1_2_4(this));
	setResourceLibrary(new ResourceLibrary_v1_2_4(this));
	setSpriteLibrary(new SpriteLibrary_v1_2_4(this));

	if (_version >= kVersionV1_2_6) {
		_keyboardSetKeys[0][6] = 0x33;
		_keyboardSetKeys[0][7] = 0x34;
		_keyboardSetKeys[1][6] = 0xBD;
		_keyboardSetKeys[1][7] = 0xBB;

		_keyboardSetCodes[0][6] = 0x04;
		_keyboardSetCodes[0][7] = 0x08;
		_keyboardSetCodes[1][6] = 0x04;
		_keyboardSetCodes[1][7] = 0x08;
	}
}

TopgunEngine_v1_2_4::~TopgunEngine_v1_2_4() {
	unloadPluginLibrary();
	unloadAllPluginModules();
	freeUnloadedPluginModules();

	for (uint16 i = 0; i < _pluginModules.size(); i++) {
		delete _pluginModules[i]->plugin;
		delete _pluginModules[i];
	}

	_pluginModules.clear();

	delete _pluginHost;
	_pluginHost = nullptr;
	delete _pluginHost32;
	_pluginHost32 = nullptr;
	delete _childWindowList;
	_childWindowList = nullptr;

	destroyAllMovieObjects();
	destroyAllTextObjects();

	delete spriteLibrary();
	setSpriteLibrary(nullptr);
	delete audioLibrary();
	setAudioLibrary(nullptr);
	delete resourceLibrary();
	setResourceLibrary(nullptr);
}

bool TopgunEngine_v1_2_4::postMessage(uint16 id, uint32 param, uint32 data) {
	if (id == kMsgV1_2MemoryError || id == kMsgV1_2_1IoError) {
		// The fatal quit messages are handled synchronously
		flushPostedScriptMessages();
		_fatalCode = id;
		_scriptsDisabled = true;
		postMessage(kMsgClose, 0, 0);
		return true;
	}

	return TopgunEngine_v1_2::postMessage(id, param, data);
}

uint16 TopgunEngine_v1_2_4::audioCreateWaveEvent(const byte *header, uint16 waveInfo) {
	SoundCreateInfo_v1_2 info;

	uint16 headerSize = TG_AUDIO_V1_2_4_CREATE_HEADER_SIZE;
	if (is32Bit())
		headerSize = TG_AUDIO_V2_0_6_CREATE_HEADER_SIZE;
	else if (_version < kVersionV1_2_4)
		headerSize = TG_AUDIO_V1_2_3_2_CREATE_HEADER_SIZE;

	memcpy(info.header, header, headerSize);
	info.readProc = TG_AUDIO_V1_2_3_2_PROC_RESOURCE_WAVE;
	info.rewindProc = TG_AUDIO_V1_2_3_2_PROC_RESOURCE_WAVE;
	info.closeProc = TG_AUDIO_V1_2_3_2_PROC_RESOURCE_WAVE;
	info.handle = waveInfo;

	return audioLib()->audioCreateWave(&info);
}

void TopgunEngine_v1_2_4::spriteMessageServiceForSprite(byte *record, int32 spriteId) {
	if (_fatalCode != 0)
		return;

	setVariableSlot(TG_HOST_V1_2_4_VARIABLE_EVENT_PARAMETER, is32Bit() ? spriteId : operandValue(spriteId));

	uint16 message = READ_LE_UINT16(record);
	if (_version >= kVersionV1_2_7)
		message--;

	switch (message) {
	case 0x12:
		trimSpriteQueueBitmaps(readResourceField(record + 2));
		break;

	case 0x13:
		postMessage(kMsgV1_2SceneEnd, 0, 0);
		break;

	case 0x14:
		executeScriptOp(record + 2 + scriptFieldSize(), nullptr);
		break;

	case 0x15:
		runPostedScriptRecord(record);
		break;

	default:
		break;
	}
}

bool TopgunEngine_v1_2_4::rtStartup(bool runChecks) {
	if (getGameId() == "greatmath" && (_gameDescription->flags & ADGF_DEMO)) {
		addGameSubDirectory("ZAHLEN_D");
		return runStartup("Die Abenteuerwelt der Zahlen", "MATHMKTA.BIN");
	}

	if (_gameDescription->flags & ADGF_DEMO) {
		const char *title;
		const char *container;
		const char *folder;

		if (getGameId() == "coldblooded") {
			title = "Cold Blooded Sampler";
			container = "COLDDEMO.BIN";
			folder = "CBLOODED";
		} else if (getGameId() == "dominion" && _version == kVersionV2_0_2_1) {
			title = "TopGun Player";
			container = "DOMINION.BIN";
			folder = "DOMINION";
		} else if (getGameId() == "dominion") {
			title = "Dominion Sampler";
			container = "SCRNDEMO.BIN";
			folder = "DOMINION";
		} else if (getGameId() == "holygrail") {
			title = "Holy Grail Sampler";
			container = "GRLDEMO.BIN";
			folder = "GRAIL";
		} else if (getGameId() == "bestshot") {
			title = "TopGun Player";
			container = "BESTSHOT.BIN";
			folder = "BESTSHOT";
		} else if (getGameId() == "7thlevelsamplers") {
			title = "Battle Beast";
			container = "DEMO.BIN";
			folder = "DEMO";
		} else if (getGameId() == "arcadeamerica") {
			title = "Arcade America";
			container = "ARCADE.BIN";
			folder = "ARCADE";
		} else if (getGameId() == "junglegames") {
			title = "Pumbaa And Timon's Jungle Arcade";
			container = "T&PDEMPC.BIN";
			folder = "JUNGLE";
		} else if (getGameId() == "greatword") {
			title = "Howie's Great Word Adventure";
			container = "GWA.BIN";
			folder = "GREATWRD";
		} else if (getGameId() == "tuneland") {
			title = "TuneLand";
			container = "TUNELAND.BIN";
			folder = "TUNELAND";
		} else {
			title = "TopGun Player";
			container = "ACE_DEMO.BIN";
			folder = "ACE";
		}

		addDemoDirectory(folder);

		return runStartup(title, container);
	}

	if (getGameId() == "arcadeamerica")
		return runStartup("Arcade America", "ARCADE.BIN");

	if (getGameId() == "holygrail" && _version >= kVersionV1_2_11)
		return runStartup("Holy Grail", "GRAIL.BIN");

	if (getGameId() == "holygrail")
		return runStartup("Quest For The Holy Grail", "GRAIL.BIN");

	if (getGameId() == "tuneland")
		return runStartup("TuneLand", "TUNELAND.BIN");

	if (getGameId() == "aceventura")
		return runStartup("Ace Ventura", "ACE.BIN");

	if (getGameId() == "virgilreality" && _gameDescription->language == Common::NL_NLD) {
		addGameSubDirectory("VIRGIL");
		return runStartup("Lab", "VIRGIL.BIN");
	}

	if (getGameId() == "virgilreality")
		return runStartup("Virgil Reality", "VIRGIL.BIN");

	if (getGameId() == "virgilsexperimenten")
		return runStartup("Lab", "LAB.BIN");

	if (getGameId() == "junglegames" && _version >= kVersionV1_2_11)
		return runStartup("Pumbaa And Timon's Jungle Arcade", "JUNGLE.BIN");

	if (getGameId() == "junglegames")
		return runStartup("Timon and Pumbaa's Jungle Games", "JUNGLE.BIN");

	if (getGameId() == "burper" || getGameId() == "bugdrop" || getGameId() == "hippohop" || getGameId() == "junglepinball") {
		Common::String container;

		if (getGameId() == "burper")
			container = "T&PBURPC.BIN";
		else if (getGameId() == "bugdrop")
			container = "T&PBUGPC.BIN";
		else if (getGameId() == "hippohop")
			container = "T&PHIPPC.BIN";
		else
			container = "T&PPINPC.BIN";

		// The Game Shots discs have an underscore in place of the ampersand
		if (!Common::File::exists(Common::Path(container)))
			container.setChar('_', 1);

		return runStartup("Pumbaa And Timon's Jungle Arcade", container);
	}

	if (getGameId() == "topsyturvy")
		return runStartup("Topsy Turvy", "TOPSY.BIN");

	if (getGameId() == "djalibowling")
		return runStartup("Topsy Turvy", "TBOWLPC.BIN");

	if (getGameId() == "upsydaisy")
		return runStartup("Topsy Turvy", "TUPSYPC.BIN");

	if (getGameId() == "greatword" && _version == kVersionV1_2_8) {
		if (_gameDescription->language == Common::NL_NLD) {
			addGameSubDirectory("WORD");
			return runStartup("Howie's Great Word Adventure", "WORD.BIN");
		}

		if (Common::String(_gameDescription->extra) == "New spelling") {
			addGameSubDirectory("WORD_NR");
			// This edition ships no fonts, they are the ones of the other German edition
			addSiblingDirectory("WORD_AR");
		} else {
			addGameSubDirectory("WORD_AR");
		}

		return runStartup("Die Abenteuerwelt der W\xF6rter", "WORD.BIN");
	}

	if (getGameId() == "greatword") {
		if (_version >= kVersionV2_0_3)
			addGameSubDirectory("WORD");

		return runStartup("Howie's Great Word Adventure", "WORD.BIN");
	}

	if (getGameId() == "greatreading") {
		addGameSubDirectory("GRA");
		return runStartup("Howie's Great Reading Adventure", "READING.BIN");
	}

	if (getGameId() == "greatmath" && _gameDescription->language == Common::DE_DEU) {
		addGameSubDirectory("HOWIE");
		return runStartup("Die Abenteuerwelt der Zahlen", "MATH.BIN");
	}

	if (getGameId() == "greatmath") {
		if (_gameDescription->language == Common::NL_NLD)
			addGameSubDirectory("HOWIE");
		else
			addGameSubDirectory("MATH");

		return runStartup("Howie's Great Math Adventure", "MATH.BIN");
	}

	if (getGameId() == "tamagotchi")
		return runStartup("Tamagotchi", "TAMA.BIN");

	if (getGameId().hasPrefix("barney")) {
		const char *container = "ISLAND.BIN";
		if (getGameId() == "barneycircus")
			container = "CIRCUS.BIN";
		else if (getGameId() == "barneyfarm")
			container = "FARM.BIN";
		else if (getGameId() == "barneysea")
			container = "SEA.BIN";

		addGameSubDirectory("TITLE");
		return runStartup("Barney", container);
	}

	if (getGameId() == "meaningoflife") {
		addGameSubDirectory("Bin");
		addGameSubDirectory("Resource");
		addGameSubDirectory("Clips");
		addGameSubDirectory("Program");
		return runStartup("The Meaning Of Life", "MOL.BIN");
	}

	return runStartup("Battle Beast", "BEAST.BIN");
}

bool TopgunEngine_v1_2_4::runStartup(const Common::String &title, const Common::String &firstContainer) {
	if (!initApplication(title)) {
		warning("TopgunEngine_v1_2_4::runStartup(): cannot initialize the application '%s'", title.c_str());
		return false;
	}

	if (getGameId() == "tamagotchi")
		audioLib()->audioSetWaveFormats(TG_WAVEOUT_V1_2_ALL_FORMATS);

	bool ok = checkDisplayCapabilities();

	if (ok)
		ok = applyLaunchModeSetup();

	if (ok)
		ok = loadInitialScene(firstContainer);

	if (!ok) {
		warning("TopgunEngine_v1_2_4::runStartup(): startup of '%s' failed", title.c_str());
		postMessage(kMsgClose, 0, 0);
	}

	return true;
}

bool TopgunEngine_v1_2_4::initApplication(const Common::String &title) {
	_appTitle = title;

	bool ok = registerViewClassAndCreateMainWindow();

	if (ok)
		ok = initEngineLibraries();

	if (ok) {
		_audioPresent = (byte)audioLib()->audioGetWaveDeviceInfo(nullptr);
		_screenBox = true;
		display()->setHasPalette(!(ConfMan.hasKey("high_bit_depth") && ConfMan.getBool("high_bit_depth")));
		_flagMode640 = (display()->width() <= TG_DISPLAY_DEFAULT_WIDTH);
		_altTab = ConfMan.hasKey("alttab") && ConfMan.getInt("alttab") != 0;
		if (_version >= kVersionV1_2_3_3)
			_debugMode = ((byte)getPrivateProfileInt(title.c_str(), "Debug", 0) != 0);

		_maxJoySticks = getPrivateProfileInt(title.c_str(), "MaxJoySticks", 2);
		if (_version >= kVersionV2_0_4)
			_maxDropFrames = getPrivateProfileInt(title.c_str(), "MaxDropFrames", TG_MOVIE_V2_0_6_DEFAULT_DROP_FRAMES);

		_cursorMode = 1;
		if (_version >= kVersionV2_0_2)
			_screenSaverOption = 0;
		utilsLibrary()->memSetNotify(1);
		joystickInit();
		_inputTimeout = getPrivateProfileInt("Input", "Timeout", 200);
	}

	return ok;
}

bool TopgunEngine_v1_2_4::registerViewClassAndCreateMainWindow() {
	_windowRect = Common::Rect(0, 0, display()->width(), display()->height());

	display()->setWindowOrigin(-1, -1);

	return loadCursorResources();
}

int32 TopgunEngine_v1_2_4::changeDisplayMode(int32 width, int32 height, int32 bits) {
	int32 currentBits = display()->hasPalette() ? 8 : 32;

	if (width == 0 && height == 0 && bits == 0) {
		setScreenSize(display()->startWidth(), display()->startHeight());
		return 0;
	}

	if (bits == 0)
		bits = currentBits;

	if (width <= 0 || width > 0xFFFF || height <= 0 || height > 0xFFFF || bits > currentBits) {
		warning("TopgunEngine_v1_2_4::changeDisplayMode(): the display mode %dx%d with %d bits is not available", width, height, bits);
		return -1;
	}

	setScreenSize((uint16)width, (uint16)height);
	return 0;
}

bool TopgunEngine_v1_2_4::setScreenResolution(int32 width, int32 height, int32 bits, bool change) {
	int32 failed = 0;
	uint16 previousWidth = display()->width();
	uint16 previousHeight = display()->height();

	_flagScreenResolutionSet = true;

	if (width != 0 || height != 0 || bits != 0) {
		if (change)
			failed = changeDisplayMode(width, height, bits);
	} else {
		if (change) {
			failed = changeDisplayMode(0, 0, 0);
			width = display()->startWidth();
			height = display()->startHeight();
		} else {
			width = display()->width();
			height = display()->height();
		}

		_flagScreenResolutionSet = false;
	}

	if (failed != 0)
		return false;

	display()->setSize((uint16)width, (uint16)height);

	if (_version != kVersionV2_0_2_1) {
		writeVariable(TG_HOST_V1_2_4_VARIABLE_SCREEN_WIDTH, display()->width());
		writeVariable(TG_HOST_V1_2_4_VARIABLE_SCREEN_HEIGHT, display()->height());
	}

	spriteLib()->spriteSetScreenSize();
	refreshGamePalette();

	_flagMode640 = (display()->width() <= TG_DISPLAY_DEFAULT_WIDTH);
	_flagOver256Colors = !display()->hasPalette();

	if (_version != kVersionV2_0_2_1)
		writeVariable(TG_HOST_V1_2_4_VARIABLE_OVER_256_COLORS, _flagOver256Colors ? 1 : 0);

	if (display()->width() != previousWidth || display()->height() != previousHeight)
		invalidateScreen();

	return true;
}

bool TopgunEngine_v1_2_4::initEngineLibraries() {
	if (audioLib()->audioInitLibrary(1, TG_AUDIO_V1_2_3_2_VERSION) == 0) {
		warning("TopgunEngine_v1_2_4::initEngineLibraries(): cannot initialize the audio library (version 0x%X)", TG_AUDIO_V1_2_3_2_VERSION);
		return false;
	}

	if (!spriteLib()->spriteInitLibrary()) {
		warning("TopgunEngine_v1_2_4::initEngineLibraries(): cannot initialize the sprite library");
		return false;
	}

	spriteLib()->spriteSetMessageProc(true);
	spriteLib()->spriteSetMovieProc(true);

	if (_version == kVersionV1_2_3_3)
		spriteLib()->spriteSetQueueDoneProc(false);

	if (_version < kVersionV2_0)
		spriteLib()->spriteSetStreamProc(true);

	spriteLib()->spriteSetServiceProc(true, 1);
	return true;
}

uint16 TopgunEngine_v1_2_4::mainLoop() {
	Message message;

	while (!shouldQuit() || !confirmQuit()) {
		if (peekMessage(message)) {
			if (message.id == kMsgQuit)
				return message.param;

			dispatchMessage(message);
		}

		if (_appActive && !_gamePaused) {
			spriteLib()->spriteAnimate();

			if (_version >= kVersionV1_2_12 && _pluginTickProcCount != 0)
				runRegisteredServiceCallbacks();

			if (_version >= kVersionV1_2_7_2 && _idleScript != 0)
				idleCheck();

			if (_numScheduledTimers != 0)
				serviceScheduledMsgTimerQueue();

			if (_numNativeTimers != 0)
				serviceNativeTimerQueue();

			if (_numCollisionPairs != 0)
				serviceCollisionPairs();

			if (_numMovies != 0)
				serviceMovies();

			if (_numPostedScriptRuns != 0)
				servicePostedRunQueue();
		}

		presentScreenAndWait();
	}

	handleAppShutdown();

	// The first call unloads the plug-ins and only posts the close message, which is not dispatched after the loop
	if (_version >= kVersionV1_2_12 && !_shuttingDown)
		handleAppShutdown();

	return 0;
}

bool TopgunEngine_v1_2_4::queryHostWindowClose() {
	if (!_hostWindowPlugin || _shuttingDown)
		return true;

	return _hostWindowPlugin->hostWindowCallback(kPluginWindowQueryClose, 0, 0) != 0;
}

bool TopgunEngine_v1_2_4::confirmQuit() {
	if (!_hostWindowPlugin || _shuttingDown)
		return true;

	Common::EventManager *eventManager = g_system->getEventManager();
	bool returnToLauncher = (eventManager->shouldReturnToLauncher() != 0);

	discardPendingInput(0);

	eventManager->resetQuit();
	eventManager->resetReturnToLauncher();

	if (!queryHostWindowClose())
		return false;

	if (shouldQuit())
		return true;

	Common::Event event;
	event.type = Common::EVENT_QUIT;
	if (returnToLauncher)
		event.type = Common::EVENT_RETURN_TO_LAUNCHER;

	eventManager->pushEvent(event);

	while (!shouldQuit() && eventManager->pollEvent(event)) {
	}

	return true;
}

void TopgunEngine_v1_2_4::dispatchMessage(const Message &message) {
	if (_childWindowList && _childWindowList->handleMessage(message))
		return;

	switch (message.id) {
	case kMsgKeyDown:
	case kMsgV1_2_4KeyUp:
	case kMsgV1_2Char:
	case kMsgV1_2SysKeyDown:
	case kMsgV1_2MouseMove:
	case kMsgLButtonDown:
	case kMsgRButtonDown:
	case kMsgV1_2LButtonUp:
	case kMsgV1_2RButtonUp:
		if (_version >= kVersionV2_0_5)
			_lastInputTime = getEngineMillis();

		if (_version >= kVersionV1_2_7_2 && _idleScript != 0)
			idleRearm();

		break;

	default:
		break;
	}

	switch (message.id) {
	case kMsgPaint:
		handlePaintMessage();
		break;

	case kMsgClose:
		handleAppShutdown();
		break;

	case kMsgV2_0_6HostWindowClose:
		if (queryHostWindowClose())
			handleAppShutdown();

		break;

	case kMsgV1_2ActivateApp:
		if (_file != 0)
			handleActivateMessage(message.param);
		break;

	case kMsgKeyDown:
		if (_version >= kVersionV1_2_8 && _textEditObjectId != 0 && message.param == Common::KEYCODE_DELETE)
			handleDeleteKeyMessage();
		else
			handleKeyDownMessage((Common::KeyCode)message.param, message.shift, message.ctrl);

		break;

	case kMsgV1_2_4KeyUp:
		handleKeyUpMessage((Common::KeyCode)message.param);
		break;

	case kMsgV1_2_1Joystick1Move:
	case kMsgV1_2_1Joystick2Move:
	case kMsgV1_2_1Joystick1ButtonDown:
	case kMsgV1_2_1Joystick2ButtonDown:
	case kMsgV1_2_1Joystick1ButtonUp:
	case kMsgV1_2_1Joystick2ButtonUp:
		if (!_gamePaused)
			handleJoystickMessage(message);
		break;

	case kMsgV1_2Char:
		if (_textEditObjectId != 0)
			handleCharMessage(message.param);
		break;

	case kMsgV1_2SysKeyDown:
		if (message.param == Common::KEYCODE_F10)
			handleKeyDownMessage((Common::KeyCode)message.param, message.shift, message.ctrl);
		else
			handleSysKeyDownAltTab(message);
		break;

	case kMsgV1_2MouseMove:
		handleMouseMoveMessage(message);
		break;

	case kMsgLButtonDown:
	case kMsgRButtonDown:
		if (_childWindowList)
			_childWindowList->setGameCapture(true);

		handleMouseButtonMessage(message);
		break;

	case kMsgV1_2LButtonUp:
	case kMsgV1_2RButtonUp:
		if (_childWindowList)
			_childWindowList->setGameCapture(false);

		handleMouseButtonUpMessage(message);
		break;

	case kMsgV1_2SceneEnd:
		handleSceneEndMessage();
		break;

	case kMsgV1_2GotoScene:
		switchToNextScene(_gotoSceneName);
		break;

	case kMsgV1_2SoundFinished:
		if ((message.data & 0xFFFF) == 0) {
			destroyResourceObjectByType(message.param, resourceLib()->resGetType(_file, operandValue(message.param)));
		} else if (_version >= kVersionV1_2_4) {
			enqueuePostedScriptRun(message.data & 0xFFFF, message.param, 0);
		} else {
			byte record[18];

			memset(record, 0, sizeof(record));
			WRITE_LE_UINT16(record + 2, message.data & 0xFFFF);
			record[5] = 1;
			WRITE_LE_UINT16(record + 6, message.param);
			o_callScript(record);
		}

		break;

	case kMsgV1_2_12FreePluginModules:
		if (_version >= kVersionV1_2_12)
			freeUnloadedPluginModules();
		break;

	default: {
		uint16 firstPluginMessage = TG_HOST_V1_2_4_MESSAGE_FIRST_PLUGIN;
		uint16 lastPluginMessage = TG_HOST_V1_2_4_MESSAGE_LAST_PLUGIN;

		if (_version >= kVersionV1_2_9) {
			firstPluginMessage = TG_HOST_V1_2_9_MESSAGE_FIRST_PLUGIN;
			lastPluginMessage = TG_HOST_V1_2_9_MESSAGE_LAST_PLUGIN;
		}

		if (_version >= kVersionV1_2_3_3 && message.id >= firstPluginMessage && message.id <= lastPluginMessage && _windowMessageCallback)
			_windowMessageCallback->windowMessage(message.id, message.param, (uint16)(message.data & 0xFFFF), (uint16)(message.data >> 16));

		break;
	}
	}
}

void TopgunEngine_v1_2_4::fillBackground() {
	if (_spriteSync != 0)
		return;

	if (_backgroundColor == 0) {
		display()->clearScreen();
	} else if (display()->hasPalette()) {
		display()->fillScreen(_backgroundColor);
	} else if (_backgroundColor < TG_DISPLAY_NUM_PALETTE_ENTRIES) {
		const byte *entry = _palette + _backgroundColor * TG_DISPLAY_PALETTE_ENTRY_SIZE;
		display()->fillScreen(entry[0] | (entry[1] << 8) | (entry[2] << 16));
	} else {
		warning("TopgunEngine_v1_2_4::fillBackground(): palette index %d is out of range", _backgroundColor);
	}
}

void TopgunEngine_v1_2_4::handleAppShutdown() {
	if (_shuttingDown)
		return;

	if (_version >= kVersionV2_0_1 && _sceneCloseScript != 0) {
		byte record[TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE] = {};

		writeResourceField(record + 2, _sceneCloseScript);
		_sceneCloseScript = 0;
		static_cast<TopgunEngine_v2_0 *>(this)->callScriptWithArguments(record);
	}

	if (_version >= kVersionV1_2_12 && _version < kVersionV2_0_2 && !_pluginLibraries.empty()) {
		unloadAllPluginModules();
		postMessage(kMsgClose, 0, 0);
		return;
	}

	_shuttingDown = true;
	_flagActivated = false;
	_appActive = false;
	joystickRelease();

	if (_file != 0)
		cleanupCurrentSceneAndContainer();

	flushPostedScriptMessages();

	if (_version >= kVersionV1_2_12)
		freeUnloadedPluginModules();

	spriteLib()->spriteExitLibrary();
	audioLib()->audioExitLibrary();

	setCursorMode(1);
	if (!_cursorApplied)
		forceShowOrHideCursor(true);

	setCursorMode(1);

	if (_fatalCode == kMsgV1_2MemoryError || _fatalCode == kMsgV1_2_1IoError)
		showShutdownErrorBox();

	clearMessages();
	postQuitMessage(0);
}

void TopgunEngine_v1_2_4::handleActivateMessage(uint16 param) {
	if (_shuttingDown)
		return;

	bool active = (param != 0);

	bool notify = false;
	if (_activateState != active) {
		if (_version >= kVersionV1_2_7)
			notify = true;
		else if (_version >= kVersionV1_2_5 && _activateScript != 0)
			notify = true;
	}

	if (notify) {
		if (_version >= kVersionV1_2_12)
			notifyPluginsFocusChanged(active);

		if (_version >= kVersionV1_2_7) {
			releaseOrRestoreDeviceGroups(!active);

			if (_file != 0)
				audioLib()->audioActivate(active ? 1 : 0);
		}

		if (_activateScript != 0) {
			byte record[TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE];
			memset(record, 0, sizeof(record));

			writeResourceField(record + 2, _activateScript);

			if (_version >= kVersionV2_0) {
				record[callCountOffset()] = 1;
				writeResourceField(record + callHeaderSize(), active ? 1 : 0);
				static_cast<TopgunEngine_v2_0 *>(this)->callScriptWithArguments(record);
			} else {
				record[5] = 1;
				WRITE_LE_UINT16(record + 6, (uint16)((active ? 1 : 0) - TG_HOST_V1_2_4_LITERAL_BIAS));
				o_callScript(record);
			}
		}

		_activateState = active;

		if (_version >= kVersionV1_2_7_1 && _version <= kVersionV1_2_11 && !active)
			cancelMouseCapture();
	}

	if (!_altTab && _file != 0 && _flagActivated != active) {
		if (_version < kVersionV1_2_7)
			audioLib()->audioActivate(active ? 1 : 0);

		_flagActivated = active;

		if (active) {
			if (_activationScript != 0)
				runScriptResource(_activationScript);

			if (_savedCursorMode != 0)
				_cursorMode = _savedCursorMode;

			_savedCursorMode = 0;
			applyCursorFromRegister();

			if (!_joystickCaptured)
				joystickInit();
		} else {
			joystickRelease();
		}

		_appActive = (_flagActivated && _file != 0);
	}
}

void TopgunEngine_v1_2_4::flushPostedScriptMessages() {
	for (uint16 id = TG_HOST_V1_2_4_MESSAGE_FIRST_FLUSHED; id <= TG_HOST_V1_2_4_MESSAGE_LAST_FLUSHED; id++)
		drainMessage(id);

	drainMessage(kMsgV1_2SoundFinished);
	drainMessage(kMsgV1_2MemoryError);
	drainMessage(kMsgV1_2_1IoError);
}

int TopgunEngine_v1_2_4::runModalDialog(GUI::Dialog &dialog) {
	if (_childWindowList) {
		_childWindowList->setFocus(kChildWindowGame);
		_childWindowList->releaseCapture();
	}

	if (_paintPending)
		handlePaintMessage();

	presentScreenAndWait();

	int result = dialog.runModal();

	if (Engine::shouldQuit())
		return -1;

	return result;
}

bool TopgunEngine_v1_2_4::openUrl(const Common::String &url) {
	return g_system->openUrl(url);
}

bool TopgunEngine_v1_2_4::launchProgram(const char *command) {
	while (*command == ' ')
		command++;

	Common::String file(command);
	size_t space = file.findFirstOf(' ');
	if (space != Common::String::npos)
		file = Common::String(command, space);

	Common::String address;

	if (file.hasPrefixIgnoreCase("http://") || file.hasPrefixIgnoreCase("https://")) {
		address = file;
	} else if (file.hasSuffixIgnoreCase(".url")) {
		char value[TG_INI_V2_0_7_BUFFER_SIZE];
		char unescaped[TG_INI_V2_0_7_BUFFER_SIZE];

		if (getPrivateProfileString("InternetShortcut", "URL", value, TG_INI_V2_0_7_BUFFER_SIZE) != 0) {
			unescapeIniString(unescaped, TG_INI_V2_0_7_BUFFER_SIZE, value);
			address = unescaped;
		}
	}

	if (address.empty()) {
		warning("TopgunEngine_v1_2_4::launchProgram(): launching the program '%s' is not supported", command);
		return false;
	}

	Common::U32StringArray alternativeButtons;
	alternativeButtons.push_back(_("Copy to clipboard"));
	alternativeButtons.push_back(_("Open anyway"));

	GUI::MessageDialog dialog(Common::U32String::format(_("At this point the game would open this web page:\n\n%s\n\nThe site probably no longer exists, so opening it may not be useful."), address.c_str()), _("OK"), alternativeButtons);

	int result = runModalDialog(dialog);

	if (result == GUI::kMessageAlt) {
		g_system->setTextInClipboard(Common::U32String(address));
		return false;
	}

	if (result != GUI::kMessageAlt + 1)
		return false;

	return openUrl(address);
}

} // End of namespace Topgun
