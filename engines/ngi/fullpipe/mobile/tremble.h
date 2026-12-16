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


#ifndef NGI_TREMBLE_H
#define NGI_TREMBLE_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/rect.h"

#include "ngi/vector2.h"

namespace NGI {

class AniObject;
class VisibleObject;
class Interact;
class ObjectIdList;
class Scene;

namespace Fullpipe {


/** CTrembleItem: the shaking effect of one object (an ANI_TREMBLE_EFFECT copy over it) */
class TrembleItem {
public:
	TrembleItem(VisibleObject *object, AniObject *effect, Vector2 offset);
	~TrembleItem();

	/** the scene lists the effect (Scene::addAni): forget it when the scenes may be gone */
	void detach() { _effect = nullptr; }
	void setDelay(int delay) { _delay = delay; }
	/** CTrembleItem::IsVisible (1A1A0C): until 4000 ms, a signed test */
	bool isVisible() const { return _delay <= 3999; }
	void update(uint32 elapsed, int itemCount);
	void preRender();
	void postRender() {}

	VisibleObject *_object;

private:
	AniObject *_effect;
	int _delay = 4000;
	float _offsetX;
	float _offsetY;
};

/** CTremble (tutorial hint: tap what can be taken): objects with an item interaction and those of
    tremble.xml (INT_OBJ / VIS_OBJ: id, scene, offset) shake one after another */
class Tremble {
public:
	Tremble();
	~Tremble();

	bool init(const Common::Path &path, const ObjectIdList &ids);

	/** CFPController::OnUpdate; idle: no tutorial is shown and the hero can be moved */
	void onUpdate(uint32 elapsed, bool idle);
	/** CFPController::OnHide: forgets the items of the scene that is left */
	void onHide();
	/** CTremble::CleanXml (1A1D10): the items are dropped from the map, not freed */
	void cleanXml();
	/** CFPController::OnRenderBottom / OnRenderTop */
	void preRender();
	void postRender();

	// the XML data
	Common::Array<uint16> _interactionObjects; // INT_OBJ: always shake
	Common::Array<uint16> _visibleObjects;     // VIS_OBJ: shake while visible
	Common::HashMap<uint16, int> _visibleScene; // VIS_OBJ scene
	Common::HashMap<uint16, Vector2> _offsets;

private:
	Common::Array<TrembleItem *> _items; // +128, a std::map by object address, here by creation order
	Common::Array<TrembleItem *> _forgotten; // what CleanXml dropped (leaked by the original), freed at the end
	int _current = -1;
	Common::Array<Interact *> _interactions;

	TrembleItem *findItem(VisibleObject *object) const;
	TrembleItem *addItem(VisibleObject *object);
	void removeItem(TrembleItem *item);
	void nextItem();
	bool checkInteraction(Interact *interaction) const;
	bool checkObject(VisibleObject *object, int sceneId) const;
	void repopulateItems();
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_TREMBLE_H
