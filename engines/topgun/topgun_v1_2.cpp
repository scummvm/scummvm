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
#include "common/file.h"
#include "common/path.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/translation.h"

#include "gui/message.h"

#include "topgun/display.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

TopgunEngine_v1_2::TopgunEngine_v1_2(OSystem *syst, const ADGameDescription *gameDesc, int version) :
	TopgunEngine_v1_1(syst, gameDesc, version) {
	if (version < kVersionV1_2_3_2) {
		setAudioLibrary(new AudioLibrary_v1_2(this));

		if (version >= kVersionV1_2_3_1) {
			setResourceLibrary(new ResourceLibrary_v1_2_4(this));
			setSpriteLibrary(new SpriteLibrary_v1_2_4(this));
		} else {
			setResourceLibrary(new ResourceLibrary_v1_2(this));
			setSpriteLibrary(new SpriteLibrary_v1_2(this));
		}
	}

	if (version >= kVersionV1_2_3 && version < kVersionV1_2_3_2) {
		byte keys[TG_DEVICE_V1_2_3_NUM_KEYBOARD_SETS][TG_DEVICE_V1_2_3_KEYBOARD_SET_SLOTS] = {
			{ 0x26, 0x28, 0x25, 0x27, 0x2D, 0x24 },
			{ 0x53, 0x58, 0x5A, 0x43, 0x56, 0x42 }
		};

		if (version == kVersionV1_2_3_1) {
			keys[0][4] = 0x39;
			keys[0][5] = 0x30;
			keys[1][4] = 0x31;
			keys[1][5] = 0x32;
		}

		for (uint16 i = 0; i < TG_DEVICE_V1_2_3_NUM_KEYBOARD_SETS; i++)
			memcpy(_keyboardSetKeys[i], keys[i], sizeof(keys[i]));
	}

	memset(&_variableTable, 0, sizeof(_variableTable));
	memset(_currentSceneName, 0, sizeof(_currentSceneName));

	if (version >= kVersionV1_2_3)
		_argumentFrame = (version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_FIRST_FRAME_INDEX : TG_HOST_V1_2_3_FIRST_FRAME_INDEX;

	if (version >= kVersionV2_0)
		_argumentFrame = TG_HOST_V2_0_FIRST_FRAME_INDEX;
}

TopgunEngine_v1_2::~TopgunEngine_v1_2() {
	unloadPluginLibrary();

	delete _pluginHost;
	_pluginHost = nullptr;

	destroyCursorResources();
	destroyAllMovieObjects();
	destroyAllTextObjects();

	delete spriteLibrary();
	setSpriteLibrary(nullptr);
	delete audioLibrary();
	setAudioLibrary(nullptr);
	delete resourceLibrary();
	setResourceLibrary(nullptr);
}

void TopgunEngine_v1_2::syncSoundSettings() {
	TopgunEngine_v1_1::syncSoundSettings();

	if (_version >= kVersionV1_2_3_1)
		audioLib()->applyMidiDeviceVolume();
}

void TopgunEngine_v1_2::spriteQueueDoneService(int32 sprite, uint16 tag) {
	if (_queueDoneScript != 0)
		static_cast<TopgunEngine_v1_2_4 *>(this)->enqueuePostedScriptRun((uint16)(_queueDoneScript - TG_HOST_V1_2_4_LITERAL_BIAS), sprite, tag);
}

void TopgunEngine_v1_2::spriteMessageService(byte *record, int32 spriteId) {
	if (_version >= kVersionV1_2_2) {
		if (_scriptsDisabled)
			return;

		uint16 variable = TG_HOST_V1_2_2_VARIABLE_EVENT_PARAMETER;
		if (_version >= kVersionV1_2_3)
			variable = TG_HOST_V1_2_3_VARIABLE_EVENT_PARAMETER;

		_variableTable.words[variable] = operandValue(spriteId);
	}

	spriteMessageService(record);
}

uint16 TopgunEngine_v1_2::variableIndex(int32 operand) const {
	uint16 firstArgumentSlot = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_FIRST_ARGUMENT_SLOT : TG_HOST_V1_2_3_FIRST_ARGUMENT_SLOT;
	uint32 slot = (uint32)wrapValue(operand);

	if (_version < kVersionV1_2_3 || slot < firstArgumentSlot)
		return (uint16)slot;

	if (slot - firstArgumentSlot > _argumentFrame) {
		warning("TopgunEngine_v1_2::variableIndex(): argument slot %u is out of range", slot);
		return 0;
	}

	return (uint16)(_argumentFrame - (slot - firstArgumentSlot));
}

int32 TopgunEngine_v1_2::variableSlot(uint16 index) const {
	if (is32Bit())
		return (int32)_variableTable.longs[index];

	return _variableTable.words[index];
}

void TopgunEngine_v1_2::setVariableSlot(uint16 index, int32 value) {
	if (is32Bit())
		_variableTable.longs[index] = (uint32)value;
	else
		_variableTable.words[index] = (uint16)value;
}

int32 TopgunEngine_v1_2::wrapValue(int32 value) const {
	if (is32Bit())
		return value;

	return (uint16)value;
}

int32 TopgunEngine_v1_2::signedValue(int32 value) const {
	if (is32Bit())
		return value;

	return (int16)value;
}

uint16 TopgunEngine_v1_2::scriptFieldSize() const {
	return is32Bit() ? 4 : 2;
}

uint16 TopgunEngine_v1_2::callCountOffset() const {
	return is32Bit() ? TG_SCRIPT_V2_0_6_CALL_COUNT : TG_SCRIPT_V2_0_CALL_COUNT;
}

uint16 TopgunEngine_v1_2::callHeaderSize() const {
	return is32Bit() ? TG_SCRIPT_V2_0_6_CALL_HEADER_SIZE : TG_SCRIPT_V2_0_CALL_HEADER_SIZE;
}

int32 TopgunEngine_v1_2::operandValue(int32 operand) const {
	if (is32Bit())
		return operand;

	uint16 shortOperand = (uint16)operand;

	if (_version >= kVersionV2_0)
		return shortOperand;

	uint16 lastOperand = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LAST_OPERAND_INDEX : TG_HOST_V1_2_VARIABLE_LAST_INDEX;

	if (shortOperand > lastOperand)
		return (uint16)(shortOperand + ((_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS));

	return _variableTable.words[variableIndex(shortOperand)];
}

int32 TopgunEngine_v1_2::readVariable(int32 index) const {
	uint16 lastOperand = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LAST_OPERAND_INDEX : TG_HOST_V1_2_VARIABLE_LAST_INDEX;

	if (_version >= kVersionV2_0)
		lastOperand = (uint16)(TG_HOST_V1_2_4_FIRST_ARGUMENT_SLOT + _argumentFrame);

	if ((uint32)wrapValue(index) > lastOperand) {
		warning("TopgunEngine_v1_2::readVariable(): variable %d is out of range", wrapValue(index));
		return 0;
	}

	return variableSlot(variableIndex(index));
}

void TopgunEngine_v1_2::writeVariable(int32 index, int32 value) {
	uint16 lastOperand = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LAST_OPERAND_INDEX : TG_HOST_V1_2_VARIABLE_LAST_INDEX;

	if (_version >= kVersionV2_0)
		lastOperand = (uint16)(TG_HOST_V1_2_4_FIRST_ARGUMENT_SLOT + _argumentFrame);

	if ((uint32)wrapValue(index) > lastOperand) {
		warning("TopgunEngine_v1_2::writeVariable(): variable %d is out of range", wrapValue(index));
		return;
	}

	setVariableSlot(variableIndex(index), value);
}

int32 TopgunEngine_v1_2::operandAddress(int32 operand) const {
	if (is32Bit())
		return TG_SCRIPT_V2_0_6_TABLE_ADDRESS + 4 * variableIndex(operand);

	uint16 tableAddress = TG_SCRIPT_V1_2_3_TABLE_ADDRESS;
	if (_version >= kVersionV2_0_1)
		tableAddress = TG_SCRIPT_V2_0_1_TABLE_ADDRESS;
	else if (_version >= kVersionV2_0)
		tableAddress = TG_SCRIPT_V2_0_TABLE_ADDRESS;
	else if (_version >= kVersionV1_2_12)
		tableAddress = TG_SCRIPT_V1_2_12_TABLE_ADDRESS;
	else if (_version >= kVersionV1_2_3_2)
		tableAddress = TG_SCRIPT_V1_2_4_TABLE_ADDRESS;
	else if (_version >= kVersionV1_2_3_1)
		tableAddress = TG_SCRIPT_V1_2_3_1_TABLE_ADDRESS;

	return (uint16)(tableAddress + 2 * variableIndex(operand));
}

int32 TopgunEngine_v1_2::readAddress(int32 address) const {
	if (is32Bit()) {
		uint32 offset = (uint32)address - TG_SCRIPT_V2_0_6_TABLE_ADDRESS;

		if ((offset & 3) != 0 || offset / 4 >= TG_HOST_V1_2_TABLE_SIZE) {
			warning("TopgunEngine_v1_2::readAddress(): address 0x%X is not inside the variable table", address);
			return 0;
		}

		return variableSlot((uint16)(offset / 4));
	}

	uint16 shortAddress = (uint16)address;
	uint16 tableAddress = TG_SCRIPT_V1_2_3_TABLE_ADDRESS;
	if (_version >= kVersionV2_0_1)
		tableAddress = TG_SCRIPT_V2_0_1_TABLE_ADDRESS;
	else if (_version >= kVersionV2_0)
		tableAddress = TG_SCRIPT_V2_0_TABLE_ADDRESS;
	else if (_version >= kVersionV1_2_12)
		tableAddress = TG_SCRIPT_V1_2_12_TABLE_ADDRESS;
	else if (_version >= kVersionV1_2_3_2)
		tableAddress = TG_SCRIPT_V1_2_4_TABLE_ADDRESS;
	else if (_version >= kVersionV1_2_3_1)
		tableAddress = TG_SCRIPT_V1_2_3_1_TABLE_ADDRESS;

	uint16 index = (uint16)((shortAddress - tableAddress) / 2);

	if (shortAddress < tableAddress || ((shortAddress - tableAddress) & 1) != 0 || index >= TG_HOST_V1_2_TABLE_SIZE) {
		warning("TopgunEngine_v1_2::readAddress(): address 0x%X is not inside the variable table", shortAddress);
		return 0;
	}

	return variableSlot(index);
}

void TopgunEngine_v1_2::writeAddress(int32 address, int32 value) {
	if (is32Bit()) {
		uint32 offset = (uint32)address - TG_SCRIPT_V2_0_6_TABLE_ADDRESS;

		if ((offset & 3) != 0 || offset / 4 >= TG_HOST_V1_2_TABLE_SIZE) {
			warning("TopgunEngine_v1_2::writeAddress(): address 0x%X is not inside the variable table", address);
			return;
		}

		setVariableSlot((uint16)(offset / 4), value);
		return;
	}

	uint16 shortAddress = (uint16)address;
	uint16 tableAddress = TG_SCRIPT_V1_2_3_TABLE_ADDRESS;
	if (_version >= kVersionV2_0_1)
		tableAddress = TG_SCRIPT_V2_0_1_TABLE_ADDRESS;
	else if (_version >= kVersionV2_0)
		tableAddress = TG_SCRIPT_V2_0_TABLE_ADDRESS;
	else if (_version >= kVersionV1_2_12)
		tableAddress = TG_SCRIPT_V1_2_12_TABLE_ADDRESS;
	else if (_version >= kVersionV1_2_3_2)
		tableAddress = TG_SCRIPT_V1_2_4_TABLE_ADDRESS;
	else if (_version >= kVersionV1_2_3_1)
		tableAddress = TG_SCRIPT_V1_2_3_1_TABLE_ADDRESS;

	uint16 index = (uint16)((shortAddress - tableAddress) / 2);

	if (shortAddress < tableAddress || ((shortAddress - tableAddress) & 1) != 0 || index >= TG_HOST_V1_2_TABLE_SIZE) {
		warning("TopgunEngine_v1_2::writeAddress(): address 0x%X is not inside the variable table", shortAddress);
		return;
	}

	setVariableSlot(index, value);
}

bool TopgunEngine_v1_2::postMessage(uint16 id, uint32 param, uint32 data) {
	if (id == kMsgV1_2MemoryError || (_version >= kVersionV1_2_1 && id == kMsgV1_2_1IoError)) {
		// The fatal quit messages are handled synchronously
		flushPostedScriptMessages();

		if (_version >= kVersionV1_2_1)
			_fatalCode = id;

		_scriptsDisabled = true;
		postMessage(kMsgClose, 0, 0);

		if (_version < kVersionV1_2_1)
			_memoryError = true;

		return true;
	}

	return TopgunEngine_v1_1::postMessage(id, param, data);
}

void TopgunEngine_v1_2::resourceLoadProgressCallback() {
	spriteLib()->spriteAnimate();

	if (_loading && _cdAudioPlaying)
		_cdAudioPlaying = ((byte)audioLib()->audioStopCd() != 0);
}

uint16 TopgunEngine_v1_2::audioCreateWave(const byte *header, uint16 waveInfo) {
	SoundCreateInfo_v1_2 info;
	memcpy(info.header, header, TG_AUDIO_V1_2_CREATE_HEADER_SIZE);
	info.readProc = TG_AUDIO_V1_2_PROC_RESOURCE_WAVE;
	info.rewindProc = TG_AUDIO_V1_2_PROC_RESOURCE_WAVE;
	info.closeProc = TG_AUDIO_V1_2_PROC_RESOURCE_WAVE;
	info.handle = waveInfo;

	return audioLib()->audioCreateWave(&info);
}

uint16 TopgunEngine_v1_2::audioCreateMidiEvent(const byte *header, uint16 midiInfo) {
	MidiCreateInfo_v1_2_4 info;

	uint16 headerSize = TG_AUDIO_V1_2_3_MIDI_HEADER_SIZE;
	if (is32Bit())
		headerSize = TG_AUDIO_V2_0_6_MIDI_HEADER_SIZE;
	else if (_version >= kVersionV1_2_3_2 && _version <= kVersionV1_2_6)
		headerSize = TG_AUDIO_V1_2_3_2_MIDI_HEADER_SIZE;
	else if (_version == kVersionV1_2_3_1)
		headerSize = TG_AUDIO_V1_2_3_1_MIDI_HEADER_SIZE;

	memcpy(info.header, header, headerSize);
	info.readProc = TG_AUDIO_V1_2_3_PROC_RESOURCE_MIDI;
	info.closeProc = TG_AUDIO_V1_2_3_PROC_RESOURCE_MIDI;

	if (_version == kVersionV1_2_3_1)
		info.rewindProc = TG_AUDIO_V1_2_3_PROC_RESOURCE_MIDI;

	info.handle = midiInfo;

	return audioLib()->audioCreateMidi(&info);
}

uint32 TopgunEngine_v1_2::audioSourceRead(uint16 proc, uint16 handle, byte *destination, uint32 count) {
	if (proc == TG_AUDIO_V1_2_PROC_RESOURCE_WAVE || (_version >= kVersionV1_2_3 && proc == TG_AUDIO_V1_2_3_PROC_RESOURCE_MIDI))
		return (uint32)resourceLib()->waveRead(handle, destination, (int32)count);

	if (proc == TG_AUDIO_V1_2_PROC_MOVIE_AUDIO)
		return movieAudioFill(handle, destination, count);

	warning("TopgunEngine_v1_2::audioSourceRead(): unknown source procedure %d", proc);
	return 0;
}

uint32 TopgunEngine_v1_2::audioSourceRewind(uint16 proc, uint16 handle) {
	if (proc == TG_AUDIO_V1_2_PROC_RESOURCE_WAVE || (_version == kVersionV1_2_3_1 && proc == TG_AUDIO_V1_2_3_PROC_RESOURCE_MIDI))
		return resourceLib()->waveRewind(handle);

	return 0;
}

void TopgunEngine_v1_2::audioSourceClose(uint16 proc, uint16 handle) {
	if (proc == TG_AUDIO_V1_2_PROC_RESOURCE_WAVE || (_version >= kVersionV1_2_3 && proc == TG_AUDIO_V1_2_3_PROC_RESOURCE_MIDI))
		resourceLib()->waveDone(handle);
}

void TopgunEngine_v1_2::resourceSendMessage(uint16 window, uint16 message) {
	postMessage(message, 0, 0);
}

bool TopgunEngine_v1_2::resourceEnumCallback(uint16 type, uint32 offset, uint32 size) {
	return true;
}

bool TopgunEngine_v1_2::resourceVariableCallback(uint16 id, uint16 value, const char *name) {
	if (_currentSceneIndex >= _sceneEntries.size() || id >= TG_HOST_V1_2_NUM_SCENE_VARIABLES) {
		warning("TopgunEngine_v1_2::resourceVariableCallback(): variable %d is out of range", id);
		return true;
	}

	_sceneEntries[_currentSceneIndex].variables.words[id] = value;
	return true;
}

bool TopgunEngine_v1_2::resourceVariablePairCallback(uint32 id, uint32 value) {
	uint16 numSceneVariables = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_NUM_SCENE_VARIABLES : TG_HOST_V1_2_3_NUM_SCENE_VARIABLES;

	if (_currentSceneIndex >= _sceneEntries.size() || id >= numSceneVariables) {
		warning("TopgunEngine_v1_2::resourceVariablePairCallback(): variable %u is out of range", id);
		return true;
	}

	if (is32Bit())
		_sceneEntries[_currentSceneIndex].variables.longs[id] = value;
	else
		_sceneEntries[_currentSceneIndex].variables.words[id] = (uint16)value;

	return true;
}

void TopgunEngine_v1_2::spriteServiceProc(uint16 word) {
	audioLib()->audioService();
}

byte *TopgunEngine_v1_2::spriteBitmapProvider(int32 id, bool release) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "spriteBitmapProvider"))
		return nullptr;

	if (_version >= kVersionV1_2_1) {
		ResourceRecord &record = _records[index];

		if (release) {
			if (record.refCount != 0) {
				record.refCount--;

				if (record.refCount == 0)
					destroyResourceObjectByType(id, resourceLib()->resGetType(_file, index));
			}

			return nullptr;
		}

		uint16 type = resourceLib()->resGetType(_file, index);
		uint16 bitmapGroupType = kResV1_2_1BitmapGroup;
		bool loaded = false;

		if (_version >= kVersionV1_2_12)
			bitmapGroupType = kResV1_2_12Cell;
		else if (_version >= kVersionV1_2_6)
			bitmapGroupType = kResV1_2_6BitmapGroup;
		else if (_version >= kVersionV1_2_3_1)
			bitmapGroupType = kResV1_2_4BitmapGroup;
		else if (_version >= kVersionV1_2_3)
			bitmapGroupType = kResV1_2_3BitmapGroup;

		if (type == ((_version >= kVersionV1_2_3_2) ? kResV1_2_4Bitmap : kResV1_2_3Bitmap))
			loaded = ensureBitmapResourceLoaded(id);
		else if (type == bitmapGroupType)
			loaded = ensureBitmapGroupResourceLoaded(id);

		if (!loaded)
			return nullptr;

		record.refCount++;
		return record.data;
	}

	if (release) {
		_records[index].refCount--;
		freeBitmapBlobIfUnreferenced(id);
		return nullptr;
	}

	if (!ensureBitmapResourceLoaded(id))
		return nullptr;

	_records[index].refCount++;
	return _records[index].data;
}

