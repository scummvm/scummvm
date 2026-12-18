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

#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

// rsLoad of a picture: null when the member does not hold a frame
NgbPtr loadPicture(const NlLibrary &lib, int index) {
	Common::Array<byte> data;

	if (!lib.load(index, data))
		return NgbPtr();

	NgbPtr ngb(new Ngb());

	if (!ngb->load(data.data(), data.size()))
		return NgbPtr();

	return ngb;
}

// the sound of a wave of WAVE.DAN, null when the wave is not there
SoundPtr loadSound(Game &game, const Common::String &name, int copies, Audio::Mixer::SoundType type) {
	Common::Array<byte> wave;

	if (!game._waveLib || !game._waveLib->loadByName(name, wave))
		return SoundPtr();

	return SoundPtr(new Sound(wave, copies, type));
}

// Scene_start (4139C0)
bool Scene::start(Game &game, const Common::String &name) {
	if (_started)
		return false;

	if (!_loaded && !load(game, name))
		return false;

	Common::Array<byte> data;

	_dat.reset(new NlLibrary(game._sceneDir.join(_name + ".dat")));

	if (!_dat->isOpen()) {
		warning("Scene::start: cannot open the pictures of scene \"%s\"", _name.c_str());

		return false;
	}

	_dat->load(0, data);
	_fade.load(data.data(), data.size());
	_dat->load(1, _palette);
	_background = loadPicture(*_dat, 2);

	const int index = game.sceneFind(_name);

	for (uint i = 0; i < _objects.size(); i++)
		_objects[i].start(game, index);

	for (uint i = 0; i < _soundVars.size(); i++) {
		SoundVariable &var = _soundVars[i];

		if (!game._soundOn)
			continue;

		var._sound = loadSound(game, var._wave, var._param, Audio::Mixer::kSFXSoundType);

		if (var._sound) {
			var._loaded = true;
		} else {
			warning("Can't find wave %s, in scene %s", var._wave.c_str(), _name.c_str());
		}
	}

	if (_music != game._musicName && _music != "continue") {
		if (_music == "none") {
			if (game._soundOn && game._music)
				game._music->stop();
		} else if (game._soundOn) {
			if (game._music && game._musicName != "none") {
				game._music->stop();
				game._music.reset();
				game._musicName = "none";
			}

			game._music = loadSound(game, _music + ".wav", 1, Audio::Mixer::kMusicSoundType);

			if (game._music) {
				game._music->setParams(0, game.musicVolume(), 0);
				game._music->play(Sound::kLoop);
			} else {
				game._musicName = "none";
			}
		}

		game._musicName = _music;
	}

	_scrollableX = _screenWidth > 640;
	_scrollableY = _screenHeight > 480;
	_ctx.reset(new Vrt(0, 0, 640, _screenHeight, 0));
	_ctx->setBuffer(1);
	_ctx->setFadeTable(&_fade);
	_ctx->setFadeRatio(0.5f);
	game._bar.layoutInventory(game);
	game._barRedrawFlag = 1;
	buildDrawOrder(game);
	_ambientTime = game._now;
	_started = true;
	_loaded = true;

	return true;
}

// Scene_stop (414B60)
void Scene::stop(Game &game) {
	if (!_started || !_loaded)
		return;

	_started = false;
	_ctx.reset();

	for (int i = 0; i < 16; i++) {
		if (_dynamic[i]._loaded) {
			_dynamic[i]._sound.reset();
			_dynamic[i]._loaded = false;
		}
	}

	for (uint i = 0; i < _objects.size(); i++)
		_objects[i].stop();

	for (uint i = 0; i < _soundVars.size(); i++) {
		_soundVars[i]._sound.reset();
		_soundVars[i]._loaded = false;
	}

	_fade.clear();
	_palette.clear();
	_background.reset();
	_dat.reset();
}

// Scene_unload (414D40)
void Scene::unload(Game &game) {
	if (!_loaded)
		return;

	stop(game);
	_started = false;
	_loaded = false;

	for (uint i = 0; i < _objects.size(); i++)
		_objects[i].unload();

	_objects.clear();
	_drawOrder.clear();
	_grid.clear();
	_soundVars.clear();
	_textVars.clear();
	_lib.reset();
}

