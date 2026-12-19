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
#include "common/file.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/adv/barmalei2000/menu.h"
#include "ngi/adv/barmalei2000/savegame.h"
#include "ngi/adv/barmalei2000/scene2937.h"
#include "ngi/adv/barmalei2000/scene2950.h"
#include "ngi/adv/barmalei2000/scene3229.h"
#include "ngi/adv/barmalei2000/scene3331.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kStatusScene = 2322,
	kCursorPicture = 2353,
	kThumbnailCount = 29,
	kCellWidth = 158,
	kCellHeight = 123,
	kCellFrameWidth = 150,
	kCellFrameHeight = 99
};

// unk_4CD1C0: the pictures of the scene 2322 that show a stage
const uint16 kThumbnailIds[kThumbnailCount] = {
	2333, 2334, 2335, 2336, 2337, 2338, 2339, 2340, 2341, 2342, 2343, 2344, 2345, 2346, 2347,
	2348, 2349, 2350, 2351, 2352, 4484, 4485, 4486, 4487, 4488, 4489, 4490, 4491, 4492
};

// word_4E0748: the picture of the stage (0 for a stage that has none)
const uint16 kStagePictures[Game::kStages] = {
	2333, 2334, 2336, 2337, 2338, 2335, 2339, 2340, 2341, 2342,
	0, 4484, 2343, 2344, 2346, 2348, 2345, 2347, 2350, 2351,
	2352, 2349, 4485, 4486, 4489, 4487, 4488, 0, 4490, 4491
};

// the dwords of the saved variables are those of the file, read and written in one order
class Archive {
public:
	Archive(Common::SeekableReadStream *in, Common::WriteStream *out) : _in(in), _out(out) {}

	bool failed() const { return _failed; }

	void dword(int &value) {
		if (_out) {
			_out->writeSint32LE(value);
		} else if (!_failed) {
			const int read = _in->readSint32LE();

			if (_in->err() || _in->eos())
				_failed = true;
			else
				value = read;
		}
	}

	void dword(bool &value) {
		int number = value ? 1 : 0;

		dword(number);

		if (_in && !_failed)
			value = number != 0;
	}

	void word(uint16 &value) {
		if (_out) {
			_out->writeUint16LE(value);
		} else if (!_failed) {
			const uint16 read = _in->readUint16LE();

			if (_in->err() || _in->eos())
				_failed = true;
			else
				value = read;
		}
	}

	// a saved variable that a stage owns, or that the slot keeps
	void slot(uint32 address) {
		int value = savedSlots().get(address);

		dword(value);

		if (_in && !_failed)
			savedSlots().set(address, value);
	}

private:
	Common::SeekableReadStream *_in;
	Common::WriteStream *_out;
	bool _failed = false;
};

// the order of the file: Game_saveVariables (456FF0) writes it, Game_loadVariables (457530)
// reads it
void transfer(Game &game, Archive &file) {
	StageVars &vars = stageVars();

	file.dword(game._stage);
	file.dword(game._exitCode);

	// dword_4F0D80: where the key fell, dword_4F0D78: where the parrot stands
	file.dword(vars._keyX);
	file.dword(vars._keyY);
	file.dword(vars._parrotX);
	file.dword(vars._parrotY);

	file.dword(game._parrotPresent);
	file.dword(game._progressFlags);
	file.slot(0x4F0DB0);
	file.slot(0x4F0DB4);
	file.dword(vars._houseVariant);
	file.dword(vars._bucketSeen);
	file.dword(vars._leftToWays1);
	file.dword(vars._axeState);
	file.dword(vars._knifeState);
	file.word(vars._giftLine);
	file.dword(vars._wellRopeUsed);
	file.dword(vars._flowerState);
	file.dword(vars._boyBusy);
	file.dword(vars._dogChained);
	file.dword(vars._elefReleased);
	file.dword(vars._itemPictureDropped);
	file.dword(vars._flowerPictureDropped);
	file.dword(vars._robberOut);
	file.slot(0x4F0DD8);
	file.dword(vars._dogReleased);
	file.dword(vars._parrotMiddleSet);
	file.slot(0x4F0DF4);

	// dword_4F0D88 to dword_4F0D9C: three points
	for (int i = 0; i < 6; i++)
		file.slot(0x4F0D88 + 4 * i);

	file.slot(0x4F0DE0);
	file.dword(vars._helperHint);

	for (int i = 0; i < SavedSlots::kBlockCount; i++)
		file.slot(SavedSlots::kBlockFirst + 4 * i);
}

// CFile::Open for reading: the save folder, else the folder of the game
Common::SeekableReadStream *openSaved(const Common::String &fileName, const Common::String &gameFileName) {
	Common::SeekableReadStream *stream = g_system->getSavefileManager()->openForLoading(fileName);

	// an empty saved file is none (a recorded run answers so for a file that it does not hold)
	if (stream && stream->size())
		return stream;

	delete stream;

	Common::File *file = new Common::File();

	if (file->open(Common::Path(gameFileName)))
		return file;

	delete file;

	return nullptr;
}