bool TopgunEngine_v1_2::rtStartup(bool runChecks) {
	if (getGameId() == "tuneland")
		return runStartup("TuneLand", "herald.bin");

	if (getGameId() == "peterwolf")
		return runStartup("Peter And The Wolf", "peter.bin");

	if (getGameId() == "battlebeast") {
		addDemoDirectory("BEAST");
		return runStartup("Battle Beast", "beast.bin");
	}

	if (getGameId() == "virgilreality") {
		addDemoDirectory("VIRGIL");
		return runStartup("Virgil Reality Sampler", "library.bin");
	}

	if (_version >= kVersionV1_2_1) {
		Common::String container = getGameId() + ".bin";

		if (getGameId() == "7thlevelsamplers") {
			container = "demo.bin";

			if (Common::File::exists(Common::Path("BESTDEMO\\demo.bin", '\\')))
				container = "BESTDEMO\\demo.bin";
		} else if (getGameId() == "bestshot") {
			bool smallVersion = Common::File::exists(Common::Path("BESTACT\\bestshot.bin", '\\'));
			bool bigVersion = Common::File::exists(Common::Path("BESTBIG\\bestshot.bin", '\\'));

			if (smallVersion && bigVersion) {
				GUI::MessageDialog dialog(_("Two versions of the game were found. Which one do you want to play?"), "Minimum", "Full");
				container = (dialog.runModal() == GUI::kMessageOK) ? "BESTACT\\bestshot.bin" : "BESTBIG\\bestshot.bin";
			} else if (smallVersion) {
				container = "BESTACT\\bestshot.bin";
			} else if (bigVersion) {
				container = "BESTBIG\\bestshot.bin";
			}
		}

		return runStartup("Take Your Best Shot", container);
	}

	if (_gameDescription->flags & ADGF_DEMO)
		addDemoDirectory("PYTHON");

	return runStartup("Python", "herald.bin");
}

