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

#include "engines/metaengine.h"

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

const uint SAVEGAME_VERSION = 5;     // < 1000 is dev version until in official SVN
const uint SAVEGAME_VERSION_MIN = 3; // Minimum supported savegame version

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

void CometEngine::createSaveThumbnail(Graphics::Surface &thumb) {
	const byte *gameScreen = _gui->getGameScreen();
	if (gameScreen) {
		byte palette[768];
		_system->getPaletteManager()->grabPalette(palette, 0, 256);
		if (::createThumbnail(&thumb, gameScreen, 320, 200, palette))
			return;
	}
	::createThumbnailFromScreen(&thumb);
}

bool CometEngine::canLoadGameStateCurrently(Common::U32String *msg) {
	// The demo's save and load routines are empty
	if (isDemo())
		return false;

	// Loading replaces the scripts and resources, so loading must occur at a quiet point similar to saving.
	return _inGameMenuDialog || canSaveGameStateCurrently(msg);
}

bool CometEngine::canSaveGameStateCurrently(Common::U32String *msg) {
	if (isDemo())
		return false;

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

Common::Error CometEngine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	stream->writeUint32LE(SAVEGAME_VERSION);
	// The language the game was saved in, as its index + 1
	stream->writeUint32LE(GuiOptionsMenu::languageIndexOf(getLanguage()) + 1);

	Common::Serializer s(0, stream);
	s.setVersion(SAVEGAME_VERSION);
	sync(s);

	return stream->err() ? Common::kWritingFailed : Common::kNoError;
}

Common::Error CometEngine::loadGameStream(Common::SeekableReadStream *stream) {
	const uint32 version = stream->readUint32LE();
	const uint32 language = stream->readUint32LE();
	if (stream->err() || stream->eos() || version < SAVEGAME_VERSION_MIN || version > SAVEGAME_VERSION)
		return Common::kReadingFailed;

	_animationMan->purgeAnimationSlots();

	// close a choice menu or speech of the game being left
	_talkText->resetTextValues();
	_talkText->stopVoice();
	_screen->resetZoom();

	Common::Serializer s(stream, 0);
	s.setVersion(version);
	sync(s);

	const bool complete = !stream->err() && !stream->eos();

	// the language the game was saved in, if this install has its text file
	if (!isFloppy() && language >= 1 && language <= 5 && GuiOptionsMenu::languageOfIndex(language - 1) != getLanguage()) {
		bool available[5];
		GuiOptionsMenu::languagesAvailable(this, available);
		if (available[language - 1])
			setLanguage(GuiOptionsMenu::languageOfIndex(language - 1));
		else
			warning("The saved game's language has no text file here, keeping the current language");
	}

	finishLoadedState();

	return complete ? Common::kNoError : Common::kReadingFailed;
}

bool CometEngine::savegame(const char *filename, const char *description, bool isAutosave) {

	Common::OutSaveFile *out;
	if (!(out = g_system->getSavefileManager()->openForSaving(filename))) {
		warning("Can't create file '%s', game not saved", filename);
		return false;
	}

	bool written = saveGameStream(out, isAutosave).getCode() == Common::kNoError;
	if (written) {
		// This finalizes the file
		getMetaEngine()->appendExtendedSave(out, getTotalPlayTime(), description, isAutosave);
		written = !out->err();
	}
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

	// The header is at the end, so a cut-off file is rejected before the running game is touched
	ExtendedSavegameHeader header;
	bool loaded = MetaEngine::readSavegameHeader(in, &header);
	if (loaded) {
		in->seek(0);
		loaded = loadGameStream(in).getCode() == Common::kNoError;
	}
	delete in;

	if (loaded)
		setTotalPlayTime(header.playtime);
	else
		warning("Error loading savegame '%s'", filename);
	return loaded;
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
	_script->_scriptCount = CLIP<int>(W(0x14), 0, kMaxScriptCount);
	for (int i = 0; i < _script->_scriptCount; i++) {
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
	// the exit table has room for 16 rows
	_scene->loadOriginalTables(st + 0x2A2, CLIP<int>(W(0x0E), 0, 16), st + 0x756, st[0x754], st + 0x5B0);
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
	return savegame(fileName, description.c_str(), isAutosave) ? Common::kNoError : Common::kWritingFailed;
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
