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

#include "common/file.h"
#include "common/memstream.h"

#include "ngi/ngi.h"
#include "ngi/ngi32vrt.h"
#include "ngi/utils.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/core.h"
#include "ngi/adv/barmalei/scene.h"

namespace NGI {

namespace Barmalei {

namespace {

// Barmaley Returns and Halge: a picture in front of an animation wins the hit (Scene_hitTest)
bool picturesOverAnimations() {
	return g_ngi->_gameVersion == 200010 || g_ngi->_gameVersion == 200110;
}

// the ratio of the shadow under an object (AniObject_draw)
const float kShadowRatio = 0.3f;

// the square that dib_putRotated turns; the cells outside the picture are 0, the key
const int kRotateSize = 256;
// degrees to radians, the float at 4CF774
const float kRadiansPerDegree = 0.017453294f;

// dib_makeRotateSource (478040): the picture is in the middle; a run of one colour fills a row of
// 256, a run of single pixels a row of the width of the picture
void makeRotateSource(const Dib16 &dib, Common::Array<byte> &square) {
	const byte *data = dib._data;
	const int size = dib._size;
	const int stride = 4 * ((dib._width + 3) / 4);
	const int offsetX = (kRotateSize - dib._width) / 2;
	const int offsetY = (kRotateSize - dib._height) / 2;
	int pos = 0;
	int x = 0;
	int row = 0;

	square.clear();
	square.resize(kRotateSize * kRotateSize, 0);

	while (pos + 1 < size) {
		const int count = data[pos++];

		if (count) {
			const byte value = data[pos++];
			const int start = offsetX + x + ((row + offsetY) << 8);

			for (int i = 0; i < count; i++) {
				if (start + i >= 0 && start + i < kRotateSize * kRotateSize)
					square[start + i] = value;
			}

			x += count;
			continue;
		}

		const int code = data[pos++];

		if (code == 0) {
			x = 0;
			row++;
		} else if (code == 1) {
			break;
		} else if (code == 2) {
			if (pos + 1 >= size)
				break;

			const int dx = data[pos];
			const int dy = data[pos + 1];

			pos += 2;

			if (dy) {
				row += dy;
				x = 0;
			}

			x += dx;
		} else {
			const int start = x + stride * (row + offsetY) + offsetX;

			for (int i = 0; i < code && pos + i < size; i++) {
				if (start + i >= 0 && start + i < kRotateSize * kRotateSize)
					square[start + i] = data[pos + i];
			}

			x += code;
			pos += code;

			if (pos & 1)
				pos++;
		}
	}
}

}

// dib_decodeRle (4782B0): the rows of an RB picture as a raw picture, gaps are the key
void decodeRle(const Dib16 &dib, int key, Common::Array<byte> &raw) {
	const int stride = 4 * ((dib._width + 3) / 4);
	const int rows = 4 * ((dib._height + 3) / 4);
	const byte *data = dib._data;
	const int size = dib._size;
	int pos = 0;
	int x = 0;
	int row = 0;

	raw.clear();
	raw.resize(stride * rows);

	// crash guard: the original writes where the stream says, a bad stream is clipped here
	auto fill = [&](int count, byte value) {
		for (int i = 0; i < count; i++) {
			const int offset = x + stride * row + i;

			if (offset >= 0 && offset < static_cast<int>(raw.size()))
				raw[offset] = value;
		}
	};

	while (pos + 1 < size) {
		const int count = data[pos++];

		if (count) {
			fill(count, data[pos++]);
			x += count;
			continue;
		}

		const int code = data[pos++];

		if (code == 0) {
			if (x < stride)
				fill(stride - x, key);

			x = 0;
			row++;
		} else if (code == 1) {
			break;
		} else if (code == 2) {
			if (pos + 1 >= size)
				break;

			const int dx = data[pos];
			const int dy = data[pos + 1];

			pos += 2;

			if (dy) {
				for (int i = 0; i < dy; i++) {
					if (x < stride)
						fill(stride - x, key);

					x = 0;
					row++;
				}
			}

			if (dx) {
				fill(dx, key);
				x += dx;
			}
		} else {
			for (int i = 0; i < code && pos + i < size; i++) {
				const int offset = x + stride * row + i;

				if (offset >= 0 && offset < static_cast<int>(raw.size()))
					raw[offset] = data[pos + i];
			}

			x += code;
			pos += code;

			if (pos & 1)
				pos++;
		}
	}

	for (; row < dib._height; row++) {
		if (x < stride)
			fill(stride - x, key);

		x = 0;
	}
}

// dib_putRotated (478950): the picture turned by the angle (degrees) in a square of 256
void putRotated(Vrt &ctx, const Dib16 &dib, int angle) {
	if (!dib._width || !dib._height || !dib._data)
		return;

	Common::Array<byte> square;
	const double radians = angle * static_cast<double>(kRadiansPerDegree);
	const float cs[2] = { static_cast<float>(sin(radians)), static_cast<float>(cos(radians)) };

	makeRotateSource(dib, square);
	ctx.rotateImageOld(square.data(), square.size(), kRotateSize, 0, dib._x - (kRotateSize - dib._width) / 2,
		dib._y - (kRotateSize - dib._height) / 2, cs, kRotateSize, kRotateSize);
}

bool makeDib(const Bitmap *bitmap, Dib16 &dib) {
	if (!bitmap || !bitmap->_dib || !bitmap->_width || !bitmap->_height)
		return false;

	dib._width = bitmap->_width;
	dib._height = bitmap->_height;
	dib._data = bitmap->_dib->data();
	dib._size = bitmap->_dib->size();
	dib._type = bitmap->_type;
	dib._flags = bitmap->_flags;

	return true;
}

// dib_overlap (47A370)
bool dibOverlap(const Dib16 &first, const Dib16 &second, int firstX, int firstY, int secondX, int secondY, const Common::Rect *part) {
	// the rectangles are Windows ones: the corner is inside, an empty one does not meet any
	Common::Rect a;
	Common::Rect b;

	if (part) {
		a = Common::Rect(part->left + firstX, part->top + firstY, part->right + firstX, part->bottom + firstY);
	} else {
		a = Common::Rect(firstX, firstY, firstX + first._width - 1, firstY + first._height - 1);
	}

	b = Common::Rect(secondX, secondY, secondX + second._width - 1, secondY + second._height - 1);

	const int left = MAX(a.left, b.left);
	const int top = MAX(a.top, b.top);
	const int right = MIN(a.right, b.right);
	const int bottom = MIN(a.bottom, b.bottom);

	if (a.left >= a.right || a.top >= a.bottom || b.left >= b.right || b.top >= b.bottom)
		return false;

	if (left >= right || top >= bottom)
		return false;

	Core *game = activeCore();
	byte firstKey = game ? game->keyColor() : 0;
	byte secondKey = firstKey;
	const Dib16 *firstDib = &first;
	const Dib16 *secondDib = &second;
	Dib16 firstRaw;
	Dib16 secondRaw;
	Common::Array<byte> firstData;
	Common::Array<byte> secondData;

	if (first._type == MKTAG('R', 'B', 0, 0)) {
		decodeRle(first, firstKey, firstData);
		firstRaw = first;
		firstRaw._data = firstData.data();
		firstRaw._size = firstData.size();
		firstDib = &firstRaw;
	} else if (first._flags & 0x1000000) {
		firstKey = first._flags & 0xFF;
	}

	if (second._type == MKTAG('R', 'B', 0, 0)) {
		decodeRle(second, secondKey, secondData);
		secondRaw = second;
		secondRaw._data = secondData.data();
		secondRaw._size = secondData.size();
		secondDib = &secondRaw;
	} else if (second._flags & 0x1000000) {
		secondKey = second._flags & 0xFF;
	}

	int offsetX = left - a.left;
	int offsetY = top - a.top;

	if (part) {
		offsetX += part->left;
		offsetY += part->top;
	}

	const int secondOffsetX = left - b.left;
	const int secondOffsetY = top - b.top;
	const int firstStride = 4 * ((firstDib->_width + 3) / 4);
	const int secondStride = 4 * ((secondDib->_width + 3) / 4);

	for (int y = 0; y < bottom - top; y++) {
		for (int x = 0; x < right - left; x++) {
			// crash guard: a pixel that is not in the data does not count
			const int secondAt = secondOffsetX + x + secondStride * (secondDib->_height - y - secondOffsetY - 1);

			if (secondAt < 0 || secondAt >= secondDib->_size || secondDib->_data[secondAt] == secondKey)
				continue;

			const int firstAt = x + firstStride * (firstDib->_height - offsetY - y - 1) + offsetX;

			if (firstAt < 0 || firstAt >= firstDib->_size)
				continue;

			if (firstDib->_data[firstAt] != firstKey)
				return true;
		}
	}

	return false;
}

// dib_put (477F50), dib_putShadedOrShadow (4788A0)
void Core::putBitmap(const Bitmap *bitmap, int x, int y, PutMode mode, bool mirror, bool flip, int angle) {
	Dib16 dib;

	if (!_ctx || !makeDib(bitmap, dib))
		return;

	Common::Array<byte> mirrored;
	Common::Array<byte> flipped;

	// dib_reverse (479720), dib_flipVertical (479970)
	if (mirror) {
		ngiReverseDib(dib, dib._size, mirrored);
		dib._data = mirrored.data();
		dib._size = mirrored.size();
	}

	if (flip) {
		ngiFlipDibVertical(dib, flipped);
		dib._data = flipped.data();
		dib._size = flipped.size();
	}

	const Common::Rect &view = g_ngi->_sceneRect;

	dib._x = _scrollX + x - view.left;
	dib._y = _scrollY + y - view.top;

	if (mode == kPutPlain) {
		if (angle)
			putRotated(*_ctx, dib, angle);
		else
			_ctx->putDib(dib);

		return;
	}

	_ctx->setFadeRatio(_shadeRatio);

	if (mode == kPutShaded)
		_ctx->putShadedDib(dib);
	else
		_ctx->putDibWithShadow(dib);

	_ctx->setFadeRatio(0.0f);
}

// Texture_render (465D70)
void Core::drawTexture(Texture *texture, int x, int y, int style, int angle) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const Dims size = texture->getDimensions();