bool TopgunEngine_v1_2::runStartup(const Common::String &title, const Common::String &firstContainer) {
	bool ok = initApplication(title);

	if (ok)
		ok = checkDisplayCapabilities();

	if (ok)
		ok = applyLaunchModeSetup();

	if (ok) {
		locateResourceFile(firstContainer);
		handlePaintMessage();
		loadInitialScene(Common::Path(firstContainer, '\\').getLastComponent().toString());
	} else {
		warning("TopgunEngine_v1_2::runStartup(): startup of '%s' failed", title.c_str());

		Message message;
		message.id = kMsgClose;
		dispatchMessage(message);
	}

	return ok;
}

bool TopgunEngine_v1_2::initApplication(const Common::String &title) {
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

		if (_version >= kVersionV1_2_1)
			_maxJoySticks = getPrivateProfileInt(title.c_str(), "MaxJoySticks", 2);

		_cursorMode = 1;
		utilsLibrary()->memSetNotify(1);

		if (_version >= kVersionV1_2_1)
			joystickInit();
	}

	return ok;
}

bool TopgunEngine_v1_2::registerViewClassAndCreateMainWindow() {
	_windowRect = Common::Rect(0, 0, display()->width(), display()->height());

	return loadCursorResources();
}

bool TopgunEngine_v1_2::initEngineLibraries() {
	uint16 audioVersion = TG_AUDIO_V1_2_VERSION;
	if (_version >= kVersionV1_2_3)
		audioVersion = TG_AUDIO_V1_2_3_VERSION;

	if (audioLib()->audioInitLibrary(1, audioVersion) == 0) {
		warning("TopgunEngine_v1_2::initEngineLibraries(): cannot initialize the audio library (version 0x%X)", audioVersion);
		return false;
	}

	if (!spriteLib()->spriteInitLibrary()) {
		warning("TopgunEngine_v1_2::initEngineLibraries(): cannot initialize the sprite library");
		return false;
	}

	spriteLib()->spriteSetMessageProc(true);
	spriteLib()->spriteSetMovieProc(true);
	spriteLib()->spriteSetStreamProc(true);
	spriteLib()->spriteSetServiceProc(true, 1);
	return true;
}

