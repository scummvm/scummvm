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
#include "common/formats/xmlparser.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/gameloader.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/tremble.h"

namespace NGI {

namespace {

const int kAniTrembleEffect = 23132; // ANI_TREMBLE_EFFECT of the common scene
// objects whose interaction never makes them shake (CTremble::CheckInteraction)
const int kExcludedObjects[] = { 1588, 1265, 1038 };

class TrembleParser : public Common::XMLParser {
public:
	explicit TrembleParser(Tremble &tremble, const ObjectIdList &ids) : _tremble(tremble), _ids(ids) {}

private:
	Tremble &_tremble;
	const ObjectIdList &_ids;

	CUSTOM_XML_PARSER(TrembleParser) {
		XML_KEY(TREMBLES)
			XML_KEY(INT_OBJ)
				XML_PROP(id, true)
				XML_PROP(scene, false)
				XML_PROP(offset, false)
			KEY_END()
			XML_KEY(VIS_OBJ)
				XML_PROP(id, true)
				XML_PROP(scene, false)
				XML_PROP(offset, false)
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_TREMBLES(ParserNode *) { return true; }
	bool parserCallback_INT_OBJ(ParserNode *node) { return add(node, _tremble._interactionObjects); }

	// CTremble::CTremble: a VIS_OBJ with a scene only shakes in that scene
	bool parserCallback_VIS_OBJ(ParserNode *node) {
		uint32 id = 0;
		if (node->values.contains("scene") && _ids.findId(node->values["id"], id)) {
			uint32 scene;
			if (_ids.findId(node->values["scene"], scene))
				_tremble._visibleScene[static_cast<uint16>(id)] = scene;
		}
		return add(node, _tremble._visibleObjects);
	}

	bool add(ParserNode *node, Common::Array<uint16> &list) {
		uint32 id;
		if (!_ids.findId(node->values["id"], id))
			return parserError("Unknown tremble object " + node->values["id"]);
		list.push_back(static_cast<uint16>(id));
		if (node->values.contains("offset")) {
			float x = 0;
			float y = 0;
			sscanf(node->values["offset"].c_str(), "%f %f", &x, &y);
			_tremble._offsets[static_cast<uint16>(id)] = Common::Point(static_cast<int>(x), static_cast<int>(y));
		}
		return true;
	}
};

} // End of anonymous namespace

TrembleItem::TrembleItem(Scene &scene, GameObject *object, AniObject *effect, int offsetX, int offsetY) :
		_object(object), _scene(scene), _effect(effect), _offsetX(offsetX), _offsetY(offsetY) {
	_scene.addAni(_effect, false);
}

TrembleItem::~TrembleItem() {
	if (!_effect)
		return;
	_scene.removeAni(_effect);
	delete _effect;
}

// CTrembleItem::OnUpdate
void TrembleItem::update(uint32 elapsed, int itemCount) {
	if (!_effect)
		return;
	if (_delay == 0) {
		_delay = 2000;
		if (!_effect->_movement && !_effect->_movements.empty())
			_effect->startMovement(_effect->_movements[0]->_id, 0, -1);
		_effect->_flags |= 4;
	}

	if (!_effect->_movement) {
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
	_effect->setCenterF(center.x + (float)_offsetX, center.y + (float)_offsetY);
	_effect->_z = _object->_z - 1;
}

Tremble::Tremble() {
}

Tremble::~Tremble() {
	for (TrembleItem *item : _items) {
		item->detach();
		delete item;
	}
}

bool Tremble::init(const Common::Path &path, const ObjectIdList &ids) {
	TrembleParser parser(*this, ids);
	return parser.loadFile(path) && parser.parse();
}

TrembleItem *Tremble::findItem(GameObject *object) const {
	for (TrembleItem *item : _items) {
		if (item->_object == object)
			return item;
	}
	return nullptr;
}

// CTremble::AddItem
TrembleItem *Tremble::addItem(GameObject *object) {
	Scene *scene = g_ngi->_currentScene;
	Scene *common = g_ngi->findScene(SC_COMMON);
	AniObject *source = common ? common->findAniObjectById(kAniTrembleEffect, 0) : nullptr;
	if (!scene || !source) {
		warning("Tremble::addItem: ANI_TREMBLE_EFFECT is missing");
		return nullptr;
	}

	Common::Point offset;
	if (_offsets.contains(object->_id))
		offset = _offsets[object->_id];
	debugC(2, kDebugSceneLogic, "Tremble::addItem: object %d (%s), offset %d, %d", object->_id, object->_title.c_str(), offset.x, offset.y);
	TrembleItem *item = new TrembleItem(*scene, object, new AniObject(source), offset.x, offset.y);
	_items.push_back(item);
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

	const GameObject *object = interaction->getObject();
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
bool Tremble::checkObject(GameObject *object, int sceneId) const {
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
	Scene *scene = g_ngi->_currentScene;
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
		GameObject *object = interaction->getObject();
		if (object && checkInteraction(interaction) && !findItem(object))
			addItem(object);
	}

	Common::Array<GameObject *> objects;
	for (PictureObject *picture : scene->_pictureObjects)
		objects.push_back(picture);
	for (AniObject *ani : scene->_renderableAnis)
		objects.push_back(ani);
	for (GameObject *object : objects) {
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

void Tremble::preRender() {
	for (TrembleItem *item : _items)
		item->preRender();
}

void Tremble::postRender() {
	for (TrembleItem *item : _items)
		item->postRender();
}

} // End of namespace NGI
