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

#include "common/algorithm.h"
#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/gameloader.h"
#include "ngi/xmlnode.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/tremble.h"

namespace NGI {

namespace Fullpipe {

namespace {

const int kAniTrembleEffect = 23132; // ANI_TREMBLE_EFFECT of the common scene
// objects whose interaction never makes them shake (CTremble::CheckInteraction)
const int kExcludedObjects[] = { 1588, 1265, 1038 };

} // End of anonymous namespace

// CTrembleItem::CTrembleItem (1A1BEC): the effect joins the scene at the bottom of the stack
TrembleItem::TrembleItem(VisibleObject *object, AniObject *effect, Vector2 offset) :
		_object(object), _effect(effect), _offsetX(offset.x), _offsetY(offset.y) {
	g_ngi->getSceneInStack(0)->addAni(_effect, false);
}

// CTrembleItem::~CTrembleItem (1A1C58): the effect leaves the scene at the bottom of the stack
TrembleItem::~TrembleItem() {
	if (!_effect)
		return;
	g_ngi->getSceneInStack(0)->removeAni(_effect);
	delete _effect;
}

// CTrembleItem::OnUpdate
void TrembleItem::update(uint32 elapsed, int itemCount) {
	if (!_effect)
		return;
	if (_delay == 0) {
		_delay = 2000;
		if (!_effect->currMovement() && !_effect->_movements.empty())
			_effect->startMovement(_effect->_movements[0]->_id, 0, -1);
		_effect->_flags |= 4;
	}

	if (!_effect->currMovement()) {
		_effect->_flags &= ~4;
		if (_delay <= 3999) {
			float speed = itemCount / 5.0f;
			if (speed > 1.0f)
				speed = 1.0f;
			_delay = static_cast<int>(_delay + elapsed * speed);
		}
	}

	_effect->update(elapsed);
}

// CTrembleItem::PreRender: the effect is drawn over the object, one layer behind it
void TrembleItem::preRender() {
	if (!_effect)
		return;
	const Vector2 center = _object->getCenterF();
	_effect->setCenterF(center.x + _offsetX, center.y + _offsetY);
	_effect->_z = _object->_z - 1;
}

Tremble::Tremble() {
}

Tremble::~Tremble() {
	for (TrembleItem *item : _items) {
		item->detach();
		delete item;
	}
	for (TrembleItem *item : _forgotten) {
		item->detach();
		delete item;
	}
}

// CTremble::CTremble (1A25B4): the tremble.xml part
bool Tremble::init(const Common::Path &path, const ObjectIdList &ids) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(path));
	if (!document)
		return false;

	// the originals are a std::set of ids and std::map with insert: the first entry of a key stays
	const XmlNode &trembles = *document->first();
	for (uint i = 0; i < trembles.childCount(); i++) {
		const XmlNode &node = trembles[i];
		const uint16 id = static_cast<uint16>(ids.find(node.attrStr("id", "")));
		if (node.name() == "INT_OBJ") {
			if (Common::find(_interactionObjects.begin(), _interactionObjects.end(), id) == _interactionObjects.end())
				_interactionObjects.push_back(id);
		} else if (node.name() == "VIS_OBJ") {
			if (Common::find(_visibleObjects.begin(), _visibleObjects.end(), id) == _visibleObjects.end())
				_visibleObjects.push_back(id);
			if (node.checkAttr("scene") && !_visibleScene.contains(id))
				_visibleScene[id] = ids.find(node.attrStr("scene", ""));
		}
		if (node.checkAttr("offset") && !_offsets.contains(id)) {
			const XmlVector2 offset = node.attrVector2("offset", 0, 0);
			Vector2 &value = _offsets[id];
			value.x = offset.x;
			value.y = offset.y;
		}
	}
	return true;
}

TrembleItem *Tremble::findItem(VisibleObject *object) const {
	for (TrembleItem *item : _items) {
		if (item->_object == object)
			return item;
	}
	return nullptr;
}

// CTremble::AddItem
TrembleItem *Tremble::addItem(VisibleObject *object) {
	Scene *common = g_ngi->findScene(SC_COMMON);
	AniObject *source = common ? common->findAniObjectById(kAniTrembleEffect, 0) : nullptr;
	if (!source) {
		warning("Tremble::addItem: ANI_TREMBLE_EFFECT is missing");
		return nullptr;
	}

	Vector2 offset = Vector2();
	if (_offsets.contains(object->_id))
		offset = _offsets[object->_id];
	debugC(2, kDebugSceneLogic, "Tremble::addItem: object %d (%s), offset %g, %g", object->_id, object->_title.c_str(), offset.x, offset.y);
	TrembleItem *item = new TrembleItem(object, new AniObject(source), offset);
	uint pos = 0;
	while (pos < _items.size() && _items[pos]->_object->_serial < object->_serial)
		pos++;
	_items.insert_at(pos, item);
	if (_current >= static_cast<int>(pos))
		_current++;
	return item;
}