bool TopgunEngine_v1_2::checkDisplayCapabilities() {
	uint16 bitsPerPixel = display()->hasPalette() ? 8 : 32;
	uint16 planes = 1;
	uint16 colors = 1;

	for (uint16 bit = 0; bit < bitsPerPixel; bit++) {
		if (colors >= 0x200)
			break;

		colors <<= 1;
	}

	if (colors <= TG_HOST_V1_2_MIN_COLORS)
		colors *= planes;

	_flagOver256Colors = (colors > TG_HOST_V1_2_MIN_COLORS);

	bool ok = (colors >= TG_HOST_V1_2_MIN_COLORS);
	if (!ok)
		GUIErrorMessage("This program requires 256 colors or more to run.");

	return ok;
}

bool TopgunEngine_v1_2::applyLaunchModeSetup() {
	// The windowed, screen saver and preview launch modes (started by the Pythonizer or the screen saver module) are not supported
	notifyPythonizerWindow();
	return true;
}

void TopgunEngine_v1_2::notifyPythonizerWindow() {
	// The original asks the Pythonizer window whether it is running, so that the game can restart it when it closes: the Pythonizer is not supported
}

bool TopgunEngine_v1_2::locateResourceFile(const Common::String &name) {
	Common::Path path(name, '\\');
	bool found = Common::File::exists(path);

	if (found)
		_resourcePath = path.getParent();
	else
		GUIErrorMessage(Common::String::format("Can't open file '%s'.", name.c_str()));

	return found;
}