// Scene_update (414230)
void Scene::update(Game &game) {
	applyObjectZones();

	if (!_soundStarts.empty() && _ambientTime < static_cast<int>(game._now)) {
		_ambientIndex = game.rand15() % _soundStarts.size();

		int volume = game.sfxVolume();
		int level = volume;

		if (game._soundOn) {
			if (volume >= -(game.rand15() % 3000))
				level = -(game.rand15() % 3000);

			const int pan = game.rand15() % 8000 - 4000;
			SoundPtr &sound = _soundVars[_soundStarts[_ambientIndex]]._sound;

			if (sound) {
				sound->setParams(pan, level, 0);
				sound->play(0);
			}
		}

		_ambientTime = game.rand15() % 3000 + game._now;
	}

	for (uint i = 0; i < game._characters.size(); i++)
		game._characters[i]._drawnThisFrame = 0;

	for (uint i = 0; i < game._characters.size(); i++)
		game._characters[i].update(game);

	const int frid = game.characterFind("Frid");
	const int roby = game.characterFind("Roby");
	const int fridHidden = frid >= 0 ? game._characters[frid]._hidden : 0;
	const int robyHidden = roby >= 0 ? game._characters[roby]._hidden : 0;

	game._redrawObjects.clear();

	for (uint i = 0; i < _objects.size(); i++)
		_objects[i].update(game);

	for (uint i = 0; i < game._redrawObjects.size(); i++)
		_objects[game._redrawObjects[i]].update(game);

	if (frid >= 0 && fridHidden != game._characters[frid]._hidden)
		game._characters[frid].update(game);

	if (roby >= 0 && robyHidden != game._characters[roby]._hidden)
		game._characters[roby].update(game);

	if (game._scriptAbort)
		return;

	for (uint i = 0; i < _drawOrder.size(); i++) {
		if (_drawOrder[i]._object) {
			_objects[_drawOrder[i]._index].draw(game);
		} else {
			game._characters[_drawOrder[i]._index].draw(game);
			game._characters[_drawOrder[i]._index]._drawnThisFrame = 1;
		}
	}

	if (game._gridDebug == 1) {
		int x1 = _leftTopGridX - _scrollX;
		int y1 = _leftTopGridY - _scrollY;
		int x2 = _gridColumns * _gridSizeX + x1;
		int y2 = y1;

		for (int i = 0; i < _gridRows + 1; i++) {
			_ctx->line(12, nullptr, 0xFFFFFFFF, x1, y1, x2, y2);
			y1 += _gridSizeY;
			y2 = y1;
		}

		x1 = _leftTopGridX - _scrollX;
		y1 = _leftTopGridY - _scrollY;
		x2 = x1;
		y2 = _gridRows * _gridSizeY + y1;

		for (int i = 0; i < _gridColumns + 1; i++) {
			_ctx->line(12, nullptr, 0xFFFFFFFF, x1, y1, x2, y2);
			x1 += _gridSizeX;
			x2 = x1;
		}
	}

	game._bar.update(game);
}

// Scene_buildDrawOrder (414860)
void Scene::buildDrawOrder(Game &game) {
	_drawOrder.clear();

	for (int z = 0; z <= 40; z++) {
		for (uint i = 0; i < game._characters.size(); i++) {
			if (game._characters[i]._z == z) {
				DrawEntry entry;

				entry._object = false;
				entry._index = i;
				_drawOrder.push_back(entry);
			}
		}

		for (uint i = 0; i < _objects.size(); i++) {
			if (_objects[i]._z == z) {
				DrawEntry entry;

				entry._object = true;
				entry._index = i;
				_drawOrder.push_back(entry);
			}
		}
	}
}

// Scene_drawBackground (414A00)
void Scene::drawBackground() {
	if (!_scrollableX) {
		_scrollX = 0;
		_targetX = 0;
	}

	if (!_scrollableY) {
		_scrollY = 0;
		_targetY = 0;
	}

	if (!_background)
		return;

	_background->setOrigin(-_scrollX, -_scrollY);
	_ctx->putNgb(*_background);
}

// Scene_clearAndPresent (414AA0)
void Scene::clearAndPresent(Game &game) {
	_ctx->rectangle(2, 0, 0, 640, 480);

	if (game._bar._drawBar && game._bar._ctx) {
		game._bar._ctx->rectangle(2, 0, 0, 640, 480);
		game.setPalette(game._bar._palette);
		game.flush(*game._bar._ctx);
	}

	game.setPalette(_palette);
	game.flush(*_ctx);
}

// Scene_scrollStep (414E90)
void Scene::scrollStep() {
	if (!_started || !_loaded || (_scrollX == _targetX && _scrollY == _targetY))
		return;

	double stepX = static_cast<double>(ABS(_scrollX - _targetX)) / static_cast<double>(_scrollParX);
	double stepY = static_cast<double>(ABS(_scrollY - _targetY)) / static_cast<double>(_scrollParY);

	if (stepX < 1.0)
		stepX = 1.0;

	if (stepY < 1.0)
		stepY = 1.0;

	if (static_cast<double>(_scrollDescX) < stepX)
		stepX = static_cast<float>(_scrollDescX);

	if (static_cast<double>(_scrollDescY) < stepY)
		stepY = static_cast<float>(_scrollDescY);

	if (_scrollableX) {
		if (_scrollX <= _targetX) {
			if (static_cast<double>(_screenWidth - 640) >= static_cast<double>(_scrollX) + stepX)
				_scrollX += static_cast<int>(stepX);

			if (_targetX > _screenWidth - 640)
				_targetX = _screenWidth - 640;
		} else {
			if (static_cast<double>(_scrollX) - stepX >= 0.0)
				_scrollX -= static_cast<int>(stepX);

			if (_targetX < 0)
				_targetX = 0;
		}
	}

	if (_scrollableY) {
		if (_scrollY <= _targetY) {
			if (static_cast<double>(_screenHeight - 480) >= static_cast<double>(_scrollY) + stepY)
				_scrollY += static_cast<int>(stepY);

			if (_targetY + _scrollY > _screenHeight - 480)
				_targetY = _screenHeight - 480;
		} else {
			if (static_cast<double>(_scrollY) - stepY >= 0.0)
				_scrollY -= static_cast<int>(stepY);

			if (_scrollY - _targetY < 0)
				_targetY = 0;
		}
	}
}

