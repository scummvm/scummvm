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

#include "common/memstream.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "engines/metaengine.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

namespace {

// the names of the dump have 20 bytes, the music name 12
void writeName(Common::WriteStream &out, const Common::String &name, int size) {
	Common::Array<byte> buffer(size);

	memcpy(buffer.data(), name.c_str(), MIN<uint>(name.size(), size - 1));
	out.write(buffer.data(), size);
}

Common::String readName(Common::ReadStream &in, int size) {
	Common::Array<byte> buffer(size + 1);

	in.read(buffer.data(), size);
	buffer[size] = 0;

	return Common::String(reinterpret_cast<const char *>(buffer.data()));
}

void writeInt(Common::WriteStream &out, int value) {
	out.writeSint32LE(value);
}

int readInt(Common::ReadStream &in) {
	return in.readSint32LE();
}

} // End of anonymous namespace

// Game_save (41FBA0): the state as a stream of int32 and blocks, in the order of the original
void Game::saveState(Common::WriteStream &out) {
	setWaitCursor();
	writeInt(out, _sceneIndex);
	writeInt(out, _currentChar);

	for (uint i = 0; i < _scenes.size(); i++) {
		const Scene &place = _scenes[i];

		writeInt(out, place._scrollX);
		writeInt(out, place._scrollY);

		for (uint j = 0; j < place._soundVars.size(); j++) {
			writeName(out, place._soundVars[j]._wave, 20);
			writeInt(out, place._soundVars[j]._param);
		}

		for (uint k = 0; k < place._textVars.size(); k++) {
			writeName(out, place._textVars[k]._text, 1024);
		}

		for (int m = 0; m < place._gridRows * place._gridColumns; m++) {
			writeInt(out, place._grid[m]._closed);

			for (int d = 0; d < 10; d++)
				writeInt(out, place._grid[m]._dir[d]);
		}

		writeInt(out, place._objects.size());

		for (uint n = 0; n < place._objects.size(); n++) {
			const Object &thing = place._objects[n];

			writeName(out, thing._name, 20);
			writeInt(out, thing._x);
			writeInt(out, thing._y);
			writeInt(out, thing._z);
			writeInt(out, thing._active);
		}
	}

	for (uint i = 0; i < _characters.size(); i++) {
		const Character &person = _characters[i];

		writeInt(out, person._scriptActive);
		writeInt(out, person._fonCount);

		for (int j = 0; j < person._fonCount; j++)
			writeName(out, person._fonScripts[j]._name, 20);

		writeInt(out, person._currentFon);
		writeInt(out, person._idleTime);
		writeInt(out, person._idleShown);
		writeInt(out, person._okClip);
		writeInt(out, person._x);
		writeInt(out, person._y);
		writeInt(out, person._z);
		writeInt(out, person._visible);

		for (int j = 0; j < 100; j++)
			writeInt(out, j < static_cast<int>(person._items.size()) ? person._items[j] : 0);

		writeInt(out, person._items.size());
		writeInt(out, person._hidden);
	}

	for (uint i = 0; i < _intVars.size(); i++)
		writeInt(out, _intVars[i]._value);

	writeInt(out, _currentChar);
	writeInt(out, _mouseOn);
	writeInt(out, _mapEnabled ? 1 : 0);
	writeName(out, _musicName, 12);
}