// CTremble::RemoveItem
void Tremble::removeItem(TrembleItem *item) {
	for (uint i = 0; i < _items.size(); ++i) {
		if (_items[i] != item)
			continue;
		// the current item falls back to the first one
		if (_current == static_cast<int>(i))
			_current = 0;
		else if (_current > static_cast<int>(i))
			--_current;
		_items.remove_at(i);
		break;
	}
	delete item;
	if (_items.empty())
		_current = -1;
}

// CTremble::NextItem
void Tremble::nextItem() {
	if (_items.empty())
		return;
	_current = _current < 0 ? 0 : _current + 1;
	if (_current >= static_cast<int>(_items.size()))
		_current = 0;
	_items[_current]->setDelay(0);
}

// CTremble::CheckInteraction
bool Tremble::checkInteraction(Interact *interaction) const {
	bool result = false;
	if (interaction->_cursorObjectId == 0 && interaction->_messageQueue)
		result = interaction->_messageQueue->getCommandNumByType(kCmdAddInvItem) != -1;

	const VisibleObject *object = interaction->getObject();
	const int id = object ? object->_id : 0;
	for (int excluded : kExcludedObjects) {
		if (id == excluded)
			result = false;
	}
	if (interaction->_actionName == "INT_409" || interaction->_actionName == "INT_362A")
		result = true;

	for (uint16 listed : _interactionObjects) {
		if (listed == id)
			return true;
	}
	return result;
}

// CTremble::CheckObject
bool Tremble::checkObject(VisibleObject *object, int sceneId) const {
	bool visible = false;
	if (object->_flags & 4) {
		for (uint16 listed : _visibleObjects) {
			if (listed == object->_id)
				visible = true;
		}
	}
	if (_visibleScene.contains(object->_id))
		return sceneId == _visibleScene[object->_id] && visible;
	return visible;
}

// CTremble::RepopulateItems
void Tremble::repopulateItems() {
	Scene *scene = g_ngi->getSceneInStack(0);
	if (!scene || !g_ngi->_gameLoader || !getGameLoaderInteractionController())
		return;

	debugC(5, kDebugSceneLogic, "Tremble::repopulateItems: scene %d, %u int objects, %u vis objects", scene->_sceneId, _interactionObjects.size(), _visibleObjects.size());

	getGameLoaderInteractionController()->getAllRunnableInteractions(scene, _interactions);

	// an item with no interaction and no listed object goes away, one per call
	for (TrembleItem *item : _items) {
		bool noInteraction = true;
		for (Interact *interaction : _interactions) {
			if (interaction->getObject() == item->_object && checkInteraction(interaction)) {
				noInteraction = false;
				break;
			}
		}
		if (!checkObject(item->_object, scene->_sceneId) && noInteraction) {
			removeItem(item);
			break;
		}
	}

	for (Interact *interaction : _interactions) {
		VisibleObject *object = interaction->getObject();
		if (object && checkInteraction(interaction) && !findItem(object))
			addItem(object);
	}

	const Common::Array<VisibleObject *> objects = scene->_renderables;
	for (VisibleObject *object : objects) {
		if (checkObject(object, scene->_sceneId) && !findItem(object))
			addItem(object);
	}
}

// CTremble::OnUpdate
void Tremble::onUpdate(uint32 elapsed, bool idle) {
	repopulateItems();

	if (idle && (_current < 0 || !_items[_current]->isVisible()))
		nextItem();

	for (uint i = 0; i < _items.size(); ++i)
		_items[i]->update(elapsed, _items.size());
}

// CTremble::OnHide
void Tremble::onHide() {
	for (TrembleItem *item : _items)
		delete item;
	_items.clear();
	_current = -1;
	_interactions.clear();
}

// CTremble::CleanXml (1A1D10): the map is emptied without freeing the items, +8 is cleared
void Tremble::cleanXml() {
	for (TrembleItem *item : _items)
		_forgotten.push_back(item);
	_items.clear();
	_current = -1; // the original keeps the iterator (+152) of the freed nodes
	_interactions.clear();
}

void Tremble::preRender() {
	for (TrembleItem *item : _items)
		item->preRender();
}

void Tremble::postRender() {
	for (TrembleItem *item : _items)
		item->postRender();
}

} // End of namespace Fullpipe

} // End of namespace NGI
