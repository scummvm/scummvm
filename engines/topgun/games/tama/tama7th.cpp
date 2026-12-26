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
	case kFunctionTamagoClose:
	case kFunctionTamagoCloseScrap:
	case kFunctionTamagoEnumScrap:
	case kFunctionTamagoSave:
	case kFunctionVolumeSetWaveVolume:
	case kFunctionVolumeSetMidiVolume:
	case kFunctionWindowFlashTitleBar:
	case kFunctionWindowSetName:
	case kFunctionDialogSetLanguage:
	case kFunctionEditCtrlDestroy:
	case kFunctionEditCtrlHasFocus:
	case kFunctionEditCtrlSetFocus:
	case kFunctionEditCtrlUpdateWindow:
	case kFunctionEMailIsAvailable:
	case kFunctionTamagoMakeScreenSaver:
	case kFunctionInternetOpenURL:
	case kFunctionHelpShow:
		expected = 1;
		break;
	case kFunctionMidiStopNote:
	case kFunctionMidiPlayPitchBend:
	case kFunctionMidiPlaySetChannels:
	case kFunctionTamagoEnumActive:
	case kFunctionTamagoGoHome:
	case kFunctionTamagoSaveAs:
	case kFunctionWindowShowFullScreen:
	case kFunctionEditCtrlSetText:
	case kFunctionEditCtrlGetText:
	case kFunctionEditCtrlShow:
	case kFunctionPrintDIB:
		expected = 2;
		break;
	case kFunctionMidiPlayController:
	case kFunctionTamagoOpen:
	case kFunctionTamagoQuery:
	case kFunctionTamagoQueryScrap:
	case kFunctionTamagoToScrapBook:
	case kFunctionMessageFormat:
	case kFunctionDialogHatchSequence:
	case kFunctionDialogPrompt:
		expected = 3;
		break;
	case kFunctionTamagoAction:
	case kFunctionTamagoNew:
		expected = 4;
		break;
	case kFunctionMidiPlayNote:
		expected = 5;
		break;
	case kFunctionWindowShow:
	case kFunctionEditCtrlCreate:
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
	case kFunctionTamagoAction:
		return tamagoAction(findPet(values[0]), values[1], values[2], values[3]);
	case kFunctionTamagoClose:
		return tamagoClose(findPet(values[0]));
	case kFunctionTamagoNew:
		return tamagoNew(values[0], values[1], values[2], values[3]);
	case kFunctionTamagoOpen:
		return tamagoOpen(values[0], values[1], values[2]);
	case kFunctionTamagoQuery:
		return tamagoQuery(findPet(values[0]), values[1], values[2]);
	case kFunctionTamagoQueryScrap:
		return tamagoQueryScrap(findScrapRecord(values[0]), values[1], values[2]);
	case kFunctionTamagoGoHome:
		return tamagoGoHome(findPet(values[0]), values[1]);
	case kFunctionMessageFormat:
		return messageFormat(values[0], values[1], values[2]);
	case kFunctionTamagoCloseScrap:
		return tamagoCloseScrap(values[0]);
	case kFunctionTamagoGetNumActive:
		return tamagoGetNumActive();
	case kFunctionTamagoGetNumScrap:
		return tamagoGetNumScrap();
	case kFunctionTamagoEnumActive:
		return tamagoEnumActive(values[0], values[1]);
	case kFunctionTamagoEnumScrap:
		return tamagoEnumScrap(values[0]);
	case kFunctionTamagoSave:
		return tamagoSave(findPet(values[0]));
	case kFunctionTamagoSaveAs:
		return tamagoSaveAs(findPet(values[0]), values[1]);
	case kFunctionDialogHatchSequence:
		return dialogHatchSequence(values[0], values[1], values[2]);
	case kFunctionDialogPrompt:
		return dialogPrompt(values[0], values[1], values[2]);
	case kFunctionDialogSetLanguage:
		return dialogSetLanguage(values[0]);
	case kFunctionDialogSignalAttention:
		return dialogSignalAttention();
	case kFunctionTamagoToScrapBook:
		return tamagoToScrapBook(findPet(values[0]), values[1], values[2]);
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
	case kFunctionEditCtrlCreate:
		return editCtrlCreate(values[0], values[1], values[2], values[3], values[4], values[5]);
	case kFunctionEditCtrlDestroy:
		return editCtrlDestroy(values[0]);
	case kFunctionEditCtrlHasFocus:
		return editCtrlHasFocus(values[0]);
	case kFunctionEditCtrlKillFocus:
		return editCtrlKillFocus();
	case kFunctionEditCtrlSetFocus:
		return editCtrlSetFocus(values[0]);
	case kFunctionEditCtrlSetText:
		return editCtrlSetText(values[0], values[1]);
	case kFunctionEditCtrlGetText:
		return editCtrlGetText(values[0], values[1]);
	case kFunctionEditCtrlShow:
		return editCtrlShow(values[0], values[1]);
	case kFunctionEditCtrlUpdateWindow:
		return editCtrlUpdateWindow(values[0]);
	case kFunctionEMailIsAvailable:
		return eMailIsAvailable(values[0]);
	case kFunctionTamagoIsScreenSaver:
		return tamagoIsScreenSaver();
	case kFunctionTamagoMakeScreenSaver:
		return tamagoMakeScreenSaver(values[0]);
	case kFunctionInternetOpenURL:
		return internetOpenUrl(values[0]);
	case kFunctionPrintDIB:
		return printDib(values[0], values[1]);
	case kFunctionHelpShow:
		return helpShow();
	}

	warning("Tama7thPlugin::callFunction(): the function '%s' is not implemented", kTama7thFunctionNames[function]);
	return 0;
}

void Tama7thPlugin::tick() {
	for (uint32 i = 0; i < _context->idleCallbackCount; i++)
		(this->*_context->idleCallbacks[i])();
}

int32 Tama7thPlugin::messageFormat(int32 text, int32 resource, int32 line) {
	_host->setText(text, "");

	if (!_host->loadResource(resource))
		return 0;

	uint32 size = 0;
	const byte *data = _host->getResourceData(resource, size);
	if (!data)
		return 0;

	uint32 start = 0;

	while (line != 0) {
		while (start < size && data[start] != '\r' && data[start] != '\n')
			start++;

		while (start < size && (data[start] == '\r' || data[start] == '\n'))
			start++;

		if (start >= size)
			break;

		line--;
	}

	start += kTama7thMessagePrefixLength;

	if (line != 0 || start >= size) {
		warning("Tama7thPlugin::messageFormat(): the line is past the end of the resource %d", resource);
		return 0;
	}

	uint32 end = start;
	while (end < size && data[end] != '\r' && data[end] != '\n')
		end++;

	if (end - start >= kTama7thMaxMessageLength)
		end = start + kTama7thMaxMessageLength;
	else if (end >= size)
		warning("Tama7thPlugin::messageFormat(): the last line of the resource %d has no end", resource);

	Common::String message((const char *)data + start, end - start);

	return _host->setText(text, message.c_str());
}

bool Tama7thPlugin::createContext() {
	_context->initialized = false;

	return initializeContext();
}

bool Tama7thPlugin::initializeContext() {
	if (_context->initialized)
		return true;

	_context->initialized = midiInit() && registerEditCtrlHooks() && initPetManager() && attachToParentWindow();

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

	unregisterEditCtrlHooks();
	midiShutdown();
	shutdownPetManager();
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