	if (x == -1)
		x = texture->_x;

	if (y == -1)
		y = texture->_y;

	if (x >= view.right || y >= view.bottom || x + size.x <= view.left || y + size.y <= view.top)
		return;

	const Bitmap *bitmap = texture->getPixelData();

	if (!bitmap)
		return;

	if (style == 1) {
		putBitmap(bitmap, x, y + _reflectionOffset + size.y, kPutShaded, false, true);
	} else if (style == 2) {
		_ctx->setFadeTable(&_fade);
		putBitmap(bitmap, x, y, kPutShadow, false, false);
		_ctx->setFadeTable(&_fade);
	} else {
		putBitmap(bitmap, x, y, kPutPlain, false, false, angle);
	}
}

// Texture_hit (4666F0)
bool hitTexture(Texture *texture, int x, int y) {
	const Dims size = texture->getDimensions();

	if (x < texture->_x || y < texture->_y || x >= texture->_x + size.x || y >= texture->_y + size.y)
		return false;

	Dib16 dib;

	if (!makeDib(texture->getPixelData(), dib))
		return false;

	const int column = x - texture->_x;
	const int row = y - texture->_y;
	const byte key = dib._flags & 0xFF;
	Core *game = activeCore();
	const int white = game ? game->keyColor() : 0;
	const byte *data = dib._data;

	// Texture_hit (100266D0) of the 2002 core: a 565 picture is hit by any pixel that is not 0
	if (g_ngi->usesEngine2002() && dib._type == MKTAG('C', 'B', 5, 'e')) {
		const int offset = 2 * (column + dib._width * (dib._height - row - 1));

		return offset >= 0 && offset + 1 < dib._size && READ_LE_UINT16(data + offset) != 0;
	}

	// dib_getPixel (479160): a raw DIB has its rows from the bottom, a RB picture goes by rle_getPixel
	if (dib._type != MKTAG('R', 'B', 0, 0)) {
		const int stride = 4 * ((dib._width + 3) / 4);
		const int offset = stride * (dib._height - row - 1) + column;

		if (offset < 0 || offset >= dib._size)
			return false;

		return data[offset] != white && data[offset] != key;
	}

	// rle_getPixel (479010): the stream from the last row up
	int pos = 0;
	int line = dib._height - 1;

	while (line != row && pos + 1 < dib._size) {
		const uint16 word = READ_LE_UINT16(data + pos);

		if (word == 0x0200) {
			pos += 2;
			line -= data[pos + 1];
			pos += 2;
			continue;
		}

		if (word == 0) {
			pos += 2;
			line--;
			continue;
		}

		if (word == 0x0100)
			return false;

		if (data[pos]) {
			pos += 2;
		} else {
			pos += 2 + ((data[pos + 1] + 1) / 2) * 2;
		}
	}

	int at = 0;

	while (pos + 1 < dib._size) {
		const uint16 word = READ_LE_UINT16(data + pos);

		if (word == 0 || word == 0x0100)
			return false;

		if (data[pos]) {
			at += data[pos];

			if (at > column)
				return data[pos + 1] != white && data[pos + 1] != key;

			pos += 2;
		} else if (data[pos + 1] == 2) {
			at += data[pos + 2];

			if (at > column)
				return false;

			pos += 4;
		} else {
			const int count = data[pos + 1];

			if (at + count > column)
				return pos + 2 + (column - at) < dib._size && data[pos + 2 + column - at] != white && data[pos + 2 + column - at] != key;

			at += count;
			pos += 2 + ((count + 1) / 2) * 2;
		}
	}

	return false;
}

// Movement_getCurrPhaseCentre (470A10)
Common::Point phaseCentre(Movement *movement) {
	Phase *phase = movement->getPhase(movement->_curFrame);

	if (!phase)
		return Common::Point();

	Common::Rect rect = phase->_rect;
	const int width = rect.width();
	const int height = rect.height();

	if (movement->_currMovement) {
		int index = movement->_curFrame;

		if (index == -1)
			index = movement->_currMovement->_curFrame;

		Phase *other = movement->getPhase(index);

		if (other)
			rect.translate(other->getDimensions().x - rect.right - rect.left, 0);
	}

	return Common::Point(rect.left + width / 2, rect.top + height / 2);
}

// Movement_draw (471460)
void Core::drawMovement(Movement *movement, bool reflect, int angle) {
	Phase *phase = movement->getPhase(movement->_curFrame);

	if (!phase)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = movement->pivotX() - phase->_someX;
	const int y = movement->pivotY() - phase->_someY;
	const Dims size = phase->getDimensions();

	if (x >= view.right || y >= view.bottom || x + size.x <= view.left || y + size.y <= view.top)
		return;

	const Bitmap *bitmap = phase->getPixelData();

	if (reflect) {
		putBitmap(bitmap, x, y + _reflectionOffset + phase->_rect.bottom, kPutShaded, movement->_currMovement != nullptr, true);
	} else {
		putBitmap(bitmap, x, y, kPutPlain, movement->_currMovement != nullptr, false, angle);
	}
}

// the .col file of the background is read from the library of the scene
const byte *Scene::colors() {
	if (_colorsRead)
		return _colors.empty() ? nullptr : _colors.data();

	_colorsRead = true;

	if (!_libHandle || _bgname.empty())
		return nullptr;

	Common::String name = _bgname;
	const int dot = name.findLastOf('.');

	if (dot < 0)
		return nullptr;

	name = Common::String(name.c_str(), dot + 1) + "col";

	Common::ScopedPtr<Common::SeekableReadStream> stream(_libHandle->createReadStreamForMember(Common::Path(name)));

	if (!stream || stream->size() < 1024)
		return nullptr;

	_colors.resize(1024);
	stream->read(_colors.data(), 1024);

	return _colors.data();
}

// Scene_load (46B9C0 follows it): the shadows file names the frames of the scene library
void Scene::loadShadows() {
	Common::File file;

	if (!file.open(genFileName(0, _sceneId, "shd")))
		return;

	MfcArchive archive(&file);
	Common::Array<Common::String> names;

	for (uint count = archive.readUint32LE(); count && !file.err() && !file.eos(); count--)
		names.push_back(archive.readPascalString());

	for (uint i = 0; i < names.size(); i++) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(_libHandle->createReadStreamForMember(Common::Path(names[i])));
		Ngb frame;
		Common::Array<byte> data;

		if (stream) {
			data.resize(stream->size());
			stream->read(data.data(), data.size());
		}

		if (!stream || !frame.load(data.data(), data.size()))
			warning("Scene::loadShadows: bad shadow frame %s", names[i].c_str());
		else
			_shadowFrames.push_back(frame);
	}
}