uint16 TopgunEngine_v1_2::mainLoop() {
	Message message;

	while (!shouldQuit()) {
		if (peekMessage(message)) {
			if (message.id == kMsgQuit)
				return message.param;

			dispatchMessage(message);
		}

		if (_appActive && !_gamePaused) {
			spriteLib()->spriteAnimate();

			if (_numScheduledTimers != 0)
				serviceScheduledMsgTimerQueue();

			if (_numNativeTimers != 0)
				serviceNativeTimerQueue();

			if (_numCollisionPairs != 0)
				serviceCollisionPairs();

			if (_numMovies != 0)
				serviceMovies();

			while (peekPostedMessage(kMsgV1_2RunScript, message))
				dispatchMessage(message);
		}

		presentScreenAndWait();
	}

	handleAppShutdown();

	return 0;
}

bool TopgunEngine_v1_2::peekPostedMessage(uint16 id, Message &message) {
	for (uint16 i = 0; i < _numMsgsPosted; i++) {
		if (_messages[i].id != id)
			continue;

		message = _messages[i];
		_numMsgsPosted--;
		memmove(&_messages[i], &_messages[i + 1], (_numMsgsPosted - i) * sizeof(Message));
		return true;
	}

	return false;
}

void TopgunEngine_v1_2::dispatchMessage(const Message &message) {
	switch (message.id) {
	case kMsgPaint:
		handlePaintMessage();
		break;

	case kMsgClose:
		if (!callMessageFilter(message.id, message.param, (uint16)(message.data & 0xFFFF), (uint16)(message.data >> 16)))
			handleAppShutdown();

		break;

	case kMsgV1_2ActivateApp:
		if (_file != 0)
			handleActivateMessage(message.param);
		break;

	case kMsgKeyDown:
		handleKeyDownMessage((Common::KeyCode)message.param, message.shift, message.ctrl);
		break;

	case kMsgV1_2_4KeyUp:
		if (_version >= kVersionV1_2_2)
			handleKeyUpMessage((Common::KeyCode)message.param);
		break;

	case kMsgV1_2Char:
		if (_textEditObjectId != 0)
			handleCharMessage(message.param);
		break;

	case kMsgV1_2_1Joystick1Move:
	case kMsgV1_2_1Joystick2Move:
	case kMsgV1_2_1Joystick1ButtonDown:
	case kMsgV1_2_1Joystick2ButtonDown:
	case kMsgV1_2_1Joystick1ButtonUp:
	case kMsgV1_2_1Joystick2ButtonUp:
		if (_version >= kVersionV1_2_1)
			handleJoystickMessage(message);
		break;

	case kMsgV1_2SysKeyDown:
		if (_version >= kVersionV1_2_1 && message.param == Common::KEYCODE_F10)
			handleKeyDownMessage((Common::KeyCode)message.param, message.shift, message.ctrl);
		else
			handleSysKeyDownAltTab(message);
		break;

	case kMsgV1_2MouseMove:
		handleMouseMoveMessage(message);
		break;

	case kMsgLButtonDown:
	case kMsgRButtonDown:
		handleMouseButtonMessage(message);
		break;

	case kMsgV1_2LButtonUp:
	case kMsgV1_2RButtonUp:
		handleMouseButtonUpMessage(message);
		break;

	case kMsgV1_2SceneEnd:
		handleSceneEndMessage();
		break;

	case kMsgV1_2GotoScene:
		if (!callMessageFilter(message.id, message.param, (uint16)(message.data & 0xFFFF), (uint16)(message.data >> 16)))
			switchToNextScene(_gotoRecord.name);

		break;

	case kMsgV1_2RunScript:
		if (message.param != 0)
			handleRunScriptMessage(message.param, (uint16)(message.data & 0xFFFF), (uint16)(message.data >> 16));
		break;

	case kMsgV1_2SoundFinished:
		if ((message.data & 0xFFFF) != 0)
			runScriptResource((uint16)(message.data & 0xFFFF));
		else if (_version >= kVersionV1_2_3_1)
			destroyResourceObjectByType(message.param, resourceLib()->resGetType(_file, operandValue(message.param)));
		else
			destroyResourceObjectByType(message.param, (_version >= kVersionV1_2_1) ? kResV1_2_1Wave : kResV1_2Wave);
		break;

	case kMsgV1_2Mute:
		audioLib()->audioMute((int16)message.param);
		break;

	case kMsgV1_2CompanionWindow:
		// The Pythonizer registers its window here to be told when the game closes: the Pythonizer is not supported
		break;

	default:
		callMessageFilter(message.id, message.param, (uint16)(message.data & 0xFFFF), (uint16)(message.data >> 16));
		break;
	}
}