// Scene_hitTest (4151A0)
bool Scene::hitTest(Game &game, int x, int y, int &object) {
	bool found = false;
	int j = 0;

	game._hoverCursor = 0;

	for (int z = 40; z >= 0; z--) {
		for (j = 0; j < static_cast<int>(_objects.size()); j++) {
			Object &obj = _objects[j];

			if (!obj._active || obj._z != z)
				continue;

			for (uint k = 0; k < obj._zones.size(); k++) {
				int left = obj._x * _gridSizeX + _leftTopGridX - _scrollX + obj._zones[k]._a;
				int top = obj._y * _gridSizeY + _leftTopGridY - _scrollY + obj._zones[k]._b;
				const int right = obj._zones[k]._c + left;
				const int bottom = obj._zones[k]._d + top;

				if (Game::containsPoint(x, y, left, top, right, bottom)) {
					found = true;
					game._hoverCursor = obj._cursor;

					if (game._walkEnabled)
						game._bar.setText(game, obj._text, 1);

					break;
				}
			}

			if (found)
				break;
		}

		if (found)
			break;
	}

	object = j;

	return found;
}

// Scene_setCellClosed (415510)
void Scene::setCellClosed(Game &game, const Common::String &name, int x, int y, int closed) {
	int cell;

	if (!name.empty()) {
		const int person = game.characterFind(name);

		// auto-accepted crash guard: the character is not tested in the original
		if (person < 0)
			return;

		cell = gridIndex(x + game._characters[person]._x, y + game._characters[person]._y);
	} else {
		cell = gridIndex(x, y);
	}

	// auto-accepted crash guard: a cell at the lower or right edge is one past the array
	if (cell < static_cast<int>(_grid.size()))
		_grid[cell]._closed = closed;
}

// Scene_setCellDirClosed (4155D0)
void Scene::setCellDirClosed(Game &game, const Common::String &name, int x, int y, int dir, int closed) {
	int cell;

	if (!name.empty()) {
		const int person = game.characterFind(name);

		// auto-accepted crash guard: the character is not tested in the original
		if (person < 0)
			return;

		cell = gridIndex(x + game._characters[person]._x, y + game._characters[person]._y);
	} else {
		cell = gridIndex(x, y);
	}

	// auto-accepted crash guard: the direction and the cell are not tested in the original
	if (dir >= 0 && dir < 10 && cell < static_cast<int>(_grid.size()))
		_grid[cell]._dir[dir] = closed;
}

// Scene_shiftScreen (415690)
void Scene::shiftScreen(int x, int y) {
	_targetX = _gridSizeX * x + _scrollX;
	_targetY = _gridSizeY * y + _scrollY;

	if (_scrollX < 0)
		_scrollX = 0;

	if (_scrollY < 0)
		_scrollY = 0;

	if (_scrollX > _screenWidth - 640)
		_scrollX = _screenWidth - 640;

	if (_scrollY > _screenWidth - 480)
		_scrollY = _screenWidth - 480;
}

// Scene_applyObjectZones (4157C0)
void Scene::applyObjectZones() {
	for (uint i = 0; i < _objects.size(); i++) {
		const Object &obj = _objects[i];

		if (!obj._active)
			continue;

		for (uint j = 0; j < obj._closedVert.size(); j++) {
			const int x = obj._x + obj._closedVert[j]._x;
			const int y = obj._y + obj._closedVert[j]._y;

			if (x < _gridColumns && y < _gridRows && x >= 0 && y >= 0)
				_grid[gridIndex(x, y)]._closed = 1;
		}

		for (uint j = 0; j < obj._closedDir.size(); j++) {
			const int x = obj._x + obj._closedDir[j]._x;
			const int y = obj._y + obj._closedDir[j]._y;
			const int dir = obj._closedDir[j]._dir;

			// auto-accepted crash guard: the direction is not tested in the original
			if (x < _gridColumns && y < _gridRows && x >= 0 && y >= 0 && dir >= 0 && dir < 10)
				_grid[gridIndex(x, y)]._dir[dir] = 1;
		}
	}
}

// Scene_adjustObjectScripts (415B20)
void Scene::adjustObjectScripts(Game &game) {
	for (uint i = 0; i < _objects.size(); i++)
		_objects[i]._script.adjustSoundDelays(game);
}

// Scene_applySoundVolume (415B80)
void Scene::applySoundVolume(Game &game) {
	if (!game._soundOn)
		return;

	for (uint i = 0; i < _soundVars.size(); i++) {
		if (_soundVars[i]._loaded && _soundVars[i]._sound)
			_soundVars[i]._sound->setParams(0, game.sfxVolume(), 0);
	}
}

} // End of namespace Newrobinson

} // End of namespace NGI