// MemoryObjectList_findNearestWidth (46A120): the first of the nearest, distance under 1000
const Ngb *Scene::findShadow(int width) const {
	int best = 1000;
	const Ngb *found = nullptr;

	for (uint i = 0; i < _shadowFrames.size(); i++) {
		const int distance = ABS(width - _shadowFrames[i].width());

		if (distance < best) {
			best = distance;
			found = &_shadowFrames[i];
		}
	}

	return found;
}

// Scene_dtor_ (46B410): the sounds go with the scene, the base deletes its animations and queues
Scene::~Scene() {
	Core *game = activeCore();

	if (game)
		game->_sound.releaseList(_sceneId);
}

// Scene_init (46B880)
void Scene::reset() {
	_x = 0;
	_y = 0;
	g_ngi->_sceneRect.moveTo(0, 0);

	for (uint i = 0; i < _pictureObjects.size(); i++)
		_pictureObjects[i]->resetHome();	// PictureObject_resetPos (467D40)

	for (uint i = 0; i < _aniObjects.size(); i++)
		_aniObjects[i]->clearFlags();

	if (_renderableAnis.size() != _aniObjects.size()) {
		_renderableAnis.clear();

		for (uint i = 0; i < _aniObjects.size(); i++)
			_renderableAnis.push_back(_aniObjects[i]);
	}
}

