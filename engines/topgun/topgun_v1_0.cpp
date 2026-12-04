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
#include "common/file.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "graphics/cursorman.h"
#include "graphics/screen.h"

#include "topgun/child_windows.h"
#include "topgun/display.h"
#include "topgun/keymapper_tables.h"
#include "topgun/libraries/audio/audio.h"
#include "topgun/libraries/sprite/sprite.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v1_0.h"

namespace Topgun {

TopgunEngine_v1_0::TopgunEngine_v1_0(OSystem *syst, const ADGameDescription *gameDesc, int version) :
	TopgunEngine(syst, gameDesc, version) {
	memset(_globalFlags, 0, sizeof(_globalFlags));
	memset(_tileOrder, 0, sizeof(_tileOrder));

	getKeymapControlRows(getGameId(), _controlProfiles);

	for (uint32 i = 0; i < kMaxControlProfiles; i++)
		_keymapControlsEnabled[i] = true;

	Common::Array<KeymapEntry> entries;
	getTopgunKeymapEntries(getGameId(), ConfMan.get("language"), entries);

	for (uint i = 0; i < entries.size(); i++) {
		if (entries[i].section == kKeymapSectionControls)
			continue;

		KeymapAction keymapAction;
		keymapAction.id = entries[i].id;
		keymapAction.scriptKey = entries[i].scriptKey;
		keymapAction.slot = entries[i].slot;
		_keymapActions.push_back(keymapAction);
	}
}

TopgunEngine_v1_0::~TopgunEngine_v1_0() {
}

void TopgunEngine_v1_0::initCDAudio() {
	if (!existExtractedCDAudioFiles(TG_HOST_FIRST_AUDIO_TRACK) && !isDataAndCDAudioReadFromSameCD())
		warnMissingExtractedCDAudio();

	g_system->getAudioCDManager()->open();
}

bool TopgunEngine_v1_0::rtStartup(bool runChecks) {
	return runStartup(runChecks, "herald.bin");
}

bool TopgunEngine_v1_0::runStartup(bool runChecks, const Common::String &firstContainer) {
	initCDAudio();

	setCursorImage(false);
	CursorMan.showMouse(true);

	bool ok = initEngineLibraries();

	if (ok) {
		_screenBox = true;
		display()->setHasPalette(!(ConfMan.hasKey("high_bit_depth") && ConfMan.getBool("high_bit_depth")));
		_flagMode640 = (display()->width() <= TG_DISPLAY_DEFAULT_WIDTH);

		if (runChecks) {
			ok = locateResourceFile(firstContainer);

			if (ok) {
				_appActive = true;
				invalidateScreen();
				handlePaintMessage();
				loadInitialScene(firstContainer);
			}
		}
	}

	if (!ok) {
		Message message;
		message.id = kMsgClose;
		dispatchMessage(message);
	}

	return ok;
}

uint16 TopgunEngine_v1_0::mainLoop() {
	Message message;

	while (!shouldQuit()) {
		if (_inputBusy) {
			_inputBusy = false;
			applyCursorFromRegister();
			removeMessages(kMsgLButtonDown);
		}

		if (peekMessage(message)) {
			if (message.id == kMsgQuit)
				return message.param;

			dispatchMessage(message);
		}

		if (_appActive) {
			audioLibrary()->audioService();
			spriteLibrary()->spriteAnimate();

			if (_numTimers != 0)
				serviceScheduledMsgTimerQueue();
		}

		presentScreenAndWait();
	}

	handleAppShutdown();

	return 0;
}

void TopgunEngine_v1_0::presentScreenAndWait() {
	if (_childWindowList)
		_childWindowList->paint(screen());

	if (screen()->isDirty() || display()->isPaletteChanged()) {
		screen()->update();
		display()->clearPaletteChanged();
	} else {
		g_system->updateScreen();
	}

	if (_childWindowList)
		_childWindowList->restore(screen());

	g_system->delayMillis(TG_HOST_LOOP_DELAY);
}

void TopgunEngine_v1_0::requestClose() {
	postMessage(kMsgClose, 0, 0);
}

bool TopgunEngine_v1_0::postMessage(uint16 id, uint32 param, uint32 data) {
	if (_numMsgsPosted >= TG_HOST_MAX_POSTED_MESSAGES)
		return false;

	Message &message = _messages[_numMsgsPosted];
	message.id = id;
	message.param = param;
	message.data = data;
	message.shift = false;
	message.ctrl = false;
	_numMsgsPosted++;
	return true;
}

bool TopgunEngine_v1_0::peekMessage(Message &message) {
	if (_numMsgsPosted > 0) {
		message = _messages[0];
		_numMsgsPosted--;
		memmove(&_messages[0], &_messages[1], _numMsgsPosted * sizeof(Message));
		return true;
	}

	if (!_shuttingDown && peekInputMessage(message))
		return true;

	if (_paintPending) {
		message.id = kMsgPaint;
		message.param = 0;
		message.data = 0;
		message.shift = false;
		message.ctrl = false;
		_paintPending = false;
		return true;
	}

	if (_quit) {
		message.id = kMsgQuit;
		message.param = _quitCode;
		message.data = 0;
		message.shift = false;
		message.ctrl = false;
		_quit = false;
		return true;
	}

	return false;
}

void TopgunEngine_v1_0::removeMessages(uint16 id) {
	uint16 kept = 0;

	for (uint16 i = 0; i < _numMsgsPosted; i++) {
		if (id != 0 && _messages[i].id != id) {
			_messages[kept] = _messages[i];
			kept++;
		}
	}

	_numMsgsPosted = kept;

	discardPendingInput(id);
}

void TopgunEngine_v1_0::clearMessages() {
	removeMessages(0);
	_paintPending = false;
}

void TopgunEngine_v1_0::invalidateScreen() {
	_paintPending = true;
}

void TopgunEngine_v1_0::validateScreen() {
	_paintPending = false;
}

void TopgunEngine_v1_0::postQuitMessage(uint16 exitCode) {
	_quit = true;
	_quitCode = exitCode;
}

void TopgunEngine_v1_0::dispatchMessage(const Message &message) {
	if (message.id == kMsgLButtonDown || message.id == kMsgRButtonDown) {
		handleMouseButtonDown((int16)(message.data & 0xFFFF), (int16)(message.data >> 16));
	} else if (message.id == kMsgActivate) {
		handleActivateMessage(message.param);
	} else if (message.id == kMsgKeyDown) {
		handleKeyDownMessage((Common::KeyCode)message.param, message.shift, message.ctrl);
	} else if (message.id == kMsgPaint) {
		handlePaintMessage();
	} else if (message.id == kMsgClose) {
		handleAppShutdown();
	} else if (message.id == kMsgSceneEnd) {
		handleSceneEndMessage();
	} else if (message.id == kMsgGotoScene) {
		switchToNextScene(_gotoRecord.name);
	} else if (message.id == kMsgRunScript) {
		if (message.param != 0)
			runScriptResource(message.param);
	}
}

void TopgunEngine_v1_0::resourceLoadProgressCallback() {
	spriteLibrary()->spriteAnimate();
	audioLibrary()->audioService();

	if (_active)
		advanceSceneFadeStep();

	if (_loading && _cdAudioPlaying) {
		audioLibrary()->audioCommand(0x73, 0, 0, nullptr);
		_cdAudioPlaying = false;
	}
}

void TopgunEngine_v1_0::clearInputMessageQueues() {
	removeMessages(kMsgLButtonDown);
	removeMessages(kMsgKeyDown);
}

bool TopgunEngine_v1_0::initEngineLibraries() {
	if (!spriteLibrary()->spriteInitLibrary())
		return false;

	if (audioLibrary()->audioInitLibrary(0x100) == 0)
		return false;

	spriteLibrary()->spriteSetMessageProc();
	spriteLibrary()->spriteSetServiceProc();
	return true;
}

bool TopgunEngine_v1_0::locateResourceFile(const Common::String &name) {
	if (Common::File::exists(Common::Path(name)))
		return true;

	GUIErrorMessageFormat(_("Can't open file '%s'."), name.c_str());
	return false;
}

void TopgunEngine_v1_0::handleActivateMessage(uint16 param) {
	bool active = (param != 0);

	if (_file != 0 && _appActive != active) {
		if (!active)
			audioLibrary()->audioActivate(0);

		_globalFlags[6] = active ? 1 : 0;
		_appActive = active;

		if (active) {
			audioLibrary()->audioActivate(1);

			if (_activationScript != 0)
				runScriptResource(_activationScript);

			applyCursorFromRegister();
		}
	}
}

void TopgunEngine_v1_0::handleAppShutdown() {
	_shuttingDown = true;
	_appActive = false;

	if (_file != 0)
		cleanupCurrentSceneAndContainer();

	spriteLibrary()->spriteExitLibrary();
	audioLibrary()->audioExitLibrary();

	clearMessages();
	postQuitMessage(0);
}

void TopgunEngine_v1_0::handlePaintMessage() {
	validateScreen();

	if (_screenBox)
		fillBackground();

	spriteLibrary()->spritePaint(0);
}

void TopgunEngine_v1_0::handleSceneEndMessage() {
	if (_sceneEndScript != 0) {
		runScriptResource(_sceneEndScript);
		spriteLibrary()->spriteAnimate();
		_sceneEndScript = 0;
	}

	destroySceneMainObjects();
}

void TopgunEngine_v1_0::fillBackground() {
	display()->clearScreen();
}

} // End of namespace Topgun
