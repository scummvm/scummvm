/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 *
 */

#include "common/events.h"
#include "common/keyboard.h"
#include "common/file.h"
#include "common/savefile.h"
#include "common/config-manager.h"

#include "base/plugins.h"
#include "base/version.h"

#include "graphics/paletteman.h"
#include "graphics/scaler.h"
#include "graphics/surface.h"
#include "graphics/thumbnail.h"

#include "audio/mixer.h"

#include "comet/comet.h"
#include "comet/comet_gui.h"
#include "comet/actor.h"
#include "comet/animationmgr.h"
#include "comet/dialog.h"
#include "comet/input.h"
#include "comet/scene.h"
#include "comet/screen.h"
#include "comet/script.h"
#include "comet/talktext.h"

namespace Comet {

const uint SAVEGAME_VERSION = 4;     // < 1000 is dev version until in official SVN
const uint SAVEGAME_VERSION_MIN = 3; // Minimum supported savegame version

CometEngine::kReadSaveHeaderError CometEngine::readSaveHeader(Common::SeekableReadStream *in, bool loadThumbnail, SaveHeader &header) {
	header.version = in->readUint32LE();
	if (header.version > SAVEGAME_VERSION || header.version < SAVEGAME_VERSION_MIN)
		return kRSHEInvalidVersion;

	byte descriptionLen = in->readByte();
	header.description = "";
	while (descriptionLen--)
		header.description += (char)in->readByte();

	if (loadThumbnail) {
		if (!Graphics::loadThumbnail(*in, header.thumbnail))
			return kRSHEIoError;
	} else {
		Graphics::skipThumbnail(*in);
		header.thumbnail = nullptr;
	}

	// Not used yet, reserved for future usage
	header.gameID = in->readByte();
	header.flags = in->readUint32LE();

	return ((in->eos() || in->err()) ? kRSHEIoError : kRSHENoError);
}

void CometEngine::syncAsPoint(Common::Serializer &s, Common::Point &point) {
	s.syncAsUint16LE(point.x);
	s.syncAsUint16LE(point.y);
}

void CometEngine::syncAsRect(Common::Serializer &s, Common::Rect &rect) {
	s.syncAsUint16LE(rect.left);
	s.syncAsUint16LE(rect.top);
	s.syncAsUint16LE(rect.right);
	s.syncAsUint16LE(rect.bottom);
}

void CometEngine::syncScriptVars(Common::Serializer &s) {
	for (uint i = 0; i < ARRAYSIZE(_scriptVars); ++i)
		s.syncAsUint16LE(_scriptVars[i]);
}

void CometEngine::syncModuleSceneInfo(Common::Serializer &s) {
	s.syncAsUint16LE(_moduleNumber);
	s.syncAsUint16LE(_currentModuleNumber);
	s.syncAsUint16LE(_prevModuleNumber);
	s.syncAsUint16LE(_sceneNumber);
	s.syncAsUint16LE(_currentSceneNumber);
	s.syncAsUint16LE(_prevSceneNumber);
}

void CometEngine::syncPaletteInfo(Common::Serializer &s) {
	s.syncAsByte(_paletteBrightness);
	s.syncAsByte(_paletteRedness);
}

void CometEngine::sync(Common::Serializer &s) {
	s.syncAsUint32LE(_gameLoopCounter);
	s.syncAsUint16LE(_backgroundFileIndex);
	syncModuleSceneInfo(s);
	_actors->sync(s);
	_animationMan->sync(s);
	_input->sync(s);
	_scene->sync(s);
	_talkText->sync(s);
	_script->syncScripts(s);
	syncPaletteInfo(s);
	_screen->syncZoom(s);
	_inventory.sync(s);
	syncScriptVars(s);

	// older saves lack these, loading one keeps the current values
	int16 selectedItem = _inventory.getSelectedItem();
	byte talkieMode = _talkText->getTalkieMode();
	s.syncAsSint16LE(selectedItem, 4);
	s.syncAsByte(talkieMode, 4);
	if (s.isLoading()) {
		_inventory.selectItem(selectedItem);
		if (!isFloppy())
			_talkText->setTalkieMode(talkieMode);
	}
}

void CometEngine::saveGameThumbnail(Common::WriteStream &out) {
	const byte *gameScreen = _gui->getGameScreen();
	if (gameScreen) {
		byte palette[768];
		_system->getPaletteManager()->grabPalette(palette, 0, 256);
		Graphics::Surface thumbnail;
		if (::createThumbnail(&thumbnail, gameScreen, 320, 200, palette)) {
			Graphics::saveThumbnail(out, thumbnail);
			thumbnail.free();
			return;
		}
	}
	Graphics::saveThumbnail(out);
}

bool CometEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	// Loading replaces the scripts and resources, so loading must occur at a quiet point similar to saving.
	return _inGameMenuDialog || canSaveGameStateCurrently(msg);
}