// Scene_initStaticANIObjects (46A1F0), AniObject_loadMovementsPixelData (475580)
void Scene::initStaticAnis() {
	for (uint i = 0; i < _aniObjects.size(); i++) {
		AniObject *ani = _aniObjects[i];

		for (uint j = 0; j < ani->_movements.size(); j++) {
			// Movement_load (472670): the pixels of the movement at the end of the chain
			Movement *movement = ani->_movements[j];

			while (movement->_currMovement)
				movement = movement->_currMovement;

			for (uint k = 0; k < movement->_phases.size(); k++)
				movement->_phases[k]->getPixelData();

			// crash guard: the original takes the statics without a test
			if (movement->_prevStatic)
				movement->_prevStatic->getPixelData();
		}
	}
}

// Scene_updateScrolling2 (469670)
void Scene::clampView() {
	if (_pictureObjects.empty())
		return;

	Common::Rect &view = g_ngi->_sceneRect;
	const PictureObject *first = _pictureObjects[0];
	const Dims size = first->_picture->getDimensions();
	int dx = 0;
	int dy = 0;

	if (view.left < 0 && !(first->_flags & 2))
		dx = -view.left;

	if (view.top < 0 && !(first->_flags & 4))
		dy = -view.top;

	if (view.right > size.x - 1 && view.left > 0 && !(first->_flags & 2))
		dx = size.x - view.right - 1;

	if (view.bottom > size.y - 1 && view.top > 0 && !(first->_flags & 4))
		dy = size.y - view.bottom - 1;

	view.translate(dx, dy);
}