// Game_load (420600): the scenes, characters, variables and music come back from the stream
bool Game::loadState(Common::ReadStream &in) {
	setWaitCursor();
	scene().stop(*this);

	_sceneIndex = readInt(in);
	_currentChar = readInt(in);

	// auto-accepted crash guard: the numbers of a file that is not a save are not tested
	if (_sceneIndex < 0 || _sceneIndex >= static_cast<int>(_scenes.size()) || _currentChar < 0 ||
			_currentChar >= static_cast<int>(_characters.size())) {
		warning("Game::loadState: not a state of this game");
		_sceneIndex = MAX(0, MIN<int>(_sceneIndex, _scenes.size() - 1));
		_currentChar = 0;

		return false;
	}

	scene().start(*this, scene()._name);

	for (uint i = 0; i < _scenes.size(); i++) {
		Scene &place = _scenes[i];

		place._scrollX = readInt(in);
		place._scrollY = readInt(in);
		place._targetX = place._scrollX;
		place._targetY = place._scrollY;

		for (uint j = 0; j < place._soundVars.size(); j++) {
			place._soundVars[j]._wave = readName(in, 20);
			place._soundVars[j]._param = readInt(in);
		}

		for (uint k = 0; k < place._textVars.size(); k++)
			place._textVars[k]._text = readName(in, 1024);

		for (int m = 0; m < place._gridRows * place._gridColumns; m++) {
			place._grid[m]._closed = readInt(in);

			for (int d = 0; d < 10; d++)
				place._grid[m]._dir[d] = readInt(in);
		}

		for (uint j = 0; j < place._objects.size(); j++)
			place._objects[j].unload();

		const int count = readInt(in);

		// auto-accepted crash guard: the count of the objects is not tested in the original
		if (count < 0 || count > static_cast<int>(place._objects.size()))
			return false;

		for (int j = 0; j < count; j++) {
			Object &thing = place._objects[j];
			const Common::String name = readName(in, 20);
			const int x = readInt(in);
			const int y = readInt(in);

			thing.load(*this, place._lib, name, y, place._zPerGrid);
			thing._x = x;
			thing._y = y;
			thing._z = readInt(in);
			thing._active = readInt(in);

			if (static_cast<int>(i) == _sceneIndex)
				thing.start(*this, i);
		}
	}

	for (uint i = 0; i < _characters.size(); i++) {
		Character &person = _characters[i];

		readInt(in);
		person._scriptActive = 0;

		const int fon = readInt(in);

		for (int j = 0; j < fon; j++) {
			const Common::String name = readName(in, 20);

			// auto-accepted crash guard: the count of the scripts is not tested in the original
			if (j >= static_cast<int>(person._fonScripts.size()))
				continue;

			person._fonScripts[j].stop();
			person._fonScripts[j].unload();
			person._fonScripts[j].load(*this, name, person._lib);
			person._fonScripts[j].prepare(*this, name, true, person._lib);
		}

		person._currentFon = readInt(in);
		person._idleTime = readInt(in);
		person._idleShown = readInt(in);
		person._okClip = readInt(in);
		person._x = readInt(in);
		person._y = readInt(in);
		person._z = readInt(in);
		person._visible = readInt(in);

		int items[100];

		for (int j = 0; j < 100; j++)
			items[j] = readInt(in);

		const int itemCount = readInt(in);

		person._items.clear();

		for (int j = 0; j < itemCount && j < 100; j++)
			person._items.push_back(items[j]);

		person._hidden = readInt(in);
		_bar.layoutInventory(*this);
		person._walking = 0;
	}

	for (uint i = 0; i < _intVars.size(); i++)
		_intVars[i]._value = readInt(in);

	_currentChar = readInt(in);
	_mouseOn = readInt(in);
	_mapEnabled = readInt(in) & 0xFF;

	Common::String name = readName(in, 12);

	name.toLowercase();
	_musicName = name;

	if (_musicName == "none" || _musicName == "continue") {
		if (_soundOn && _music)
			_music->stop();
	} else if (_soundOn) {
		if (_music && _musicName != "none") {
			_music->stop();
			_music.reset();
			_musicName = "none";
		}

		SoundPtr loaded = loadSound(*this, name + ".wav", 1, Audio::Mixer::kMusicSoundType);

		if (loaded) {
			_music = loaded;
			_music->setParams(0, musicVolume(), 0);
			_music->play(Sound::kLoop);
		}

		// the name of the music is none after the music was replaced, as in the original
	}

	scene().buildDrawOrder(*this);

	const int frid = characterFind("Frid");

	if (frid >= 0 && _characters[frid]._hidden == 1)
		_otherChar = 2;
	else
		_otherChar = 1 - _currentChar;

	// the pending presses and releases of the left button are dropped
	for (Common::List<Common::Event>::iterator it = _events.begin(); it != _events.end();) {
		if (it->type == Common::EVENT_LBUTTONDOWN || it->type == Common::EVENT_LBUTTONUP)
			it = _events.erase(it);
		else
			++it;
	}

	_walkEnabled = 1;
	_mouseDown = 0;

	return true;
}

// the slot of the menu or of the launcher: the picture of the slot, then the state
enum {
	kSlotMagic = MKTAG('N', 'R', 'S', 'V')
};

bool Game::saveSlot(int slot, const Common::String &description, bool isAutosave, const Common::Array<byte> &thumbnail) {
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving(g_ngi->getSaveStateName(slot)));

	if (!file)
		return false;

	file->writeUint32LE(kSlotMagic);
	file->writeUint32LE(1);
	file->writeUint32LE(thumbnail.size());

	if (!thumbnail.empty())
		file->write(thumbnail.data(), thumbnail.size());

	saveState(*file);
	g_ngi->getMetaEngine()->appendExtendedSave(file.get(), g_ngi->getTotalPlayTime(), description, isAutosave);
	file->finalize();

	return !file->err();
}

// the file of a slot: the thumbnail of the menu (a raw NGB frame) and where the state begins
bool Game::readSlot(Common::SeekableReadStream &in, Common::Array<byte> &thumbnail, uint32 &stateAt) {
	const uint32 magic = in.readUint32LE();
	const uint32 version = in.readUint32LE();

	if (in.eos() || magic != kSlotMagic || version != 1)
		return false;

	const uint32 size = in.readUint32LE();

	// the stream of a compressed save has no size
	if (size > 100000)
		return false;

	thumbnail.resize(size);

	if (size && in.read(thumbnail.data(), size) != size)
		return false;

	stateAt = in.pos();

	return true;
}

bool Game::loadSlot(int slot) {
	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openForLoading(g_ngi->getSaveStateName(slot)));

	if (!file)
		return false;

	Common::Array<byte> thumbnail;
	uint32 at = 0;

	if (!readSlot(*file, thumbnail, at))
		return false;

	return loadState(*file);
}

// the preview of a slot: the picture of the scene as a raw NGB frame of the size of a slot
void Game::makeThumbnail(Common::Array<byte> &frame) {
	Common::Array<byte> screen;

	scene()._ctx->getCmp(screen);

	Ngb full;

	frame.clear();

	if (!full.load(screen.data(), screen.size()))
		return;

	Vrt ctx(0, 0, 128, 96, 256);

	ctx.stretchNgb(full, 0, 0, 128, 96);
	ctx.getCmp(frame);
}

// the new game: the state of begin.bgi
bool Game::loadBegin() {
	Common::File file;

	if (!file.open(_dataDir.join("begin.bgi"))) {
		warning("Game::loadBegin: no begin.bgi");

		return false;
	}

	return loadState(file);
}

} // End of namespace Newrobinson

} // End of namespace NGI