void TopgunEngine_v1_2::handlePaintMessage() {
	validateScreen();

	if (_screenBox)
		fillBackground();

	spriteLib()->spritePaint(0);
}

void TopgunEngine_v1_2::fillBackground() {
	if (_backgroundColor == 0)
		display()->clearScreen();
	else if (display()->hasPalette())
		display()->fillScreen(_solidColorEntry);
	else
		display()->fillScreen(_backgroundColor);
}

void TopgunEngine_v1_2::handleAppShutdown() {
	// The Pythonizer (the desktop program the game can launch) is not told that the game is closing, since it is not supported
	_shuttingDown = true;
	_flagActivated = false;
	_appActive = false;

	if (_version >= kVersionV1_2_1)
		joystickRelease();

	if (_file != 0)
		cleanupCurrentSceneAndContainer();

	flushPostedScriptMessages();
	spriteLib()->spriteExitLibrary();
	audioLib()->audioExitLibrary();

	setCursorMode(1);
	if (!_cursorApplied)
		forceShowOrHideCursor(true);

	setCursorMode(1);

	if (_version >= kVersionV1_2_1) {
		if (_fatalCode != 0)
			showShutdownErrorBox();
	} else if (_memoryError) {
		fillBackground();
		GUIErrorMessage("Not enough memory to run program. Please\nrefer to the trouble shooting instructions.");
	}

	clearMessages();
	postQuitMessage(0);
}