// Scene_addAni (46B5F0)
void Scene::enterAni(AniObject *ani, bool listed) {
	ani->_cnum = _renderableAnis.size() + 1;

	if (ani->_copyId)
		ani->assignCopyId(&_aniObjects);

	_aniObjects.push_back(ani);
	renderableAdded(ani);

	if (listed) {
		if (!ani->_copyId)
			Ani::reset(ani);

		_renderableAnis.push_back(ani);
	}
}

// Scene_update (46B7E0)
bool Scene::update(int counterdiff) {
	for (uint i = 0; i < _renderableAnis.size(); i++)
		Ani::update(_renderableAnis[i]);

	return true;
}

// Scene_updateScrolling (469720)
void Scene::updateScrolling() {
	if (_messageQueueId && !static_cast<int>(_x) && !static_cast<int>(_y)) {
		MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(_messageQueueId);

		if (queue)
			queue->update();

		_messageQueueId = 0;
	}

	int scrollX = static_cast<int>(_x);
	int scrollY = static_cast<int>(_y);

	if (!scrollX && !scrollY) {
		clampView();
		return;
	}

	const int step = g_ngi->_scrollSpeed;
	int dx = 0;
	int dy = 0;

	if (scrollX > 0) {
		if (scrollX >= step) {
			dx = step;
			scrollX -= step;
		} else {
			scrollX = 0;
		}
	} else if (scrollX < 0) {
		if (!g_ngi->_sceneRect.left && _pictureObjects.size() && !(_pictureObjects[0]->_flags & 2))
			scrollX = 0;

		if (scrollX <= -step) {
			dx = -step;
			scrollX += step;
		} else {
			scrollX = 0;
		}
	}

	if (scrollY > 0) {
		dy = step;
		scrollY -= step;
	}

	if (scrollY < 0) {
		dy -= step;
		scrollY += step;
	}

	_x = scrollX;
	_y = scrollY;
	g_ngi->_sceneRect.translate(dx, dy);
	clampView();
}

// StaticANIObjectList_sortByPriority (46B750)
void Scene::sortAnimations() {
	bool swapped;
	uint last = _renderableAnis.size();

	do {
		swapped = false;

		for (uint i = 1; i < last; i++) {
			if (_renderableAnis[i]->_z > _renderableAnis[i - 1]->_z) {
				SWAP(_renderableAnis[i], _renderableAnis[i - 1]);
				swapped = true;
			}
		}

		if (last)
			last--;
	} while (swapped);
}