// the first dword of a saved game: its stage
bool savedStage(int slot, int &stage) {
	Common::ScopedPtr<Common::SeekableReadStream> inventory(openSaved(slotFileName(slot, false), slotGameFileName(slot, false)));

	if (!inventory)
		return false;

	Common::ScopedPtr<Common::SeekableReadStream> variables(openSaved(slotFileName(slot, true), slotGameFileName(slot, true)));

	if (!variables)
		return false;

	stage = variables->readSint32LE();

	// crash guard: the original reads the file without a test
	return !variables->err() && !variables->eos();
}

} // End of anonymous namespace

SavedSlots::SavedSlots() {
	// the slots of the file that no member of the game or of the stage variables has
	static const uint32 kAddresses[] = {
		0x4F0DB0, 0x4F0DB4, 0x4F0DD8, 0x4F0DE0, 0x4F0DF4,
		0x4F0D88, 0x4F0D8C, 0x4F0D90, 0x4F0D94, 0x4F0D98, 0x4F0D9C
	};

	for (uint i = 0; i < ARRAYSIZE(kAddresses); i++) {
		Slot slot;

		slot._address = kAddresses[i];
		// staticInit_clearPoint (456F90) and staticInit_savedPoints (456F50)
		slot._own = kAddresses[i] >= 0x4F0D88 && kAddresses[i] <= 0x4F0D9C ? -1000 : 0;
		_slots.push_back(slot);
	}

	for (int i = 0; i < kBlockCount; i++) {
		Slot slot;

		slot._address = kBlockFirst + 4 * i;
		_slots.push_back(slot);
	}

	// the stage variables of the game that sit in the block
	StageVars &vars = stageVars();

	bind(0x4F0DF8, vars._jungleLeft);
	bind(0x4F0DFC, vars._cutsceneSeen);
	bind(0x4F0E18, vars._bridgeEntered);
	bind(0x4F0E38, vars._wayVisited);
	bind(0x4F0E40, vars._firstWalkDone);
	bind(0x4F0E4C, vars._flowerTriggered);
	bind(0x4F0E50, vars._helperHintShown);
	bind(0x4F0E68, vars._rightMusicFlag);

	// the stages that show their variables
	bind(0x4F0E1C, waysState()._robberFirst);
	bind(0x4F0E20, waysState()._robberSecond);
	bind(0x4F0E30, waysState()._monkeyShown);
	bind(0x4F0E34, waysState()._elefShown);
	bind(0x4F0E3C, bridgeState()._introDone);
	bind(0x4F0E44, monkeyState()._progress);
	bind(0x4F0E48, elephantState()._progress);
}

SavedSlots::Slot *SavedSlots::find(uint32 address) {
	for (uint i = 0; i < _slots.size(); i++) {
		if (_slots[i]._address == address)
			return &_slots[i];
	}

	return nullptr;
}

const SavedSlots::Slot *SavedSlots::find(uint32 address) const {
	for (uint i = 0; i < _slots.size(); i++) {
		if (_slots[i]._address == address)
			return &_slots[i];
	}

	return nullptr;
}

void SavedSlots::bind(uint32 address, int &value) {
	Slot *slot = find(address);

	if (!slot) {
		warning("SavedSlots: no slot at %X", address);

		return;
	}

	slot->_int = &value;
	slot->_bool = nullptr;
}

void SavedSlots::bind(uint32 address, bool &value) {
	Slot *slot = find(address);

	if (!slot) {
		warning("SavedSlots: no slot at %X", address);

		return;
	}

	slot->_bool = &value;
	slot->_int = nullptr;
}

int SavedSlots::get(uint32 address) const {
	const Slot *slot = find(address);

	if (!slot)
		return 0;

	if (slot->_int)
		return *slot->_int;

	if (slot->_bool)
		return *slot->_bool ? 1 : 0;

	return slot->_own;
}

void SavedSlots::set(uint32 address, int value) {
	Slot *slot = find(address);

	if (!slot)
		return;

	if (slot->_int)
		*slot->_int = value;
	else if (slot->_bool)
		*slot->_bool = value != 0;
	else
		slot->_own = value;
}

bool SavedSlots::isBound(uint32 address) const {
	const Slot *slot = find(address);

	return slot && (slot->_int || slot->_bool);
}

SavedSlots &savedSlots() {
	static SavedSlots s_slots;

	return s_slots;
}

Common::String slotFileName(int slot, bool variables) {
	return Common::String::format("%s.s%d.%s", ConfMan.getActiveDomainName().c_str(), slot, variables ? "var" : "inv");
}