void TopgunEngine_v1_2::showShutdownErrorBox() {
	fillBackground();

	if (_fatalCode == kMsgV1_2_1IoError)
		GUIErrorMessage("A file I/O error has occurred.");
	else
		GUIErrorMessage("Not enough memory to run program. Please\nrefer to the trouble shooting instructions.");
}

void TopgunEngine_v1_2::handleActivateMessage(uint16 param) {
	if (_shuttingDown)
		return;

	bool active = (param != 0);

	if (!_altTab && _file != 0 && _flagActivated != active) {
		if (_flagActivated && !active)
			audioLib()->audioActivate(0);

		_flagActivated = active;

		if (active) {
			audioLib()->audioActivate(1);

			if (_activationScript != 0)
				runScriptResource(_activationScript);

			if (_savedCursorMode != 0)
				_cursorMode = _savedCursorMode;

			_savedCursorMode = 0;
			applyCursorFromRegister();

			if (_version >= kVersionV1_2_1 && !_joystickCaptured)
				joystickInit();
		} else if (_version >= kVersionV1_2_1) {
			joystickRelease();
		}

		_appActive = (_flagActivated && _file != 0);
	}
}

void TopgunEngine_v1_2::handleSceneEndMessage() {
	bool hasSceneSprite = (_sceneSprite != 0);

	if (_sceneEndScript != 0) {
		runScriptResource(_sceneEndScript);
		spriteLib()->spriteAnimate();
		_sceneEndScript = 0;
	}

	if (hasSceneSprite)
		destroySceneMainObjects(true);
}