// Scene_drawContent (4697F0)
void Scene::drawContent(int minPriority, int maxPriority, bool grid) {
	Core *game = activeCore();

	if (!game || (_pictureObjects.empty() && !_bigPictureXDim))
		return;

	// the pictures after the first one go from the largest priority to the smallest
	if (_pictureObjects.size() > 2) {
		bool swapped;
		uint last = _pictureObjects.size() - 1;

		do {
			swapped = false;

			for (uint i = 2; i <= last; i++) {
				if (_pictureObjects[i]->_z > _pictureObjects[i - 1]->_z) {
					SWAP(_pictureObjects[i], _pictureObjects[i - 1]);
					swapped = true;
				}
			}

			last--;
		} while (swapped && last > 1);
	}

	if (minPriority == -1 && !_pictureObjects.empty())
		minPriority = static_cast<int>(_pictureObjects.back()->_z) - 1;

	if (maxPriority == -1)
		maxPriority = 9999;

	const Common::Rect &view = g_ngi->_sceneRect;

	if (grid && _bigPictureXDim && !_pictureObjects.empty() && !_bigPictureArray.empty()) {
		PictureObject *first = _pictureObjects[0];
		const Dims cell = _bigPictureArray[0]->getDimensions();
		const Dims whole = first->_picture->getDimensions();
		int left = view.left % whole.x;
		int top = view.top % whole.y;

		if (left < 0)
			left += whole.x;

		if (top < 0)
			top += whole.y;

		const int cellColumn = left / cell.x;
		const int cellRow = top / cell.y;
		int column = cellColumn;
		int x = view.left - left % cell.x;

		while (x < view.right - 1) {
			int row = cellRow;
			int y = view.top - top % cell.y;

			while (y < view.bottom - 1) {
				BigPicture *picture = getBigPicture(column, row);

				game->drawTexture(picture, x, y, 0, 0);
				y += picture->getDimensions().y;

				if (++row >= static_cast<int>(_bigPictureYDim)) {
					if (!(first->_flags & 4))
						break;

					row = 0;
				}
			}

			x += getBigPicture(column, 0)->getDimensions().x;

			if (++column >= static_cast<int>(_bigPictureXDim)) {
				if (!(first->_flags & 2))
					break;

				column = 0;
			}
		}
	}

	for (uint i = 0; i < _pictureObjects.size(); i++) {
		PictureObject *picture = _pictureObjects[i];
		const int z = static_cast<int>(picture->_z);

		if (z < minPriority || z >= maxPriority)
			continue;

		const Dims size = picture->_picture->getDimensions();
		int x = static_cast<int>(picture->_x);
		int y = static_cast<int>(picture->_y);

		if (picture->_flags & 8) {
			while (x > view.right) {
				x -= size.x;
				picture->_x = x;
			}

			while (x + size.x < view.left) {
				x += size.x;
				picture->_x = x;
			}
		}

		if (picture->_flags & 0x10) {
			while (y > view.bottom) {
				y -= size.y;
				picture->_y = y;
			}

			while (y + size.y < view.top) {
				y += size.y;
				picture->_y = y;
			}
		}

		const int style = (picture->_flags & 1) ? 2 : 0;

		picture->_picture->_x = x;
		picture->_picture->_y = y;
		game->drawTexture(picture->_picture, x, y, style, 0);

		if (picture->_flags & 2) {
			if (x > view.left) {
				picture->_picture->_x = x - size.x;
				picture->_picture->_y = y;
				game->drawTexture(picture->_picture, x - size.x, y, style, 0);
			}

			if (x + size.x < view.right) {
				picture->_picture->_x = x + size.x;
				picture->_picture->_y = y;
				game->drawTexture(picture->_picture, x + size.x, y, style, 0);
			}
		}

		if (picture->_flags & 4) {
			if (y > view.top) {
				picture->_picture->_x = x;
				picture->_picture->_y = y - size.y;
				game->drawTexture(picture->_picture, x, y - size.y, style, 0);
			}

			if (y + size.y < view.bottom) {
				picture->_picture->_x = x;
				picture->_picture->_y = y + size.y;
				game->drawTexture(picture->_picture, x, y + size.y, style, 0);
			}
		}

		picture->_x = x;
		picture->_y = y;
	}
}

// AniObject_draw2 (4748B0)
bool Scene::drawAniReflection(AniObject *ani) {
	Core *game = activeCore();

	if (!game || !(ani->_flags & 4) || !(ani->_flags & 0x10))
		return false;

	if (ani->currMovement() && !(ani->_flags & 0x20)) {
		game->drawMovement(ani->currMovement(), true, 0);
	} else if (ani->currStatics()) {
		Statics *statics = ani->currStatics();

		game->drawTexture(statics->getTexture(), ani->pivotX() - statics->_someX, ani->pivotY() - statics->_someY, 1, 0);
	}

	return true;
}

// AniObject_draw (4745C0)
void Scene::drawAni(AniObject *ani) {
	Core *game = activeCore();

	if (!game || !(ani->_flags & 4))
		return;

	Movement *movement = ani->currMovement();
	Statics *statics = ani->currStatics();
	const bool moving = movement && !(ani->_flags & 0x20);
	Phase *phase = moving ? movement->getPhase(movement->_curFrame) : statics;

	if (ani->_shadowsOn && phase && !_shadowFrames.empty()) {
		const Dims size = phase->getDimensions();

		if (size.x != 1 || size.y != 1) {
			const Common::Rect &box = phase->_rect;
			const Ngb *found = findShadow(box.width() + 15);

			if (found) {
				Ngb frame = *found;
				const int ngbWidth = frame.width();
				const int ngbHeight = frame.height();
				const int anchorX = phase->_someX;
				const int anchorY = phase->_someY;
				const Common::Point centre = moving ? phaseCentre(movement) : statics->getCenter();
				const int shadowX = ani->pivotX() - anchorX - ngbWidth / 2;
				int shadowY = box.bottom + ani->pivotY() - anchorY - ngbHeight / 2 - 3;

				if (ani->_id == 54 || ani->_id == 163 || ani->_id == 225)
					shadowY -= 4;

				if (ani->_shadowsOn != 1)
					shadowY = ani->_shadowsOn - ngbHeight / 2;

				frame.setOrigin(centre.x + shadowX - g_ngi->_sceneRect.left, shadowY);
				game->_ctx->setFadeRatio(kShadowRatio);
				game->_ctx->putNgbWithShadow(frame);
				game->_ctx->setFadeRatio(0.0f);
			}
		}
	}

	// a rotation is kept in the two high bits of the word at +44
	int angle = 0;
	const int16 encoded = ani->_encodedRotation;

	if (encoded & 0xC000)
		angle = encoded >= 0 ? (encoded ^ 0x4000) & 0xFFFF : -((encoded & 0xFFFF) ^ 0x8000);

	if (moving) {
		game->drawMovement(movement, false, angle);
	} else if (statics) {
		const int x = ani->pivotX() - statics->_someX;
		const int y = ani->pivotY() - statics->_someY;

		statics->getTexture()->_x = x;
		statics->getTexture()->_y = y;
		game->drawTexture(statics->getTexture(), x, y, 0, angle);
	}
}