bool CometEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	if (!_isSaveAllowed || _dialog->isRunning())
		return false;

	// The choice menu is not part of a save, so no script may be waiting for one.
	// This also covers the tick between making the choice and the script going on.
	for (int i = 0; i < _script->_scriptCount; i++) {
		const uint16 status = _script->_scripts[i]->status;
		if ((status & kScriptDialogRunning) && !(status & kScriptPaused))
			return false;
	}

	// The game's menu already passed its own gate before it got here
	return _inGameMenuDialog || (!_saveBlocked && isKeyInputEnabled());
}

bool CometEngine::savegame(const char *filename, const char *description) {

	Common::OutSaveFile *out;
	if (!(out = g_system->getSavefileManager()->openForSaving(filename))) {
		warning("Can't create file '%s', game not saved", filename);
		return false;
	}

	out->writeUint32LE(SAVEGAME_VERSION);

	byte descriptionLen = strlen(description);
	out->writeByte(descriptionLen);
	out->write(description, descriptionLen);

	saveGameThumbnail(*out);

	// Not used yet, reserved for future usage
	out->writeByte(0); // gameID
	// The language the game was saved in, as its index + 1 (the original's save carries it too); 0 in older saves
	out->writeUint32LE(GuiOptionsMenu::languageIndexOf(getLanguage()) + 1); // flags

	Common::Serializer s(0, out);
	s.setVersion(SAVEGAME_VERSION);
	sync(s);

	out->finalize();
	const bool written = !out->err();
	delete out;
	if (!written)
		warning("Error writing '%s', game not saved", filename);
	return written;
}

bool CometEngine::loadgame(const char *filename) {

	Common::InSaveFile *in;
	if (!(in = g_system->getSavefileManager()->openForLoading(filename))) {
		warning("Can't open file '%s', game not loaded", filename);
		return false;
	}

	SaveHeader header;

	kReadSaveHeaderError errorCode = readSaveHeader(in, false, header);

	if (errorCode != kRSHENoError) {
		warning("Error loading savegame '%s'", filename);
		delete in;
		return false;
	}

	_animationMan->purgeAnimationSlots();

	// close a choice menu or speech of the game being left
	_talkText->resetTextValues();
	_talkText->stopVoice();
	_screen->resetZoom();

	Common::Serializer s(in, 0);
	s.setVersion(header.version);
	sync(s);

	// A cut-off file still goes on to finishLoadedState(): the old state is already gone
	const bool complete = !in->err() && !in->eos();
	if (!complete)
		warning("Error reading savegame '%s'", filename);
	delete in;

	// the language the game was saved in, if this install has its text file
	if (!isFloppy() && header.flags >= 1 && header.flags <= 5 && GuiOptionsMenu::languageOfIndex(header.flags - 1) != getLanguage()) {
		bool available[5];
		GuiOptionsMenu::languagesAvailable(available);
		if (available[header.flags - 1])
			setLanguage(GuiOptionsMenu::languageOfIndex(header.flags - 1));
		else
			warning("The saved game's language has no text file here, keeping the current language");
	}

	finishLoadedState();

	return complete;
}

