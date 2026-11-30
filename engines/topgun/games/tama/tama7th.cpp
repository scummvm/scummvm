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

#include "common/path.h"
#include "common/textconsole.h"

#include "topgun/games/tama/tama7th.h"

namespace Topgun {

enum {
	kFunctionTama7thMakePersistent,
	kFunctionMidiPlayNote,
	kFunctionMidiStopNote,
	kFunctionMidiStopAll,
	kFunctionMidiPlayPitchBend,
	kFunctionMidiPlayController,
	kFunctionMidiPlaySetChannels,
	kFunctionEMailIsAvailable,
	kFunctionEMailCreateMessage,
	kFunctionEMailSend,
	kFunctionEMailSetInfo,
	kFunctionTamagoAction,
	kFunctionTamagoClose,
	kFunctionTamagoCloseScrap,
	kFunctionTamagoGetNumActive,
	kFunctionTamagoGetNumScrap,
	kFunctionTamagoEnumActive,
	kFunctionTamagoEnumScrap,
	kFunctionTamagoNew,
	kFunctionTamagoOpen,
	kFunctionTamagoQuery,
	kFunctionTamagoQueryScrap,
	kFunctionTamagoSave,
	kFunctionTamagoSaveAs,
	kFunctionTamagoToScrapBook,
	kFunctionTamagoIsScreenSaver,
	kFunctionTamagoMakeScreenSaver,
	kFunctionTamagoGoHome,
	kFunctionVolumeSetWaveVolume,
	kFunctionVolumeGetWaveVolume,
	kFunctionVolumeGetWaveIncrements,
	kFunctionVolumeSetMidiVolume,
	kFunctionVolumeGetMidiVolume,
	kFunctionVolumeGetMidiIncrements,
	kFunctionInternetOpenURL,
	kFunctionEditCtrlCreate,
	kFunctionEditCtrlDestroy,
	kFunctionEditCtrlHasFocus,
	kFunctionEditCtrlKillFocus,
	kFunctionEditCtrlSetFocus,
	kFunctionEditCtrlSetText,
	kFunctionEditCtrlGetText,
	kFunctionEditCtrlShow,
	kFunctionEditCtrlUpdateWindow,
	kFunctionDialogHatchSequence,
	kFunctionDialogPrompt,
	kFunctionDialogSetLanguage,
	kFunctionDialogSignalAttention,
	kFunctionSaveMakeFileName,
	kFunctionSaveDeleteFile,
	kFunctionSaveDIBToFile,
	kFunctionPrintDIB,
	kFunctionMessageFormat,
	kFunctionHelpShow,
	kFunctionWindowClose,
	kFunctionWindowFlashTitleBar,
	kFunctionWindowGenerateMouseMove,
	kFunctionWindowRestore,
	kFunctionWindowSetName,
	kFunctionWindowShow,
	kFunctionWindowShowFullScreen,
	kFunctionCount
};

static const char *const kTama7thFunctionNames[kFunctionCount] = {
	"Tama7th_MakePersistent",
	"MidiPlayNote",
	"MidiStopNote",
	"MidiStopAll",
	"MidiPlayPitchBend",
	"MidiPlayController",
	"MidiPlaySetChannels",
	"EMail_IsAvailable",
	"EMail_CreateMessage",
	"EMail_Send",
	"EMail_SetInfo",
	"TamagoAction",
	"TamagoClose",
	"TamagoCloseScrap",
	"TamagoGetNumActive",
	"TamagoGetNumScrap",
	"TamagoEnumActive",
	"TamagoEnumScrap",
	"TamagoNew",
	"TamagoOpen",
	"TamagoQuery",
	"TamagoQueryScrap",
	"TamagoSave",
	"TamagoSaveAs",
	"TamagoToScrapBook",
	"TamagoIsScreenSaver",
	"TamagoMakeScreenSaver",
	"TamagoGoHome",
	"Volume_SetWaveVolume",
	"Volume_GetWaveVolume",
	"Volume_GetWaveIncrements",
	"Volume_SetMidiVolume",
	"Volume_GetMidiVolume",
	"Volume_GetMidiIncrements",
	"Internet_OpenURL",
	"EditCtrl_Create",
	"EditCtrl_Destroy",
	"EditCtrl_HasFocus",
	"EditCtrl_KillFocus",
	"EditCtrl_SetFocus",
	"EditCtrl_SetText",
	"EditCtrl_GetText",
	"EditCtrl_Show",
	"EditCtrl_UpdateWindow",
	"Dialog_HatchSequence",
	"Dialog_Prompt",
	"Dialog_SetLanguage",
	"Dialog_SignalAttention",
	"Save_MakeFileName",
	"Save_DeleteFile",
	"Save_DIBToFile",
	"PrintDIB",
	"Message_Format",
	"Help_Show",
	"Window_Close",
	"Window_FlashTitleBar",
	"Window_GenerateMouseMove",
	"Window_Restore",
	"Window_SetName",
	"Window_Show",
	"Window_ShowFullScreen"
};

Tama7thPlugin::Tama7thPlugin(PluginServices32 *host, const Common::String &fileName) : _host(host), _fileName(fileName) {
}

Tama7thPlugin::~Tama7thPlugin() {
	delete _context;
}

bool Tama7thPlugin::init() {
	if (_context) {
		addOrReleaseSelfReference(false);
		return true;
	}

	if (!_resources.loadFromEXE(Common::Path(_fileName)))
		return false;

	_context = new Tama7thContext();

	if (!createContext()) {
		freeContext();
		return false;
	}

	return true;
}

void Tama7thPlugin::free() {
	if (_context->selfLoaded)
		addOrReleaseSelfReference(true);
	else
		freeContext();
}

int Tama7thPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kFunctionCount; i++) {
		if (name == kTama7thFunctionNames[i])
			return i;
	}

	return -1;
}