// Scene_render (46B800)
void Scene::render(bool clear) {
	updateScrolling();
	drawContent(9999, 0, true);
	sortAnimations();

	for (uint i = 0; i < _renderableAnis.size(); i++)
		drawAniReflection(_renderableAnis[i]);

	int previous = -1;

	for (uint i = 0; i < _renderableAnis.size(); i++) {
		AniObject *ani = _renderableAnis[i];

		drawContent(static_cast<int>(ani->_z), previous, false);
		drawAni(ani);
		previous = static_cast<int>(ani->_z);
	}

	drawContent(-1, previous, false);
}

void Scene::draw() {
	render();
}

// PictureObject_hitTest: the picture at the position of its object
bool hitPicture(PictureObject *picture, int x, int y) {
	const int savedX = picture->_picture->_x;
	const int savedY = picture->_picture->_y;

	picture->_picture->_x = static_cast<int>(picture->_x);
	picture->_picture->_y = static_cast<int>(picture->_y);

	const bool hit = hitTexture(picture->_picture, x, y);

	picture->_picture->_x = savedX;
	picture->_picture->_y = savedY;

	return hit;
}

// Texture_getAOIdAtPixel (465F80)
int objectIdAt(Texture *texture, int x, int y) {
	const int tile = g_ngi->_pictureScale;
	const int column = x / tile;
	const int row = y / tile;
	const Dims size = texture->getDimensions();

	if (x < 0 || y < 0 || column >= (tile + size.x - 1) / tile || row >= (tile + size.y - 1) / tile)
		return 0;

	return static_cast<uint16>(texture->getPixelAtPosEx(column, row));
}

// Scene_getPictureObjectIdAtPos (469D70): the picture with the smallest priority wins
int Scene::pictureIdAt(int x, int y) {
	PictureObject *found = nullptr;

	for (uint i = 1; i < _pictureObjects.size(); i++) {
		PictureObject *picture = _pictureObjects[i];

		if (hitPicture(picture, x, y) && (!found || found->_z >= picture->_z))
			found = picture;
	}

	return found ? found->_id : 0;
}

// AniObject_getPixelAtPos (474AC0)
bool Scene::aniPixelAt(AniObject *ani, int x, int y, int &objectId) {
	Movement *movement = ani->currMovement();
	Statics *statics = ani->currStatics();
	Texture *texture = nullptr;
	Phase *phase = movement ? movement->getPhase(movement->_curFrame) : nullptr;

	if (movement)
		texture = phase ? phase->getTexture() : nullptr;
	else if (statics)
		texture = statics->getTexture();

	if (!texture)
		return false;

	const bool mirror = movement ? movement->_currMovement != nullptr : (statics->_id & 0x4000) != 0;
	int originX;
	int originY;

	if (movement) {
		originX = movement->pivotX() - (phase ? phase->_someX : 0);
		originY = movement->pivotY() - (phase ? phase->_someY : 0);
	} else {
		originX = ani->pivotX() - statics->_someX;
		originY = ani->pivotY() - statics->_someY;
	}

	int px = x - originX;
	const int py = y - originY;

	if (mirror && movement)
		px = texture->getDimensions().x - px;

	const int savedX = texture->_x;
	const int savedY = texture->_y;
	bool hit = false;

	texture->_x = 0;
	texture->_y = 0;

	if (hitTexture(texture, px, py)) {
		objectId = objectIdAt(texture, px, py);
		hit = true;
	}

	texture->_x = savedX;
	texture->_y = savedY;

	return hit;
}

