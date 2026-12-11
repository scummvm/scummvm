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


#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/xmlnode.h"
#include "ngi/zcontroller.h"

namespace NGI {

// CVisibleObject::Load and Unload (vtable slots 18 and 19)
static void loadVisible(GameObject *object) {
	if (PictureObject *picture = dynamic_cast<PictureObject *>(object))
		picture->load();
	else if (AniObject *ani = dynamic_cast<AniObject *>(object))
		ani->load();
}

static void unloadVisible(GameObject *object) {
	if (PictureObject *picture = dynamic_cast<PictureObject *>(object))
		picture->unload();
	else if (AniObject *ani = dynamic_cast<AniObject *>(object))
		ani->unload();
}

// CZController::CZController (12AE94)
ZController::ZController(Scene *scene, const XmlNode &node) : _scene(scene) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() != "ITEM")
			continue;

		Item item;
		const int id = ids.find(child.attrStr("id", ""));
		const char *sceneName = child.attrStr("IdScene", "");
		Scene *objectScene = _scene;
		if (*sceneName) // FindVis(scene id, id, 0)
			objectScene = g_ngi->findScene(ids.find(sceneName));
		item.object = objectScene ? objectScene->findVisibleObject(id, 0) : nullptr;
		if (!item.object) {
			// the original dereferences it
			warning("ZCONTROLLER: object %s is not in the scene", child.attrStr("id", ""));
			continue;
		}

		const float startY = child.attrFloat("startY", 0.0f);
		item.changeZ = child.attrBool("changeZ", false);
		item.changeY = child.attrBool("changeY", false);
		item.startY = startY;
		if (!item.changeY && startY == 0.0f) {
			// the bottom edge, with the textures loaded for the size
			loadVisible(item.object);
			item.startY = item.object->getPositionF().y + item.object->getSizeF().y;
			unloadVisible(item.object);
		}
		_items.push_back(item);
	}
}

void ZController::update() {
	for (Item &item : _items) {
		if (item.changeY)
			item.startY = item.object->getPositionF().y + item.object->getSizeF().y;
	}

	// bubble sort: the lower the bottom edge, the earlier the item
	bool swapped;
	do {
		swapped = false;
		for (uint i = 1; i < _items.size(); ++i) {
			if (_items[i - 1].startY < _items[i].startY) {
				SWAP(_items[i - 1], _items[i]);
				swapped = true;
			}
		}
	} while (swapped);

	if (_items.size() < 2)
		return;

	for (uint i = 0; i + 1 < _items.size(); ++i) {
		if (_items[i].changeZ)
			_items[i].object->_z = _items[i + 1].object->_z - 5;
	}
	const uint last = _items.size() - 1;
	if (_items[last].changeZ)
		_items[last].object->_z = _items[last - 1].object->_z + 5;
}

void ZController::renderDebug() const {
	Graphics::ManagedSurface &target = g_ngi->_backgroundSurface;
	const uint32 white = target.format.RGBToColor(255, 255, 255);
	for (const Item &item : _items) {
		const int x = static_cast<int>(item.object->getPositionF().x);
		target.fillRect(Common::Rect(x, item.startY, x + static_cast<int>(item.object->getSizeF().x), item.startY + 5), white);
	}
}

} // End of namespace NGI