int32 Tama7thPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= kFunctionCount) {
		warning("Tama7thPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	uint32 expected = 0;
	switch (function) {
	case kFunctionVolumeSetWaveVolume:
	case kFunctionVolumeSetMidiVolume:
	case kFunctionWindowFlashTitleBar:
	case kFunctionWindowSetName:
		expected = 1;
		break;
	case kFunctionMidiStopNote:
	case kFunctionMidiPlayPitchBend:
	case kFunctionMidiPlaySetChannels:
	case kFunctionWindowShowFullScreen:
		expected = 2;
		break;
	case kFunctionMidiPlayController:
		expected = 3;
		break;
	case kFunctionMidiPlayNote:
		expected = 5;
		break;
	case kFunctionWindowShow:
		expected = 6;
		break;
	}

	if (count < expected)
		warning("Tama7thPlugin::callFunction(): function %d expects %u arguments, got %u", function, expected, count);

	int32 values[kTama7thMaxArguments];
	for (uint32 i = 0; i < kTama7thMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kFunctionTama7thMakePersistent:
		makePersistent();
		return 1;
	case kFunctionMidiPlayNote:
		return midiPlayNote(values[0], values[1], values[2], values[3], values[4]);
	case kFunctionMidiStopNote:
		return midiStopNote(values[0], values[1]);
	case kFunctionMidiStopAll:
		return midiStopAll();
	case kFunctionMidiPlayPitchBend:
		return midiPlayPitchBend(values[0], values[1]);
	case kFunctionMidiPlayController:
		return midiPlayController(values[0], values[1], values[2]);
	case kFunctionMidiPlaySetChannels:
		return midiPlaySetChannels(values[0], values[1]);
	case kFunctionVolumeSetWaveVolume:
		return volumeSetWaveVolume(values[0]);
	case kFunctionVolumeGetWaveVolume:
		return volumeGetWaveVolume();
	case kFunctionVolumeGetWaveIncrements:
		return volumeGetWaveIncrements();
	case kFunctionVolumeSetMidiVolume:
		return volumeSetMidiVolume(values[0]);
	case kFunctionVolumeGetMidiVolume:
		return volumeGetMidiVolume();
	case kFunctionVolumeGetMidiIncrements:
		return volumeGetMidiIncrements();
	case kFunctionWindowClose:
		return windowClose();
	case kFunctionWindowFlashTitleBar:
		return windowFlashTitleBar();
	case kFunctionWindowGenerateMouseMove:
		return windowGenerateMouseMove();
	case kFunctionWindowRestore:
		return windowRestore();
	case kFunctionWindowSetName:
		return windowSetName(values[0]);
	case kFunctionWindowShow:
		return windowShow(values[0], values[1], values[2], values[3], values[5]);
	case kFunctionWindowShowFullScreen:
		return windowShowFullScreen(values[1]);
	}

	warning("Tama7thPlugin::callFunction(): the function '%s' is not implemented", kTama7thFunctionNames[function]);
	return 0;
}

void Tama7thPlugin::tick() {
	for (uint32 i = 0; i < _context->idleCallbackCount; i++)
		(this->*_context->idleCallbacks[i])();
}

bool Tama7thPlugin::createContext() {
	_context->initialized = false;

	return initializeContext();
}

bool Tama7thPlugin::initializeContext() {
	if (_context->initialized)
		return true;

	_context->initialized = midiInit() && attachToParentWindow();

	return _context->initialized;
}

void Tama7thPlugin::freeContext() {
	if (!_context)
		return;

	if (_context->initialized)
		shutdownContext();

	delete _context;
	_context = nullptr;
}

void Tama7thPlugin::shutdownContext() {
	if (!_context->initialized)
		return;

	midiShutdown();
	detachFromParentWindow();

	_context->initialized = false;
}

void Tama7thPlugin::makePersistent() {
	_context->selfLoaded = true;
}

void Tama7thPlugin::addOrReleaseSelfReference(bool add) {
	if (add) {
		_host->addModuleReference(this);
		return;
	}

	_host->releaseModuleReference(this);
	_context->selfLoaded = false;

	if (_context->idleCallbackCount != 0)
		_hasTickCallback = true;
}

bool Tama7thPlugin::registerIdleCallback(TamaIdleCallback callback) {
	if (_context->idleCallbackCount >= kTama7thMaxIdleCallbacks)
		return false;

	_context->idleCallbacks[_context->idleCallbackCount] = callback;
	_context->idleCallbackCount++;

	if (_context->idleCallbackCount == 1)
		_hasTickCallback = true;

	return true;
}

void Tama7thPlugin::unregisterIdleCallback(TamaIdleCallback callback) {
	for (uint32 i = 0; i < _context->idleCallbackCount; i++) {
		if (_context->idleCallbacks[i] != callback)
			continue;

		for (uint32 j = i; j + 1 < _context->idleCallbackCount; j++)
			_context->idleCallbacks[j] = _context->idleCallbacks[j + 1];

		_context->idleCallbackCount--;

		if (_context->idleCallbackCount == 0)
			_hasTickCallback = false;

		return;
	}
}

} // End of namespace Topgun
