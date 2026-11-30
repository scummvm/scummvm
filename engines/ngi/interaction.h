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

#ifndef NGI_INTERACTION_H
#define NGI_INTERACTION_H

#include "ngi/utils.h"

namespace NGI {

class GameObject;
class MessageQueue;
class AniObject;

int handleObjectInteraction(AniObject *subject, GameObject *object, int invId);
bool canInteractAny(GameObject *obj1, GameObject *obj2, int invId);


class Interact : public CObject {
 public:
	int16 _objectId;
	int16 _heroId;
	int16 _cursorObjectId;
	int16 _objectStaticId;
	int16 _heroStaticId;
	int _objectState1;
	int _objectState2;
	int _heroOffsetX;
	int _heroOffsetY;
	bool _heroMirror = false;
	MessageQueue *_messageQueue;
	int _sceneId;
	int _weight;
	uint _flags;
	Common::String _actionName;
	float _activity = 1.0f; // Android CInteract act: below 0.9999 the interaction cannot run (SET_ACTIVE_INTERACTION)

 public:
	Interact();
	~Interact() override;

	bool load(MfcArchive &file) override;
	bool canRun(GameObject *obj1, GameObject *obj2, int invId);
	bool isOverlapping(AniObject *subj, GameObject *obj);
	/** CInteract::GetObject: the object of the interaction, looked up in its scene */
	GameObject *getObject() const;
	/**
	 * CInteract::CanBeRunnedNow: active, the object is visible and in the static the interaction needs; with checkItem (CHelpItem::TryShow passes 1) the
	 * item of the cursor that the interaction needs must be in the inventory
	 */
	bool canBeRunNow(bool checkItem = false) const;
};

class InteractionController : public CObject {
	friend bool canInteractAny(GameObject *obj1, GameObject *obj2, int invId);

public:
	typedef ObList<Interact> InteractionList;
	bool _enabled;

 private:
	InteractionList _interactions;
	static bool compareInteractions(const Interact *i1, const Interact *i2);

 public:
	InteractionController() : _enabled(true) {}
	~InteractionController() override;

	bool load(MfcArchive &file) override;

	void addInteract(Interact *interaction) { _interactions.push_back(interaction); }
	void enable() { _enabled = true; }
	void disable() { _enabled = false; }

	void sortInteractions(int sceneId);

	/** CInteractionController::OnStartQueue (105C18) / OnStopQueue (105C30): flag +5 */
	void onStartQueue();
	void onStopQueue() { _queueRunning = false; }
	bool _queueRunning = false;

	bool handleInteraction(AniObject *subj, GameObject *obj, int invId);

	Interact *findInteraction(int obId, int obId2, int obId3);
	/** CInteractionController::FindInteraction(name, 0, 0): the first interaction with that name */
	Interact *findInteractionByName(const Common::String &name);

	// CInteractionController::SetActive: the first interaction with this name (in the scene and for the object,
	// when given) gets its activity set to act, or increased by add when add is not 0
	bool setActive(const Common::String &name, int sceneId, int objectId, float act, float add);

	/** CInteractionController::GetAllRunableInteractions: the interactions of the visible objects of the scene that can run now */
	void getAllRunnableInteractions(Scene *scene, Common::Array<Interact *> &result);
};

struct Entrance {
	int32 _sceneId;
	int32 _id;
	int32 _queueId;
	int32 _heroId;

	bool load(MfcArchive &file);
};

} // End of namespace NGI

#endif /* NGI_INTERACTION_H */