void TopgunEngine_v1_2::handleRunScriptMessage(uint16 script, uint16 argument1, uint16 argument2) {
	byte record[10];
	memset(record, 0, sizeof(record));

	WRITE_LE_UINT16(record + 2, script);

	if (_version >= kVersionV1_2_3) {
		WRITE_LE_UINT16(record + 6, argument1);
		if (argument1 != 0)
			record[5]++;

		WRITE_LE_UINT16(record + 8, argument2);
		if (argument2 != 0)
			record[5]++;
	} else {
		WRITE_LE_UINT16(record + 5, argument1);
		if (argument1 != 0)
			record[4]++;

		WRITE_LE_UINT16(record + 7, argument2);
		if (argument2 != 0)
			record[4]++;
	}

	o_callScript(record);
}

void TopgunEngine_v1_2::flushPostedScriptMessages() {
	for (uint16 id = kMsgV1_2SceneEnd; id <= kMsgV1_2SceneEnd + 3; id++)
		drainMessage(id);

	drainMessage(kMsgV1_2SoundFinished);
	drainMessage(kMsgV1_2MemoryError);

	if (_version >= kVersionV1_2_1)
		drainMessage(kMsgV1_2_1IoError);
}

void TopgunEngine_v1_2::drainMessage(uint16 id) {
	uint16 kept = 0;

	for (uint16 i = 0; i < _numMsgsPosted; i++) {
		if (_messages[i].id != id) {
			_messages[kept] = _messages[i];
			kept++;
		}
	}

	_numMsgsPosted = kept;
}

void TopgunEngine_v1_2::setCursorMode(int32 mode) {
	if (_cursorMode == 3 || _cursorMode == 4)
		removeMessages(kMsgLButtonDown);

	_cursorMode = mode;

	if (_cursorApplied)
		applyCursorFromRegister();
}

bool TopgunEngine_v1_2::fatalError(const Common::String &message) {
	_shuttingDown = true;
	_scriptsDisabled = true;
	_appActive = false;

	GUIErrorMessage(message);
	flushPostedScriptMessages();
	postMessage(kMsgClose, 0, 0);
	return false;
}

bool TopgunEngine_v1_2::fatalError(uint16 code, const Common::String &message) {
	// The later original marks the shutdown as already started, so the close message does nothing and the window stays frozen; here the close runs the normal shutdown
	if (_version < kVersionV1_2_3_2)
		_shuttingDown = true;

	_fatalCode = code;
	_scriptsDisabled = true;
	_appActive = false;

	GUIErrorMessage(message);
	flushPostedScriptMessages();
	postMessage(kMsgClose, 0, 0);
	return false;
}

bool TopgunEngine_v1_2::showFatalErrorCodeBox(uint16 code) {
	return fatalError(code, Common::String::format("Internal program error %d [%d].  Close all programs and turn off your computer.  Then restart your computer and try again.", code, _currentScriptId));
}

} // End of namespace Topgun