// Everything needed after loading a loaded state, basically restoring the scene, scripts, background, sprites and palette
void CometEngine::finishLoadedState() {
	// Restore the original game palette if it was modified
	if (_paletteStatus != 0) {
		memcpy(_gamePalette, _backupPalette, 768);
		_paletteStatus = 0;
	}

	setModuleAndScene(_currentModuleNumber, _currentSceneNumber);
	loadAndRunScript(true);
	initSceneBackground(true);
	_animationMan->restoreAnimationSlots();
	if (_paletteRedness != 0)
		_screen->buildRedPalette(_gamePalette, _screenPalette, _paletteRedness);
	else
		_screen->buildPalette(_gamePalette, _screenPalette, _paletteBrightness);
	_screen->setFullPalette(_screenPalette);
}

// Reads INIT.SAV of the original game, the state a new game starts from.
bool CometEngine::importOriginalSave(Common::SeekableReadStream &in) {
	byte st[3902] = {};
	byte settings[30] = {};	// the settings saved next to the name and the state
	uint stateSize;
	if (in.size() == 3966) {
		byte head[4];
		in.read(head, 4);
		if (memcmp(head, "NED\0", 4) != 0)
			return false;
		in.skip(30);
		in.read(settings, 30);
		stateSize = 3902;
	} else if (in.size() == 3960) {
		in.skip(30);
		in.read(settings, 30);
		stateSize = 3900;
	} else {
		return false;
	}
	if (in.read(st, stateSize) != stateSize)
		return false;
	for (uint i = 0; i < stateSize; i++)
		st[i] ^= (byte)(5 * (i + 1));
	// the scene tables of the engine and the state of every other subsystem start from nothing, as in a state saved at the very beginning
	_animationMan->purgeAnimationSlots();
	_talkText->deactivate();
	#define W(off) ((int16)READ_LE_UINT16(st + (off)))
	_prevModuleNumber = W(0x02);
	_currentModuleNumber = W(0x04);
	_moduleNumber = W(0x06);
	_prevSceneNumber = W(0x08);
	_currentSceneNumber = W(0x0A);
	_sceneNumber = W(0x0C);
	_backgroundFileIndex = W(0x26);
	_paletteBrightness = st[0x18];
	_paletteRedness = st[0x3E];
	_inventory.selectItem((int16)READ_LE_UINT16(settings + 2));
	// The death scene leaves the controls blocked, and the CD's new game does not
	// release them. The floppy needs no such step: its opening scene does that.
	if (!isFloppy()) {
		_input->setBlockedInput(st[0x3A]);
		_talkText->setTalkieMode(settings[12]);
	}
	// actors: 11 records of 0x34 bytes at 0x66
	for (uint i = 0; i < kActorsCount; i++) {
		const byte *a = st + 0x66 + i * 0x34;
		Actor *actor = _actors->getActor(i);
		actor->_x = (int16)READ_LE_UINT16(a + 0x00);
		actor->_y = (int16)READ_LE_UINT16(a + 0x02);
		actor->_directionAdd = (int16)READ_LE_UINT16(a + 0x04);
		actor->_status = (int16)READ_LE_UINT16(a + 0x06);
		actor->_direction = (int16)READ_LE_UINT16(a + 0x08);
		actor->_flag2 = a[0x0A];
		actor->_animationSlot = a[0x0B] == 0xFF ? -1 : a[0x0B];
		actor->_animIndex = (int16)READ_LE_UINT16(a + 0x0C);
		actor->_animFrameIndex = (int16)READ_LE_UINT16(a + 0x0E);
		actor->_interpolationStep = (int16)READ_LE_UINT16(a + 0x10);
		actor->_animFrameCount = (int16)READ_LE_UINT16(a + 0x12);
		actor->_animPlayFrameIndex = a[0x14] == 0xFF ? -1 : a[0x14];
		actor->_deltaX = a[0x15];
		actor->_deltaY = a[0x16];
		actor->_collisionType = a[0x17];
		actor->_collisionIndex = a[0x18];
		actor->_value6 = a[0x19];
		actor->_life = (int16)READ_LE_UINT16(a + 0x1A);
		actor->_textColor = a[0x1C];
		actor->_value7 = a[0x1D];
		actor->_textX = (int16)READ_LE_UINT16(a + 0x1E);
		actor->_textY = (int16)READ_LE_UINT16(a + 0x20);
		actor->_walkStatus = READ_LE_UINT16(a + 0x22);
		actor->_walkDestX = (int16)READ_LE_UINT16(a + 0x24);
		actor->_walkDestY = (int16)READ_LE_UINT16(a + 0x26);
		actor->_savedWalkDestX = (int16)READ_LE_UINT16(a + 0x28);
		actor->_savedWalkDestY = (int16)READ_LE_UINT16(a + 0x2A);
		actor->_clipX1 = (int16)READ_LE_UINT16(a + 0x2C);
		actor->_clipX2 = (int16)READ_LE_UINT16(a + 0x2E);
		actor->_clipY1 = a[0x30];
		actor->_clipY2 = a[0x31];
		actor->_visible = a[0x32] != 0;
	}
	// animation slots: 20 records of 6 bytes at 0x498 (kind, number, far pointer; an empty pointer is a free slot)
	for (uint i = 0; i < kAnimationSlotCount; i++) {
		const byte *r = st + 0x498 + i * 6;
		AnimationSlot *slot = _animationMan->getAnimationSlot(i);
		bool used = READ_LE_UINT32(r + 2) != 0;
		slot->animationType = used ? r[0] : -1;
		slot->fileIndex = used ? r[1] : -1;
		slot->anim = 0;
	}
	// scripts: count at 0x14, 22-byte records at 0x322 (start and instruction pointer as offsets inside the scene's script record)
	_script->_scriptCount = W(0x14);
	for (int i = 0; i < _script->_scriptCount && i < kMaxScriptCount; i++) {
		const byte *r = st + 0x322 + i * 0x16;
		Script *script = _script->_scripts[i];
		script->ip = READ_LE_UINT16(r + 4) - READ_LE_UINT16(r + 0);
		script->actorIndex = r[8];
		script->status = r[9];
		script->scriptNumber = (int16)READ_LE_UINT16(r + 0x0A);
		script->loopCounter = (int16)READ_LE_UINT16(r + 0x0C);
		script->zoneX1 = (int16)READ_LE_UINT16(r + 0x0E);
		script->zoneY1 = (int16)READ_LE_UINT16(r + 0x10);
		script->zoneX2 = (int16)READ_LE_UINT16(r + 0x12);
		script->zoneY2 = (int16)READ_LE_UINT16(r + 0x14);
	}
	_scene->loadOriginalTables(st + 0x2A2, W(0x0E), st + 0x756, st[0x754], st + 0x5B0);
	for (int i = 0; i < 256; i++) {
		_inventory.setStatus(i, W(0xB3C + i * 2));
		_scriptVars[i] = W(0xD3C + i * 2);
	}
	#undef W
	return true;
}

// The new game's state: the original loads INIT.SAV from the game folder (both versions ship one)
void CometEngine::restartGame() {
	Common::File initSav;
	if (!initSav.open("INIT.SAV") || !importOriginalSave(initSav)) {
		warning("INIT.SAV is missing or not a save of the original game, the game is not restarted");
		return;
	}
	initSav.close();
	_screen->resetZoom();
	_screen->clear();
	_screen->update();
	finishLoadedState();
}

Common::Error CometEngine::loadGameState(int slot) {
	const char *fileName = getSavegameFilename(slot);
	return loadgame(fileName) ? Common::kNoError : Common::kReadingFailed;
}

Common::Error CometEngine::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	const char *fileName = getSavegameFilename(slot);
	return savegame(fileName, description.c_str()) ? Common::kNoError : Common::kWritingFailed;
}

const char *CometEngine::getSavegameFilename(int num) {
	static Common::String filename;
	filename = getSavegameFilename(_targetName, num);
	return filename.c_str();
}

Common::String CometEngine::getSavegameFilename(const Common::String &target, int num) {
	assert(num >= 0 && num <= 999);

	Common::String extension;
	extension = Common::String::format("%03d", num);

	return target + "." + extension;
}

} // End of namespace Comet