Common::String slotGameFileName(int slot, bool variables) {
	return Common::String::format("s%d.%s", slot, variables ? "var" : "inv");
}

// Game_saveVariables (456FF0)
void saveVariables(Game &game, const Common::String &fileName) {
	Common::ScopedPtr<Common::OutSaveFile> out(g_system->getSavefileManager()->openForSaving(fileName, false));

	if (!out)
		return;

	Archive file(nullptr, out.get());

	transfer(game, file);
}

// Game_loadVariables (457530)
void loadVariables(Game &game, const Common::String &fileName, const Common::String &gameFileName) {
	Common::ScopedPtr<Common::SeekableReadStream> in(openSaved(fileName, gameFileName.empty() ? fileName : gameFileName));

	if (!in)
		return;

	Archive file(in.get(), nullptr);

	transfer(game, file);
}

// SaveSlot_write (40E270)
void writeSlot(Game &game, int slot) {
	game._statusBar->_inventory->save(slotFileName(slot, false));
	saveVariables(game, slotFileName(slot, true));
}

// SaveSlot_load (40C500)
void loadSlot(Game &game, int slot) {
	game._statusBar->_inventory->load(slotFileName(slot, false), slotGameFileName(slot, false));

	const int old = game._stage;

	loadVariables(game, slotFileName(slot, true), slotGameFileName(slot, true));

	const int next = game._stage;

	game._stage = old;
	game.advance(next);
}

// SaveSlot_hitTest (40DC90)
int slotAt(int x, int y) {
	const int dx = x - 8;
	const int dy = y - 10;

	if (dx % kCellWidth < kCellFrameWidth && dy % kCellHeight < kCellFrameHeight)
		return dx / kCellWidth + 5 * (dy / kCellHeight);

	return -1;
}

bool slotExists(int slot) {
	int stage;

	return savedStage(slot, stage);
}

// LevelPick_hitTest (40DE50): the walk starts at the second picture, the first is the background
PictureObject *thumbnailAt(Scene *scene, int x, int y) {
	for (uint i = 1; i < scene->_pictureObjects.size(); i++) {
		PictureObject *picture = scene->_pictureObjects[i];

		if (picture->_id == kCursorPicture)
			continue;

		const Common::Point size = picture->_picture->getDimensions();
		const int left = static_cast<int>(picture->_x);
		const int top = static_cast<int>(picture->_y);

		if (x >= left + 3 && x <= left + size.x - 3 && y >= top + 3 && y <= top + size.y - 3)
			return picture;
	}

	return nullptr;
}

// SaveSlot_showThumbnails (40DF20)
void showThumbnails(Game &game) {
	Scene *scene = game.sceneById(kStatusScene);

	// crash guard: the original takes the scene without a test
	if (!scene)
		return;

	for (int i = 0; i < kThumbnailCount; i++) {
		PictureObject *picture = scene->pictureById(kThumbnailIds[i], 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);
	}

	for (int slot = 0; slot < InterfaceMenu::kSlots; slot++) {
		int stage;

		if (!savedStage(slot, stage))
			continue;

		PictureObject *source = nullptr;

		// crash guard: the original takes the table of the stages without a test
		if (stage >= 0 && stage < Game::kStages)
			source = scene->pictureById(kStagePictures[stage], 0);

		if (!source)
			continue;

		PictureObject *copy = new PictureObject(source);

		scene->addPicture(copy);
		copy->setPos(kCellWidth * (slot % 5) + 8, kCellHeight * (slot / 5) + 10);
	}
}

// SaveSlot_removeThumbnails (40E200)
void removeThumbnails(Game &game) {
	Scene *scene = game.sceneById(kStatusScene);

	// crash guard: the original takes the scene without a test
	if (scene) {
		for (int copy = 1; copy < 21; copy++) {
			for (int i = 0; i < kThumbnailCount; i++) {
				PictureObject *picture = scene->pictureById(kThumbnailIds[i], copy);

				if (picture) {
					scene->removePicture(picture);
					delete picture;
				}
			}
		}
	}

	game._hintCountdown = 0;
}

// SaveSlot_moveCursor (40DD10)
void moveSlotCursor(Game &game, PictureObject *picture, bool anySlot, int x, int y) {
	Scene *scene = game.sceneById(kStatusScene);
	PictureObject *cursor = scene ? scene->pictureById(kCursorPicture, 0) : nullptr;

	// crash guard: the original takes the picture without a test
	if (!cursor)
		return;

	if (picture) {
		cursor->setPos(static_cast<int>(picture->_x) - 4, static_cast<int>(picture->_y) - 4);

		return;
	}

	const int slot = slotAt(x, y);

	if (anySlot && slot > -1)
		cursor->setPos(kCellWidth * (slot % 5) + 4, kCellHeight * (slot / 5) + 6);
	else
		cursor->setPos(-1000, -1000);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
