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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/aw/pilot7/pilot7.h"
#include "ngi/aw/pilot7/framework.h"

namespace NGI {

namespace Pilot7 {

// ScrollScene_ctorFromArchive (43EFD0), the load is the one of Scene
ScrollScene::ScrollScene() : Scene(), _scrollX(0), _scrollY(0), _mode(1) {
	for (int i = 0; i < 4; i++)
		_tileSpec[i] = 0;
}

// ScrollScene_addLayer (43EAD0)
bool ScrollScene::addLayer(const ScrollLayerSpec &spec) {
	Texture *picture;
	PictureObject *pictureObject = findPictureObjectById(spec._id, 0);

	if (pictureObject) {
		picture = pictureObject->getTexture();
	} else {
		AniObject *ani = findAniObjectById(spec._id, -1);

		if (!ani)
			return false;

		picture = ani->_staticsList[0]->getTexture();
	}

	const Dims dims = picture->getDimensions();

	ScrollLayer layer;
	static_cast<ScrollLayerSpec &>(layer) = spec;
	layer._picture = picture;
	layer._timer = 0;
	layer._counter = spec._cycleTicks;
	layer._distance = spec._cycleDistance;
	layer._posX = spec._x;
	layer._posY = spec._y;
	layer._width = dims.x;
	layer._height = dims.y;

	_layers.push_back(layer);
	_mode = (_mode & ~0xF) | 2;

	return true;
}

// ScrollScene_removeLayer (43ED30)
bool ScrollScene::removeLayer(int index) {
	if (index >= (int)_layers.size())
		return false;

	_layers.remove_at(index);

	return true;
}

// ScrollScene_getLayerSpec (43ED90)
bool ScrollScene::getLayerSpec(int index, ScrollLayerSpec &spec) const {
	memset(&spec, 0, sizeof(spec));

	if (index >= (int)_layers.size())
		return false;

	spec = _layers[index];

	return true;
}

// ScrollScene_setLayerSpec (43EDE0)
bool ScrollScene::setLayerSpec(int index, const ScrollLayerSpec &spec) {
	if (index >= (int)_layers.size())
		return false;

	static_cast<ScrollLayerSpec &>(_layers[index]) = spec;

	return true;
}

// ScrollScene_buildDrawList (43EE20)
void ScrollScene::buildDrawList() {
	_drawList.clear();

	for (uint i = 1; i < _pictureObjects.size(); i++) {
		if (!isLayerObject(_pictureObjects[i]->_id))
			_drawList.push_back(_pictureObjects[i]);
	}

	for (uint i = 0; i < _renderableAnis.size(); i++)
		_drawList.push_back(_renderableAnis[i]);
}

// ScrollScene_sortDrawList (43EEF0)
void ScrollScene::sortDrawList() {
	sortDrawListRange(0, (int)_drawList.size() - 1);
}

// ScrollScene_sortDrawListRange (43EF00)
void ScrollScene::sortDrawListRange(int lo, int hi) {
	int i = lo;

	if (lo >= hi)
		return;

	for (;;) {
		int j = hi;
		const float pivot = _drawList[(i + hi) / 2]->_z;

		do {
			while (_drawList[i]->_z < pivot)
				i++;

			while (pivot < _drawList[j]->_z)
				j--;

			if (i > j)
				break;

			SWAP(_drawList[i], _drawList[j]);
			i++;
			j--;
		} while (i <= j);

		if (j - lo >= hi - i) {
			sortDrawListRange(i, hi);
			hi = j;
		} else {
			sortDrawListRange(lo, j);
			lo = i;
		}

		if (lo >= hi)
			break;

		i = lo;
	}
}

// ScrollScene_isLayerObject (43F040)
bool ScrollScene::isLayerObject(int id) const {
	for (uint i = 0; i < _layers.size(); i++) {
		if (_layers[i]._id == id)
			return true;
	}

	return false;
}

// ScrollScene_setupTiles (43F080)
bool ScrollScene::setupTiles(const int spec[4]) {
	for (int i = 0; i < 4; i++)
		_tileSpec[i] = spec[i];

	clearLayers();

	ScrollLayerSpec layerSpec;
	memset(&layerSpec, 0, sizeof(layerSpec));

	layerSpec._id = _tileSpec[0];
	addLayer(layerSpec);

	int index = 1;
	layerSpec._id = _tileSpec[1];

	for (int i = 0; i < _tileSpec[3]; i++) {
		addLayer(layerSpec);
		_layers[index]._posX = _layers[index - 1]._posX + _layers[index - 1]._width;
		index++;
	}

	layerSpec._id = _tileSpec[2];
	addLayer(layerSpec);
	_layers[index]._posX = _layers[index - 1]._posX + _layers[index - 1]._width;

	_mode = (_mode & ~0xF) | 4;

	return true;
}

// ScrollScene_clearLayers (43F180)
bool ScrollScene::clearLayers() {
	_layers.clear();

	return true;
}

// ScrollScene_moveObjects (43F1C0)
void ScrollScene::moveObjects(int dx, int dy) {
	for (uint i = 0; i < _drawList.size(); i++) {
		VisibleObject *object = _drawList[i];

		if (!(object->_flags & 0x200))
			object->setPos(static_cast<int>(object->_x) + dx, static_cast<int>(object->_y) + dy);
	}
}

// ScrollScene_setFrozen (43F230)
void ScrollScene::setFrozen(bool frozen) {
	if (frozen)
		_mode |= 0x100;
	else
		_mode &= ~0x100;
}

// ScrollScene_clampScroll (43F260); guard: no layer, no limit on x
void ScrollScene::clampScroll() {
	if (_scrollX >= 0) {
		if (!_layers.empty()) {
			const ScrollLayer &last = _layers.back();
			const int maxX = last._posX + last._width - 800;

			if (_scrollX > maxX) {
				_scrollX = maxX;
				_x = 0;
			}
		}
	} else {
		_scrollX = 0;
		_x = 0;
	}

	if (_scrollY >= 0) {
		if (_scrollY > 600) {
			_scrollY = 600;
			_y = 0;
		}
	} else {
		_scrollY = 0;
		_y = 0;
	}
}

// the layer with a copy to the left and to the right when it does not cover the screen (43E5D0)
void ScrollScene::drawLayer(const ScrollLayer &layer) {
	if (layer._posX > 0)
		layer._picture->render(layer._posX - layer._width, layer._posY, 0, 0);

	if (layer._posX + layer._width < 800)
		layer._picture->render(layer._posX + layer._width, layer._posY, 0, 0);

	layer._picture->render(layer._posX, layer._posY, 0, 0);
}

void ScrollScene::drawObjectList() {
	sortDrawList();

	for (int i = (int)_drawList.size() - 1; i >= 0; i--) {
		if (_drawList[i]->_flags & 4)
			_drawList[i]->render();
	}
}

// ScrollScene_render (43E5D0)
void ScrollScene::render(bool clear) {
	if (clear)
		g_ngi->_backgroundSurface.clear(0);

	// the engine takes the palette from Scene::drawContent, which this render does not call
	if (_palette.size)
		g_ngi->_globalPalette = &_palette;

	if (_mode & 1)
		return;

	if (_mode & 2) {
		int first = -1;

		for (uint i = 0; i < _layers.size(); i++) {
			if (_layers[i]._flags & 2) {
				first = i;
				break;
			}

			drawLayer(_layers[i]);
		}

		drawObjectList();

		if (first > -1) {
			for (uint i = first; i < _layers.size(); i++)
				drawLayer(_layers[i]);
		}
	} else if (_mode & 4) {
		for (uint i = 0; i < _layers.size(); i++) {
			const ScrollLayer &layer = _layers[i];

			if (layer._posX + layer._width - _scrollX >= 0 && layer._posX < _scrollX + 800)
				layer._picture->render(layer._posX - _scrollX, layer._posY - _scrollY, 0, 0);
		}

		const Common::Rect saved = g_ngi->_sceneRect;

		g_ngi->_sceneRect = Common::Rect(_scrollX, _scrollY, _scrollX + 800, _scrollY + 600);
		drawObjectList();
		g_ngi->_sceneRect = saved;
	}
}

// Scene_drawViaRender (43F2D0)
void ScrollScene::draw() {
	render(false);
}

// ScrollScene_update (43E890)
bool ScrollScene::update(int counterdiff) {
	bool changed = Scene::update(counterdiff);

	if (_mode & 0x100)
		return changed;

	if (_mode & 2) {
		for (uint i = 0; i < _layers.size(); i++) {
			ScrollLayer &layer = _layers[i];

			layer._timer += counterdiff;

			if (layer._timer < layer._interval)
				continue;

			layer._counter--;

			if (layer._counter <= 0) {
				layer._posX += layer._distance;
				layer._counter = layer._cycleTicks;
				layer._distance = layer._cycleDistance;

				if (layer._flags & 1)
					moveObjects(layer._distance, 0);
			} else {
				layer._posX += layer._step;
				layer._distance -= layer._step;

				if (layer._flags & 1)
					moveObjects(layer._step, 0);
			}

			if (layer._posX > layer._width)
				layer._posX -= layer._width;

			if (layer._posX < -layer._width)
				layer._posX += layer._width;

			layer._timer = 0;
		}

		return changed;
	}

	if (!(_mode & 4))
		return changed;

	if (_messageQueueId && !_x && !_y) {
		MessageQueue *mq = g_ngi->_globalMessageQueueList->getMessageQueueById(_messageQueueId);

		if (mq)
			mq->update();

		_messageQueueId = 0;
	}

	const int dx = static_cast<int>(_x);
	const int dy = static_cast<int>(_y);

	if (!dx && !dy)
		return changed;

	const int speed = g_ngi->_scrollSpeed;
	const int stepX = CLIP(dx, -speed, speed);
	const int stepY = CLIP(dy, -speed, speed);

	_x = dx - stepX;
	_scrollX += stepX;
	_scrollY += stepY;
	_y = dy - stepY;
	clampScroll();

	return changed;
}

// createSceneObjectByClass (405EB0)
Scene *createSceneObjectByClass(int sceneId) {
	switch (sceneId) {
	case 301:
		return new SplitScene();
	case 302:
	case 309:
	case 312:
		return new ScrollScene();
	default:
		return new Scene();
	}
}

} // End of namespace Pilot7

} // End of namespace NGI
