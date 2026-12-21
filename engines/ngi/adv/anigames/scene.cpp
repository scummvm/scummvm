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
#include "ngi/adv/anigames/core.h"
#include "ngi/adv/anigames/scene.h"

namespace NGI {

namespace AniGames {

// Scene_ctorFromArchive (1002A560), AniObject_ctorFromArchive (10036630)
bool Scene::load(MfcArchive &file) {
	if (!Barmalei::Scene::load(file))
		return false;

	Core *game = core();

	for (uint i = 0; i < _aniObjects.size(); i++) {
		if (game && !game->_palettes.load(_libHandle.get(), _aniObjects[i]->_id))
			warning("Scene::load: no palette %s for the animation %d", Palettes::fileName(_aniObjects[i]->_id).c_str(), _aniObjects[i]->_id);
	}

	return true;
}

// PictureObject_draw (10027860)
void Scene::drawPicture(PictureObject *picture) {
	Core *game = core();
	Texture *texture = picture->_picture;
	const int x = static_cast<int>(picture->_x);
	const int y = static_cast<int>(picture->_y);
	const float scale = picture->_scaleX;

	texture->_x = x;
	texture->_y = y;

	if (picture->_flags & 1)
		game->drawTexture(texture, x, y, 2, 0);
	else if (scale == 1.0f)
		game->drawTexture(texture, x, y, 0, 0);
	else
		game->putScaled(texture->getPixelData(), x, y, false, scale);
}

// Scene_drawContent (10029750)
void Scene::drawContent(int minPriority, int maxPriority, bool grid) {
	Core *game = core();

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

		int column = left / cell.x;
		const int cellRow = top / cell.y;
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

		// a background that wraps: the picture moves into the period of the view
		PictureObject *first = _pictureObjects[0];

		if ((first->_flags & 2) && first->_picture->getDimensions().x) {
			const int period = first->_picture->getDimensions().x;
			const int shown = view.left / period;
			const int offset = static_cast<int>(picture->_x) % period;

			if (offset + size.x >= view.left % period)
				picture->_x = offset + shown * period;
			else
				picture->_x = offset + period * (shown + 1);
		}

		drawPicture(picture);

		// PictureObject_setPosition: x and y of the object
		auto place = [&](int px, int py) {
			picture->_x = px;
			picture->_y = py;
		};

		if (picture->_flags & 2) {
			if (x > view.left) {
				place(x - size.x, y);
				drawPicture(picture);
				x = size.x + static_cast<int>(picture->_x);
				place(x, y);
			}

			if (x + size.x < view.right) {
				const int next = x + size.x;

				place(next, y);
				drawPicture(picture);
				x = next - size.x;
				place(x, y);
			}
		}

		if (picture->_flags & 4) {
			if (y > view.top) {
				place(x, y - size.y);
				drawPicture(picture);
				y = size.y + static_cast<int>(picture->_y);
				place(x, y);
			}

			const int below = size.y + y;

			if (below < view.bottom) {
				place(x, below);
				drawPicture(picture);
				place(x, below - size.y);
			}
		}
	}
}

// AniObject_draw2 (10039080)
bool Scene::drawAniReflection(AniObject *ani) {
	Core *game = core();

	if (!game || !(ani->_flags & 4) || !(ani->_flags & 0x10))
		return false;

	game->_owner = ani;

	if (ani->currMovement()) {
		game->drawMovement(ani->currMovement(), true, 0);
	} else if (Statics *statics = ani->currStatics()) {
		game->drawTexture(statics->getTexture(), ani->pivotX() - statics->_someX, ani->pivotY() - statics->_someY, 1, 0);
	}

	game->_owner = nullptr;

	return true;
}

// AniObject_draw (10038B90)
void Scene::drawAni(AniObject *ani) {
	Core *game = core();

	if (!game || !(ani->_flags & 4))
		return;

	Movement *movement = ani->currMovement();
	Statics *statics = ani->currStatics();
	const bool moving = movement && !(ani->_flags & 0x20);
	Phase *phase = moving ? movement->getPhase(movement->_curFrame) : statics;

	// the shadow of the object is put with vrtPutNgbWithShadow, the 2002 Ngi32 stops there
	if (ani->_shadowsOn && phase) {
		const Dims size = phase->getDimensions();

		if ((size.x != 1 || size.y != 1) && findShadow(phase->_rect.width() + 15))
			vrtPutNgbWithShadow16();
	}

	// a rotation is kept in the two high bits of the word at +44
	int angle = 0;
	const int16 encoded = ani->_encodedRotation;

	if (encoded & 0xC000)
		angle = encoded >= 0 ? (encoded ^ 0x4000) & 0xFFFF : -((encoded & 0xFFFF) ^ 0x8000);

	// the palette and the scale of the pictures are the ones of the owner
	game->_owner = ani;

	if (moving) {
		game->drawMovement(movement, false, angle);
	} else if (statics) {
		const float scale = static_cast<float>(ani->_scale);
		const int x = ani->pivotX() - static_cast<int>(static_cast<double>(statics->_someX) * scale);
		const int y = ani->pivotY() - static_cast<int>(static_cast<double>(statics->_someY) * scale);

		statics->getTexture()->_x = x;
		statics->getTexture()->_y = y;
		game->drawTexture(statics->getTexture(), x, y, 0, angle);
	}

	game->_owner = nullptr;
}

void Scene::draw() {
	render();
	core()->presentDrawn();
}

} // End of namespace AniGames

} // End of namespace NGI