// Scene_hitTest (45B910)
int Scene::hitTest(int x, int y, int *copyId) {
	int result = 0;
	int objectId = 0;
	int bestZ = 64000;
	const bool picturesOverAnis = picturesOverAnimations();

	if (copyId)
		*copyId = 0;

	// the animations from the one in front
	for (uint i = _renderableAnis.size(); i > 0; i--) {
		AniObject *ani = _renderableAnis[i - 1];

		if ((ani->_flags & 4) && aniPixelAt(ani, x, y, objectId)) {
			result = ani->_id;
			bestZ = ani->_z;

			if (copyId)
				*copyId = static_cast<uint16>(ani->_copyId);

			break;
		}
	}

	if (_pictureObjects.empty() || (result && !picturesOverAnis))
		return result;

	for (uint i = _pictureObjects.size(); i > 1; i--) {
		PictureObject *picture = _pictureObjects[i - 1];

		if (hitPicture(picture, x, y) && picture->_z < bestZ) {
			result = picture->_id;

			const int id = objectIdAt(picture->_picture, x - static_cast<int>(picture->_x), y - static_cast<int>(picture->_y));

			if (id)
				result = id;

			if (copyId)
				*copyId = 0;

			break;
		}
	}

	if (!result) {
		const int id = objectIdAt(_pictureObjects[0]->_picture, x, y);

		if (id)
			return id;
	}

	return result;
}

// Scene_clickHit (45B650)
int Scene::clickHit(int x, int y) {
	Core *game = activeCore();
	int result = 0;
	int objectId = 0;
	int bestZ = 64000;
	Message *message = nullptr;
	const bool picturesOverAnis = picturesOverAnimations();

	for (uint i = _renderableAnis.size(); i > 0; i--) {
		AniObject *ani = _renderableAnis[i - 1];

		if (!(ani->_flags & 4) || !aniPixelAt(ani, x, y, objectId))
			continue;

		result = ani->_id;
		bestZ = ani->_z;
		message = new Message(ani->_id, 2103, 0, 0, objectId & 0xFFFF, 1, 0, 0, 0);
		message->_param = ani->_copyId;
		break;
	}

	if (!_pictureObjects.empty() && (picturesOverAnis || !result)) {
		for (uint i = _pictureObjects.size(); i > 1; i--) {
			PictureObject *picture = _pictureObjects[i - 1];

			if (!hitPicture(picture, x, y) || (result && bestZ <= picture->_z))
				continue;

			result = picture->_id;
			bestZ = picture->_z;

			const int id = objectIdAt(picture->_picture, x - static_cast<int>(picture->_x), y - static_cast<int>(picture->_y));

			if (id)
				result = id;

			if (!picturesOverAnis)
				continue;

			if (message)
				message->_parentId = result;
			else
				message = new Message(result, 2103, 0, 0, result, 1, 0, 0, 0);

			message->_param = picture->_copyId;
		}

		if (!picturesOverAnis && result)
			message = new Message(result, 2103, 0, 0, result, 1, 0, 0, 0);

		if (!result) {
			const int id = objectIdAt(_pictureObjects[0]->_picture, x, y);

			if (id) {
				result = id;

				if (game)
					game->post(new Message(id, 2103, 0, 0, id, 1, 0, 0, 0));
			}
		}
	}

	if (message) {
		if (game)
			game->post(message);
		else
			delete message;
	}

	return result;
}

// Scene_findPictureObjectById (469E00)
PictureObject *Scene::pictureById(int id, int copyId) {
	for (uint i = 1; i < _pictureObjects.size(); i++) {
		if (_pictureObjects[i]->_id == id && _pictureObjects[i]->_copyId == copyId)
			return _pictureObjects[i];
	}

	return nullptr;
}

// Scene_getAniById (4771F0)
AniObject *Scene::aniById(int id, int copyId) {
	for (uint i = 0; i < _aniObjects.size(); i++) {
		if (_aniObjects[i]->_id == id && _aniObjects[i]->_copyId == copyId)
			return _aniObjects[i];
	}

	return nullptr;
}

// Scene_findMessageQueue (477230)
MessageQueue *Scene::queueById(int id) {
	for (uint i = 0; i < _messageQueues.size(); i++) {
		if (_messageQueues[i]->_id == id)
			return _messageQueues[i];
	}

	return nullptr;
}

// ScrollList_shift (42EBE0)
void shiftObjects(const Common::Array<VisibleObject *> &objects, int dx, int dy) {
	for (uint i = 0; i < objects.size(); i++)
		objects[i]->setPos(objects[i]->pivotX() - dx, objects[i]->pivotY() - dy);
}

// Scene_clearAniMovements (46B910)
void Scene::clearAniMovements() {
	for (uint i = 0; i < _aniObjects.size(); i++)
		_aniObjects[i]->setCurMovement(nullptr);
}

} // End of namespace Barmalei

} // End of namespace NGI
