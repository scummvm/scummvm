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

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/ngi32.h"
#include "ngi/ngiarchive.h"
#include "ngi/statics.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

namespace {

// the shade of the shadows and of the shaded pictures
const float kShadeRatio = 0.3f;

}

// Background_clampViewport (40E0C0): the bottom is tested against the right edge, as in the exe
void Scene::clampViewport() {
	if (_pictureObjects.empty())
		return;

	Common::Rect &view = g_ngi->_sceneRect;
	const Dims size = _pictureObjects[0]->_picture->getDimensions();
	int dx = 0;
	int dy = 0;

	if (view.left < 0)
		dx = -view.left;

	if (view.top < 0)
		dy = -view.top;

	if (size.x - 1 < view.right)
		dx = size.x - view.right - 1;

	if (size.y - 1 < view.bottom)
		dy = size.y - view.right - 1;

	view.translate(dx, dy);
}

void Scene::setView(int left, int top) {
	g_ngi->_sceneRect = Common::Rect(left, top, left + kScreenWidth - 1, top + kScreenHeight - 1);
	_x = 0;
	_y = 0;
	clampViewport();
}

// Background_updateScroll (40E170)
void Scene::updateScroll() {
	// the queue that waits for the scroll goes on when it is done (MessageQueue_update)
	if (_messageQueueId && !static_cast<int>(_x) && !static_cast<int>(_y)) {
		MessageQueue *queue = g_ngi->_globalMessageQueueList->getMessageQueueById(_messageQueueId);

		if (queue)
			queue->update();

		_messageQueueId = 0;
	}

	int scrollX = static_cast<int>(_x);
	int scrollY = static_cast<int>(_y);

	if (!scrollX && !scrollY) {
		clampViewport();
		return;
	}

	const int speed = g_ngi->_scrollSpeed;
	int dx = 0;
	int dy = 0;

	if (scrollX > 0) {
		dx = speed;
		scrollX -= speed;
	} else if (scrollX < 0) {
		dx = -speed;
		scrollX += speed;
	}

	if (scrollY > 0) {
		dy = speed;
		scrollY -= speed;
	}

	if (scrollY < 0) {
		dy -= speed;
		scrollY += speed;
	}

	_x = scrollX;
	_y = scrollY;

	g_ngi->_sceneRect.translate(dx, dy);
	clampViewport();
}

// Scene_reset (40F480)
void Scene::reset() {
	if (!_pictureObjects.empty()) {
		PictureObject *picture = _pictureObjects[0];

		picture->_x = 0;
		picture->_y = 0;
		picture->_z = 0;
		_x = 0;
		_y = 0;
		g_ngi->_sceneRect = Common::Rect(0, 0, kScreenWidth - 1, kScreenHeight - 1);
	}

	for (uint i = 0; i < _aniObjects.size(); i++)
		aniReset(_aniObjects[i]);

	if (_renderableAnis.empty()) {
		for (uint i = 0; i < _aniObjects.size(); i++)
			_renderableAnis.push_back(_aniObjects[i]);
	}
}

// the file of the shadows names the NGB frames of the library of the scene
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

// ShadowList_findSize (40E410): the width that is nearest, the first one when two are equally near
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

// AniObject_drawBackLayer (414080): the turned over picture of the object
bool Scene::drawBackLayer(AniObject *ani) {
	if (!(ani->_flags & 4) || !(ani->_flags & 0x10))
		return false;

	if (ani->currMovement())
		ani->currMovement()->draw(true, 0);
	else if (ani->currStatics())
		ani->currStatics()->render(-1, -1, 1, 0);

	return true;
}

// AniObject_drawShadow (413DB0): the shadow of the object, then the object
void Scene::drawShadow(AniObject *ani) {
	if (!(ani->_flags & 4))
		return;

	Movement *movement = ani->currMovement();
	Statics *statics = ani->currStatics();
	Phase *phase = movement ? movement->_curPhase : statics;
	const bool tiny = phase && phase->getDimensions().x == 1 && phase->getDimensions().y == 1;

	if (ani->_shadowsOn && !_shadowFrames.empty() && phase && !tiny) {
		const Common::Rect &box = phase->_rect;
		const Ngb *found = findShadow(box.width() + 15);

		if (found) {
			Ngb frame = *found;
			const int ngbWidth = frame.width();
			const int ngbHeight = frame.height();
			const Common::Point anchor = movement ? movement->getCurrDynamicPhaseXY() : statics->getSomeXY();
			const Common::Point center = movement ? movement->getCenter() : statics->getCenter();
			const int shadowX = ani->pivotX() - anchor.x - ngbWidth / 2;
			int shadowY = ani->pivotY() - ngbHeight / 2 - anchor.y + box.bottom - 3;

			if (ani->_id == 54 || ani->_id == 163 || ani->_id == 225)
				shadowY = ani->pivotY() - ngbHeight / 2 - anchor.y + box.bottom - 7;

			if (ani->_shadowsOn != 1)
				shadowY = ani->_shadowsOn - ngbHeight / 2;

			frame.setOrigin(center.x + shadowX - g_ngi->_sceneRect.left, shadowY);
			vrtPutNgb8(g_ngi->_backgroundSurface, frame, ngiGetFadeTable(kShadeRatio));
		}
	}

	if (movement)
		movement->draw(false, 0);
	else if (statics)
		statics->render(-1, -1, 0, 0);
}

void Scene::render(bool clear) {
	draw();
}

// Scene_draw (40F380): the pictures, the back layer of the objects, then the objects and shadows
void Scene::draw() {
	if (_palette.size)
		g_ngi->_globalPalette = &_palette;

	Loader *loader = static_cast<Loader *>(g_ngi->_gameLoader.get());

	if (!_pictureObjects.empty()) {
		// the pictures above the z of the last one are not drawn
		const int limit = static_cast<int>(_pictureObjects.back()->_z) + 1;

		updateScroll();

		for (uint i = 0; i < _pictureObjects.size(); i++) {
			if (static_cast<int>(_pictureObjects[i]->_z) >= limit)
				break;

			_pictureObjects[i]->_picture->render(_pictureObjects[i]->_x, _pictureObjects[i]->_y, 0, 0);
		}
	}

	if (loader->hoverObject())
		loader->hoverObject()->render(-1, -1, 0, 0);

	// AniObjectList_sortByZ: the larger z first, the equal ones keep their order
	sortRenderables(_renderableAnis);

	int backLayer = 0;

	for (uint i = 0; i < _renderableAnis.size(); i++)
		backLayer += drawBackLayer(_renderableAnis[i]) ? 1 : 0;

	if (backLayer && loader->backLayer())
		loader->backLayer()->render(-1, -1, 0, 0);

	for (uint i = 0; i < _renderableAnis.size(); i++)
		drawShadow(_renderableAnis[i]);
}

} // End of namespace Mdream

} // End of namespace NGI
