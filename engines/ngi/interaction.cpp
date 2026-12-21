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
#include "ngi/input.h"

#include "ngi/interaction.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/inventory.h"
#include "ngi/gameloader.h"
#include "ngi/statics.h"
#include "ngi/motion.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"

namespace NGI {

int handleObjectInteraction(AniObject *subject, VisibleObject *object, int invId) {
	return getGameLoaderInteractionController()->handleInteraction(subject, object, invId);
}

bool canInteractAny(VisibleObject *obj1, VisibleObject *obj2, int invId) {
	int sceneId = 0;

	if (g_ngi->_currentScene)
		sceneId = g_ngi->_currentScene->_sceneId;

	InteractionController *intC = getGameLoaderInteractionController();

	if (g_ngi->_gameVersion >= 201501) {
		// no counterpart in the original: the interactions of the object are looked up by key like
		// FindInteraction does, CanRun decides (D56, goes away with D02)
		if (!obj2)
			return false;
		ObjectInteractions *entry = intC->findObjectInteractions(sceneId, (uint16)obj2->_id | (obj2->_copyId << 16));
		if (!entry)
			return false;
		for (Interact *interact : entry->_interacts) {
			if (interact->canRun())
				return true;
		}
		return false;
	}

	for (InteractionController::InteractionList::iterator i = intC->_interactions.begin(); i != intC->_interactions.end(); ++i) {
		Interact *intr = *i;

		if (intr->_sceneId > 0 && intr->_sceneId != sceneId) {
			// the Windows list is sorted by scene, the Android interactions are looked up by scene
			if (g_ngi->usesXMLProject())
				continue;
			break;
		}

		if (invId == -3) {
			invId = g_ngi->usesXMLProject() ? g_ngi->_inputController->getObjectId() : getGameLoaderInventory()->getSelectedItemId();
		}
		if (intr->canRun(obj1, obj2, invId))
			return true;
	}
	return false;
}

InteractionController::~InteractionController() {
	Common::for_each(_interactions.begin(), _interactions.end(), Common::DefaultDeleter<Interact>());
	removeMessageHandler(124, -1);
}

// CInteractionController::AddInteract(CXmlNode &, CScene *) (107BFC)
void InteractionController::addInteract(const XmlNode &node, Scene *scene) {
	addInteract(new Interact(scene, node, _cursor));
}

// CInteractionController::AddInteract(CInteract *) (107988)
void InteractionController::addInteract(Interact *interaction) {
	_interactions.push_back(interaction);
	if (g_ngi->_gameVersion < 201501)
		return;

	uint sceneIndex = 0;
	while (sceneIndex < _scenes.size() && (uint)_scenes[sceneIndex]._sceneId < (uint)interaction->getSceneId())
		sceneIndex++;
	if (sceneIndex == _scenes.size() || _scenes[sceneIndex]._sceneId != interaction->getSceneId()) {
		SceneInteractions entry;
		entry._sceneId = interaction->getSceneId();
		_scenes.insert_at(sceneIndex, entry);
	}
	Common::Array<ObjectInteractions> &objects = _scenes[sceneIndex]._objects;
	const int key = interaction->getObjectId();
	uint objectIndex = 0;
	while (objectIndex < objects.size() && (uint)objects[objectIndex]._key < (uint)key)
		objectIndex++;
	if (objectIndex == objects.size() || objects[objectIndex]._key != key) {
		ObjectInteractions entry;
		entry._key = key;
		objects.insert_at(objectIndex, entry);
	}
	objects[objectIndex]._interacts.push_back(interaction);
}

SceneInteractions *InteractionController::findSceneInteractions(int sceneId) {
	for (uint i = 0; i < _scenes.size(); i++) {
		if (_scenes[i]._sceneId == sceneId)
			return &_scenes[i];
	}
	return nullptr;
}

ObjectInteractions *InteractionController::findObjectInteractions(int sceneId, int objectKey) {
	SceneInteractions *scene = findSceneInteractions(sceneId);
	if (!scene)
		return nullptr;
	for (uint i = 0; i < scene->_objects.size(); i++) {
		if (scene->_objects[i]._key == objectKey)
			return &scene->_objects[i];
	}
	return nullptr;
}

bool InteractionController::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "InteractionController::load()");

	return _interactions.load(file);
}

int static_compSceneId = 0;

bool InteractionController::compareInteractions(const Interact *i1, const Interact *i2) {
	if (i2->_sceneId < i1->_sceneId) {
		if (i1->_sceneId != static_compSceneId)
			return false;
	}
	if (i2->_sceneId != i1->_sceneId) {
		if (i1->_sceneId > 0 && i2->_sceneId == static_compSceneId)
			return false;
		if (i2->_sceneId != i1->_sceneId)
			return true;
	}
	if (i2->_cursorObjectId == -1)
		return true;

	if (i1->_cursorObjectId == i2->_cursorObjectId)
		return true;

	if (i1->_cursorObjectId == -1 || i1->_cursorObjectId == -2)
		return false;

	return true;
}

// CInteractionController::OnStartQueue (105C18)
void InteractionController::onStartQueue() {
	if (!_snapshotTaken && g_ngi->_gameVersion >= 201501)
		saveXml(true);
	_snapshotTaken = true;
}

void InteractionController::sortInteractions(int sceneId) {
	static_compSceneId = sceneId;

	if (g_ngi->_gameVersion >= 201501) {
		Common::sort(_interactions.begin(), _interactions.end(), InteractionController::compareInteractions);
		return;
	}

	// InteractionController_sortInteractions (453710): a stable bubble sort of a copy
	Common::Array<Interact *> sorted;
	for (Interact *interact : _interactions)
		sorted.push_back(interact);

	bool swapped;
	do {
		swapped = false;

		for (uint i = 0; i + 1 < sorted.size(); i++) {
			if (!compareInteractions(sorted[i], sorted[i + 1])) {
				SWAP(sorted[i], sorted[i + 1]);
				swapped = true;
			}
		}
	} while (swapped);

	_interactions.clear();
	for (Interact *interact : sorted)
		_interactions.push_back(interact);
}

bool InteractionController::handleInteraction(AniObject *subj, VisibleObject *obj, int invId) {
	if (g_ngi->_gameVersion >= 201501) {
		// original: FindInteraction(objects) in the stacked scene, then TryStartInteract (GO_MCTL walk)
		if (!obj)
			return false;
		Common::Array<VisibleObject *> objects;
		objects.push_back(obj);
		Interact *interact = findInteraction(objects);
		return interact && tryStartInteract(g_ngi->getSceneInStack(0), interact);
	}
	if (subj) {
		if (!subj->isIdle() || (subj->_flags & 0x100))
			return false;
	}

	if (!_interactions.size())
		return false;

	Interact *inter = nullptr;
	Interact *previnter = nullptr;
	int dur = 0;
	int mindur = 0xFFFF;

	MessageQueue *mq;
	Command *ex;

	for (InteractionList::iterator i = _interactions.begin(); i != _interactions.end(); ++i) {
		Interact *cinter = *i;

		if (!cinter->canRun(subj, obj, invId))
			continue;

		if ((inter || cinter->_heroId) && (!obj || cinter->_cursorObjectId != obj->_id)) {
			if (cinter->_messageQueue)
				cinter->_messageQueue->calcDuration(subj);

			debugC(5, kDebugInteractions, "Interact: %s", transCyrillic(cinter->_actionName));

			PicAniInfo aniInfo;

			obj->getPicAniInfo(aniInfo);

			if (cinter->_objectStaticId && obj->_objtype == kObjTypeStaticANIObject) {
				AniObject *ani = static_cast<AniObject *>(obj);
				ani->_messageQueueId = 0;
				ani->setStatic(cinter->_objectStaticId);
			}
			int xpos = cinter->_heroOffsetX + obj->pivotX();
			int ypos = cinter->_heroOffsetY + obj->pivotY();

			obj->setPicAniInfo(aniInfo);

			if (abs(xpos - subj->pivotX()) > 1 || abs(ypos - subj->pivotY()) > 1) {
				debugC(0, kDebugPathfinding, "Calling makeQueue() at [%d, %d]", xpos, ypos);
				mq = getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId)->makeQueue(subj, xpos, ypos, 1, cinter->_heroStaticId, cinter->_heroMirror);
				if (mq) {
					dur = mq->calcDuration(subj);
					delete mq;
				} else {
					dur = 0x10000;
				}
				inter = previnter;
			} else {
				dur = 0;
			}
			if (dur < mindur) {
				inter = cinter;
				mindur = dur;
				previnter = cinter;
			}
		} else {
			inter = cinter;
			break;
		}
	}

	if (!inter)
		return false;

	if (!inter->_heroId) {
		if (obj->_objtype == kObjTypeStaticANIObject) {
			AniObject *ani = static_cast<AniObject *>(obj);

			// InteractionController_handleInteraction (452790): the object must be idle in any case
			if (!ani->isIdle())
				return false;

			if (ani->_flags & 0x100)
				return false;

			if (inter->_objectStaticId != 0 && (inter->_flags & 1)) {
				if (ani->currMovement() || ani->currStatics() == nullptr || ani->currStatics()->_id != inter->_objectStaticId) {
					mq = ani->moveToStatic(inter->_objectStaticId);
					if (!mq)
						return false;

					ex = new Command((subj ? subj->_id : 0), kCmdObjectInteraction, 0, 0, 0, 0, 1, 0, 0, 0);
					ex->_x = obj->_id;
					ex->_y = obj->_copyId;
					ex->_param = subj ? subj->_copyId : 0;
					ex->_excFlags = 3;
					ex->_z = (obj->_objtype != kObjTypePictureObject);
					ex->_invId = invId;
					mq->addCommandToEnd(ex);

					if (mq->_isFinished) {
						mq->_isFinished = 0;
						ani->setQueue(mq);
					}

					return true;
				} else {
					if (ani->getMessageQueue())
						ani->setQueue(nullptr);
				}
			}
		}

		if (inter->_messageQueue) {
			mq = new MessageQueue(inter->_messageQueue, 0, 1);
			mq->setObjectCopyForId(obj->_id, -1, obj->_copyId);

			if (!mq->run(nullptr))
				return false;
		}

		return true;
	}

	if (obj && !subj)
		return true;

	if (!obj || inter->_cursorObjectId == obj->_id) {
		if (subj) {
			if (inter->_messageQueue) {
				if (subj->isIdle()) {
					mq = new MessageQueue(inter->_messageQueue, 0, 1);

					if (!mq->run(subj)) {
						delete mq;

						return false;
					}
				}
			}
		}
		return true;
	}

	if (inter->isOverlapping(subj, obj)) {
		if (obj->_objtype == kObjTypeStaticANIObject) {
			AniObject *ani = static_cast<AniObject *>(obj);

			ani->setQueue(nullptr);

			if (inter->_objectStaticId)
				ani->setStatic(inter->_objectStaticId);

			if (!(inter->_flags & 0x10000))
				obj->_flags |= 0x80;
		}

		if (!inter->_messageQueue)
			return false;

		subj->setPos(inter->_heroOffsetX + obj->pivotX(), inter->_heroOffsetY + obj->pivotY());

		mq = new MessageQueue(inter->_messageQueue, 0, 1);
		mq->setObjectCopyForId(obj->_id, -1, obj->_copyId);
		mq->_objectFlags |= 1;

		if (!(inter->_flags & 0x10000)) {
			ex = new Command(obj->_id, kCmdSetFlags, 0x80, 0, 0, 0, 1, 0, 0, 0);
			ex->_param = obj->_copyId;
			ex->_z = 0x80;
			ex->_messageNum = 0;
			ex->_excFlags = 3;
			mq->addCommandToEnd(ex);
		}

		ex = new Command(obj->_id, kCmdSetFlags, 0x100, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = obj->_copyId;
		ex->_z = 0x100;
		ex->_messageNum = 0;
		ex->_excFlags = 3;
		mq->addCommandToEnd(ex);

		ex = new Command(subj->_id, kCmdSetFlags, 0x100, 0, 0, 0, 1, 0, 0, 0);
		ex->_param = subj->_copyId;
		ex->_z = 0x100;
		ex->_messageNum = 0;
		ex->_excFlags = 3;
		mq->addCommandToEnd(ex);

		ex = new Command(subj->_id, kCmdMessage, kMsgResetDest, 0, 0, 0, 1, 0, 0, 0);
		ex->_excFlags |= 3;
		ex->_param = 0;
		mq->addCommandToEnd(ex);

		if (!mq->run(subj)) {
			delete mq;

			return false;
		}

		subj->_flags |= 0x100;
		obj->_flags |= 0x100;
	} else {
		bool someFlag = false;
		PicAniInfo aniInfo;

		obj->getPicAniInfo(aniInfo);

		if (obj->_objtype == kObjTypeStaticANIObject && inter->_objectStaticId) {
			AniObject *ani = static_cast<AniObject *>(obj);

			ani->_messageQueueId = 0;
			ani->setStatic(inter->_objectStaticId);
		}

		int xpos = inter->_heroOffsetX + obj->pivotX();
		int ypos = inter->_heroOffsetY + obj->pivotY();

		obj->setPicAniInfo(aniInfo);

		if (abs(xpos - subj->pivotX()) > 1 || abs(ypos - subj->pivotY()) > 1
				|| (inter->_heroStaticId != 0 && (subj->currStatics() == nullptr || subj->currStatics()->_id != inter->_heroStaticId))) {
			mq = getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId)->startMove(subj, xpos, ypos, 1, inter->_heroStaticId, inter->_heroMirror);

			if (!mq)
				return false;

			ex = new Command(subj->_id, kCmdObjectInteraction, 0, 0, 0, 0, 1, 0, 0, 0);
			ex->_x = obj->_id;
			ex->_y = obj->_copyId;
			ex->_param = subj->_copyId;
			ex->_excFlags = 3;
			ex->_invId = invId;
			ex->_z = (obj->_objtype != kObjTypePictureObject);
			mq->addCommandToEnd(ex);

			someFlag = true;

			ex = new Command(subj->_id, kCmdMessage, kMsgResetDest, 0, 0, 0, 1, 0, 0, 0);
			ex->_x = xpos;
			ex->_y = ypos;
			ex->_excFlags |= 3;
			ex->_param = 6;
			ex->_z = obj->_id;
			ex->_invId = obj->_copyId;
			ex->postMessage();
		}

		if (!inter->_objectStaticId || !(inter->_flags & 1))
			return true;

		if (obj->_objtype != kObjTypeStaticANIObject)
			return false;

		AniObject *ani = static_cast<AniObject *>(obj);

		if (!ani->isIdle())
			return false;

		if (ani->getMessageQueue())
			ani->setQueue(nullptr);

		if (!ani->currStatics() || ani->currStatics()->_id != inter->_objectStaticId || ani->currMovement()) {
			mq = ani->moveToStatic(inter->_objectStaticId);

			if (!mq)
				return false;

			if (someFlag) {
				if (!(inter->_flags & 0x10000)) {
					if (mq->_isFinished) {
						ani->_flags |= 0x80u;
					} else {
						ex = new Command(ani->_id, kCmdSetFlags, 0x80, 0, 0, 0, 1, 0, 0, 0);
						ex->_z = 0x80;
						ex->_param = ani->_copyId;
						ex->_excFlags = 3;
						mq->addCommandToEnd(ex);
					}
				}
				ex = new Command(ani->_id, kCmdSetFlags, 0x100, 0, 0, 0, 1, 0, 0, 0);
				ex->_param = ani->_copyId;
				ex->_z = 0x100;
				ex->_excFlags = 3;
				mq->addCommandToEnd(ex);
			} else {
				ex = new Command(subj->_id, kCmdObjectInteraction, 0, 0, 0, 0, 1, 0, 0, 0);
				ex->_x = ani->_id;
				ex->_y = ani->_copyId;
				ex->_param = subj->_copyId;
				ex->_excFlags = 2;
				ex->_z = (obj->_objtype != kObjTypePictureObject);
				ex->_invId = invId;
				mq->addCommandToEnd(ex);

				if (!mq->_isFinished)
					return true;

				mq->_isFinished = 0;
				ani->setQueue(mq);
			}
		} else {
			obj->_flags |= 0x100;

			if (inter->_flags & 0x10000)
				return true;

			obj->_flags |= 0x80;
		}
	}

	return true;
}

Interact *InteractionController::findInteraction(int obId, int obId2, int obId3) {
	for (InteractionList::iterator i = _interactions.begin(); i != _interactions.end(); ++i) {
		Interact *intr = *i;

		if (intr->_objectId == obId && intr->_heroId == obId2 && intr->_cursorObjectId == obId3)
			return intr;
	}

	return nullptr;
}

Interact::Interact() {
	_objectId = 0;
	_heroId = 0;
	_objectStaticId = 0;
	_cursorObjectId = 0;
	_objectState2 = 0;
	_objectState1 = 0;
	_messageQueue = nullptr;
	_flags = 0;
	_heroOffsetY = 0;
	_heroOffsetX = 0;
	_heroStaticId = 0;
	_weight = 0;
	_sceneId = -1;
}

// CInteract::CInteract(scene, node, cursor) (106010)
Interact::Interact(Scene *scene, const XmlNode &node, int cursor) {
	_objectId = 0;
	_heroId = 0;
	_objectStaticId = 0;
	_cursorObjectId = 0;
	_objectState2 = 0;
	_objectState1 = 0;
	_flags = 0;
	_heroOffsetY = 0;
	_heroOffsetX = 0;
	_heroStaticId = 0;
	_weight = 0;
	_sceneId = scene->_sceneId;
	_scene = scene;
	ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	if (*node.attrStr("hero", "")) {
		_type = kInteractHero;
		_heroId = ids.find(node.attrStr("hero", ""));
		// the scenes exist: CGame::OnShow made them before CGame::LoadInteractions
		const int heroSceneId = ids.find(node.attrStr("heroScene", ""));
		Scene *heroScene = heroSceneId ? g_ngi->findScene(heroSceneId) : scene;
		_hero = heroScene ? heroScene->findAniObjectById(_heroId, 0) : nullptr;
		_heroX = node.attrFloat("x", 0.0f);
		_heroY = node.attrFloat("y", 0.0f);
		_heroStaticId = ids.find(node.attrStr("heroStatic", ""));
		_heroMirror = node.attrBool("heroMirror", false);
	}
	_copy = node.attrInt("copy", 0);
	_objectId = ids.find(node.attrStr("object", ""));
	if (_objectId == 0)
		debugC(1, kDebugXML, "Error during creating interact. Object not found.");
	if (*node.attrStr("static", ""))
		_objectStaticId = ids.find(node.attrStr("static", ""));
	_cursor = node.attrInt("cursor", cursor);
	_actionName = node.attrStr("id", "");
	_messageQueue = scene->addInteractionQueue(node, this);
	Command *ended = new Command(kCmdMessage);
	ended->setParamString("msg", "INTERACT_ENDED");
	ended->setParamString("param", _actionName);
	_messageQueue->addCommandToEnd(ended);
	_weight = _weightOriginal = node.attrInt("ves", 0);
	_activity = _activityOriginal = node.attrFloat("act", 1.0f);
	_importance = _importanceOriginal = node.attrFloat("importance", 0.0f);
	_flags = node.attrInt("flags", 0);
	const Common::String item = node.attrStr("curor_obj_id", "");
	if (!item.empty()) {
		// ANY_OBJECT is 0xFFFF in the original, -2 here
		if (item == "ANY_OBJECT")
			_cursorObjectId = -2;
		else
			_cursorObjectId = ids.find(item.c_str());
	}
	if (node.checkChild("DESCRIPTION"))
		_description = node.child("DESCRIPTION").attrStr("str", "");
}

Interact::~Interact() {
	// the queue of an Android interaction belongs to its scene (CScene::AddInteractionQueue)
	if (g_ngi->_gameVersion >= 201501)
		return;

	if (_messageQueue) {
		while (_messageQueue->getCommandByIndex(0))
			_messageQueue->removeCommand(0, 1);
	}

	delete _messageQueue;
}

bool Interact::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "Interact::load()");

	_objectId = file.readSint16LE();
	_heroId = file.readSint16LE();
	_objectStaticId = file.readSint16LE();
	_heroStaticId = file.readSint16LE();
	_cursorObjectId = file.readSint16LE();
	_objectState2 = file.readUint32LE();
	_objectState1 = file.readUint32LE();
	_heroOffsetX = file.readSint32LE();
	_heroOffsetY = file.readSint32LE();
	_sceneId = file.readUint32LE();
	_flags = file.readUint32LE();
	_actionName = file.readPascalString();

	_messageQueue = file.readClass<MessageQueue>();

	return true;
}

static int stateOfObject(VisibleObject *object) {
	// guard: the original reads the name of the object without a test
	if (!object)
		return 0;

	return g_ngi->_game->stateOfObject(object->getName());
}

bool Interact::canRun(VisibleObject *obj1, VisibleObject *obj2, int invId) {
	if (_activity < 0.9999f)
		return false;

	if (_sceneId > 0 && g_ngi->_currentScene && g_ngi->_currentScene->_sceneId != _sceneId)
		return false;

	if (_flags & 0x20000)
		return false;

	if (!obj2)
		return false;

	if (obj2->_id != _objectId)
		return false;

	if ((_flags & 8) && (_flags & 1)) {
		if (obj2->_objtype != kObjTypeStaticANIObject)
			return false;

		AniObject *st = static_cast<AniObject *>(obj2);

		if (!st->currStatics())
			return false;

		if (st->currStatics()->_id != _objectStaticId) {
			if (_objectStaticId)
				return false;
		}
	}

	if ((_cursorObjectId != invId && _cursorObjectId != -1 && _cursorObjectId != -2) || (!invId && _cursorObjectId == -2))
		return false;

	// Interact_canRun (451D20): the states of the 2005 build are logic variables of the object names
	if (_objectState1) {
		const int state = stateOfObject(obj1);

		if (_flags & 0x10) {
			if ((state & _objectState1) == 0)
				return false;
		} else {
			if (state != _objectState1)
				return false;
		}
	}

	if (_objectState2) {
		const int state = stateOfObject(obj2);

		if (_flags & 0x10) {
			if ((state & _objectState2) == 0)
				return false;
		} else {
			if (state != _objectState2)
				return false;
		}
	}

	if (_heroId && (!obj1 || _heroId != obj1->_id))
		return false;

	return true;
}

bool Interact::isOverlapping(AniObject *subj, VisibleObject *obj) {
	if (abs(_heroOffsetX + obj->pivotX() - subj->pivotX()) <= 1
		&& abs(obj->pivotY() + _heroOffsetY - subj->pivotY()) <= 1) {
		if (!_heroStaticId || (subj->currStatics() != nullptr && subj->currStatics()->_id == _heroStaticId)) {
			if (!_objectStaticId || !(_flags & 1))
				return true;

			if (obj->_objtype == kObjTypeStaticANIObject) {
				const AniObject *ani = static_cast<AniObject *>(obj);
				if (ani->currStatics() != nullptr && ani->currStatics()->_id == _objectStaticId)
					return true;
			}
		}
	}
	return false;
}

Entrance::Entrance() : _sceneId(0), _queueId(0), _heroId(0) {
	_title = "empty";
}

Entrance::Entrance(int32 sceneId, int32 id, int32 queueId, int32 heroId) : _sceneId(sceneId), _queueId(queueId), _heroId(heroId) {
	_id = id;
	_title = "empty";
}

Entrance::Entrance(Scene *scene) : GameObject(scene), _sceneId(scene->_sceneId), _queueId(0), _heroId(0) {
	_classIds.push_back(7);
}

// CEntrance::Init (120034)
void Entrance::init(const XmlNode &node) {
	GameObject::init(node);
	_queueId = g_ngi->_gameProject->_objectIds.find(node.attrStr("queue", ""));
	_heroId = g_ngi->_gameProject->_objectIds.find(node.attrStr("hero", ""));
}

bool Entrance::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "Entrance::load()");

	_sceneId = file.readUint32LE();
	_id = file.readUint32LE();
	_queueId = file.readUint32LE();
	file.skip(292); // FIXME: Ugh
	_heroId = file.readUint32LE();

	return true;
}

// CInteract::GetObject (105A84)
VisibleObject *Interact::getObject() {
	if (g_ngi->_gameVersion >= 201501) {
		if (!_object)
			_object = _scene->findVisibleObject(_objectId, _copy);
		return _object;
	}

	Scene *scene = g_ngi->findLoadedScene(_sceneId);
	if (!scene)
		return nullptr;
	return scene->findVisibleObject(_objectId, _copy);
}

bool Interact::canBeRunNow(bool checkItem) {
	if (_activity < 0.9999f)
		return false;

	VisibleObject *object = getObject();
	if (!object || !(object->_flags & 4))
		return false;

	// ANY_OBJECT is 0xFFFF in the original, -2 here
	if (checkItem && _cursorObjectId != 0 && _cursorObjectId != -2) {
		if (g_ngi->_inventory->getItem(_cursorObjectId)->_counter == 0)
			return false;
	}

	// only animations have a statics id: the original reads +164 of any object
	return !_objectStaticId || !(_flags & 1) || static_cast<AniObject *>(object)->getStaticsId() == _objectStaticId;
}

// the CScene +176 list in 201509, the objects of the scene by kind before
static Common::Array<VisibleObject *> sceneObjects(Scene *scene) {
	if (g_ngi->_gameVersion >= 201501)
		return scene->_renderables;
	Common::Array<VisibleObject *> objects;
	for (PictureObject *picture : scene->_pictureObjects)
		objects.push_back(picture);
	for (VisibleObject *object : scene->_roamingObjects) {
		if (object->_objtype == kObjTypePictureObject)
			objects.push_back(object);
	}
	for (AniObject *ani : scene->_renderableAnis)
		objects.push_back(ani);
	for (AniObject *ani : scene->getRoamingAnis())
		objects.push_back(ani);
	return objects;
}

// CInteractionController::GetAllRunableInteractions (107420)
void InteractionController::getAllRunnableInteractions(Scene *scene, Common::Array<Interact *> &result) {
	result.clear();
	if (!findSceneInteractions(scene->_sceneId))
		return;

	Common::Array<VisibleObject *> objects = sceneObjects(scene);
	for (VisibleObject *object : objects) {
		// visible and not blocked (flag 4 of the object flags)
		if (!(object->_flags & 4) || (object->_objectFlags & 4))
			continue;
		ObjectInteractions *entry = findObjectInteractions(scene->_sceneId, (uint16)object->_id);
		if (!entry)
			entry = findObjectInteractions(scene->_sceneId, (uint16)object->_id | (object->_copyId << 16));
		if (!entry)
			continue;
		for (Interact *interact : entry->_interacts) {
			if (interact->canBeRunNow())
				result.push_back(interact);
		}
	}
}

// CInteractionController::FindInteraction(name, 0, 0) (106F58): scene, object, vector order
Interact *InteractionController::findInteractionByName(const Common::String &name) {
	if (g_ngi->_gameVersion >= 201501) {
		for (const SceneInteractions &scene : _scenes) {
			for (const ObjectInteractions &object : scene._objects) {
				for (Interact *interaction : object._interacts) {
					if (interaction->_actionName == name)
						return interaction;
				}
			}
		}
		return nullptr;
	}

	for (Interact *interaction : _interactions) {
		if (interaction->_actionName == name)
			return interaction;
	}
	return nullptr;
}

// the first interaction of the name; the scene and the object key narrow the maps
Interact *InteractionController::findNamedInteraction(const Common::String &name, int sceneId, int objectKey) {
	if (g_ngi->_gameVersion >= 201501) {
		for (const SceneInteractions &scene : _scenes) {
			if (sceneId && scene._sceneId != sceneId)
				continue;
			for (const ObjectInteractions &object : scene._objects) {
				if (objectKey && object._key != objectKey)
					continue;
				for (Interact *interaction : object._interacts) {
					if (interaction->_actionName == name)
						return interaction;
				}
			}
		}
		return nullptr;
	}

	for (Interact *interaction : _interactions) {
		if ((sceneId && interaction->_sceneId != sceneId) || (objectKey && interaction->_objectId != objectKey))
			continue;
		if (interaction->_actionName == name)
			return interaction;
	}
	return nullptr;
}

// CInteractionController::SetActive (106E84)
bool InteractionController::setActive(const Common::String &name, int sceneId, int objectId, float act, float add) {
	Interact *interaction = findNamedInteraction(name, sceneId, objectId);
	if (!interaction)
		return false;

	if (add == 0.0f)
		interaction->_activity = act;
	else
		interaction->_activity += add;
	return true;
}

// CInteract::CanRun (105E48)
bool Interact::canRun() {
	if (_activity < 0.9999f)
		return false;

	VisibleObject *object = getObject();
	if (!object)
		return false;
	if (!(object->_flags & 4)) // CVisibleObject +8, bit 1: the object is shown
		return false;

	// an object busy with a queue that is not in interrupt state 3 takes no interaction
	AniObject *ani = object->_objtype == kObjTypeStaticANIObject ? static_cast<AniObject *>(object) : nullptr;
	if (ani && ani->_queue && ani->_queue->_interruptState != 3)
		return false;

	const bool incorrectItem = _actionName == "INT_INCORRECT_ITEM";
	CursorController *cursor = g_ngi->_inputController;
	if (!incorrectItem || !cursor->getObject()) {
		if (_cursorObjectId != -2) { // ANY_OBJECT (0xFFFF)
			if (_cursorObjectId != cursor->getObjectId() || incorrectItem)
				return false;
		}
	}

	if (!_objectStaticId)
		return true;
	if (!ani)
		return false; // the original reads garbage there
	if (_flags & 1)
		return _objectStaticId == ani->getStaticsId();

	int currentStatics = ani->getStaticsId();
	if (_objectStaticId == currentStatics)
		return true;
	// a movement that runs ends in its next statics
	if (ani->currMovement())
		currentStatics = ani->currMovement()->_nextStatic->_id;
	return ani->isExistLinkedMovements(currentStatics, _objectStaticId);
}

// CInteract::GetHeroPos (105A9E)
Vector2 Interact::getHeroPos() {
	AniObject *hero = getHero();
	if (_type != kInteractHero || !hero)
		return Vector2();

	hero->stopMovement();
	const Vector2 heroCenter = hero->getCenterF();
	const int heroStatics = hero->getStaticsId();
	const bool heroMirror = (hero->_flags & 8) != 0;

	VisibleObject *object = getObject();
	Vector2 base;
	base.x = 0.0f;
	base.y = 0.0f;
	if (object && object->_objtype == kObjTypeStaticANIObject) {
		// the object goes into the statics of the interaction to take its center, then back
		AniObject *ani = static_cast<AniObject *>(object);
		ani->stopMovement();
		const int oldStatics = ani->getStaticsId();
		const bool oldMirror = (ani->_flags & 8) != 0;
		const Vector2 oldCenter = ani->getCenterF();
		if (_objectStaticId && oldStatics != _objectStaticId)
			ani->moveToStaticChain(_objectStaticId);
		base = ani->getCenterF();
		ani->setStatic(oldStatics, oldMirror);
		ani->setCenterF(oldCenter.x, oldCenter.y);
	} else if (object) {
		base.x = object->_x;
		base.y = object->_y;
	}

	hero->setStatic(_heroStaticId ? _heroStaticId : hero->getStaticsId(), _heroMirror);
	// DEVIATION D39: the decompile uses SetPos and GetCenter (half a hero too far); the data say the
	// point is the hero's center (scripts/ngi_interact_target_check.py), so SetCenter
	hero->setCenterF(base.x + _heroX, base.y + _heroY);
	const Vector2 result = hero->getCenterF();
	debugC(2, kDebugInfo, "INFO t %u GetHeroPos %s: the object %d at %g,%g (statics %d), the hero at %d,%d size %d,%d, offset %d,%d, hero center %g,%g", g_system->getMillis(),
		transCyrillic(_actionName), _objectId, base.x, base.y, _objectStaticId, static_cast<int>(hero->getPositionF().x), static_cast<int>(hero->getPositionF().y), static_cast<int>(hero->getSizeF().x), static_cast<int>(hero->getSizeF().y), static_cast<int>(_heroX), static_cast<int>(_heroY),
		result.x, result.y);
	hero->setStatic(heroStatics, heroMirror);
	hero->setCenterF(heroCenter.x, heroCenter.y);
	return result;
}

// CInteract::Run (106468)
void Interact::run(Scene *scene) {
	if (_running)
		return;

	scene->message("INTERACT_PRESTART", _actionName, _messageQueue);

	VisibleObject *object = getObject();
	AniObject *ani = object && object->_objtype == kObjTypeStaticANIObject ? static_cast<AniObject *>(object) : nullptr;
	// the object must be in the interaction's statics (flag 1: already), else movements lead there
	if (_objectStaticId != 0 && !(_flags & 1) && ani) {
		Command *restart = nullptr;
		int fromStatics;
		if (ani->currMovement()) {
			// a running movement is stopped and restarted at its frame as the first command
			const int curFrame = ani->getCurFrame();
			Movement *movement = ani->currMovement();
			debugC(1, kDebugInfo, "INFO t %u INTERACTION %s: the movement %d of %d runs (frame %d of %d) at %d,%d, center %g,%g", g_system->getMillis(), transCyrillic(_actionName), movement->_id, ani->_id,
				curFrame, (int)movement->_phases.size(), ani->pivotX(), ani->pivotY(), ani->getCenterF().x, ani->getCenterF().y);
			fromStatics = movement->_nextStatic->_id;
			ani->stopMovementToPrev(false);
			restart = new Command(kCmdStartMovement, true);
			restart->setParamString("ani", g_ngi->_gameProject->_objectIds.findName(ani->_id));
			restart->setParamString("mov", g_ngi->_gameProject->_objectIds.findName(movement->_id));
			restart->setParamInt("copy", ani->_copyId);
			restart->setParamInt("startFrame", curFrame);
			restart->setParamBool("mirror", movement->_mirror);
		} else {
			fromStatics = ani->getStaticsId();
		}

		MessageQueue *linked = ani->getLinkedMovements(fromStatics, _objectStaticId);
		debugC(1, kDebugInfo, "INFO t %u INTERACTION %s runs: the object %d stands at %d,%d (center %g,%g) in the statics %d, wants %d, restart %d, %d linked movements", g_system->getMillis(),
			transCyrillic(_actionName), ani->_id, ani->pivotX(), ani->pivotY(), ani->getCenterF().x, ani->getCenterF().y, ani->getStaticsId(), _objectStaticId, restart != nullptr, (int)linked->getCount());
		if (linked->getCount() != 0 || restart) {
			MessageQueue *queue = scene->addInteractionQueue(linked, this);
			if (restart)
				queue->addCommand(0, restart);
			Command *started = new Command(kCmdMessage);
			started->setParamString("msg", "INTERACT_STARTED");
			started->setParamString("param", _actionName);
			queue->addCommandToEnd(started);
			for (uint i = 0; i < _messageQueue->getCount(); i++)
				queue->addCommandToEnd(_messageQueue->getCommandByIndex(i)->createClone());
			ani->setQueue(queue);
			if (_type == kInteractHero) {
				if (AniObject *hero = getHero())
					hero->setQueue(queue);
				queue->run(2);
			} else {
				queue->run(3);
				_running = true;
			}
			delete linked;
			return;
		}
		delete linked;
	}

	scene->message("INTERACT_STARTED", _actionName, _messageQueue);
	object = getObject();
	if (object && object->_objtype == kObjTypeStaticANIObject) {
		ani = static_cast<AniObject *>(object);
		if (ani->currMovement())
			ani->stopMovement();
		ani->setQueue(_messageQueue);
	}
	if (_type == kInteractHero) {
		if (AniObject *hero = getHero())
			hero->setQueue(_messageQueue);
	} else {
		_running = true;
	}
	_messageQueue->run(4);
}

// CInteract::Stop (105A5A)
void Interact::stop() {
	_messageQueue->stop(false);
	_running = false;
}

// CInteract::Init (105A4C)
void Interact::init() {
	_weightOriginal = _weight;
	_activityOriginal = _activity;
	_importanceOriginal = _importance;
}

// CInteract::CleanXml (105534)
void Interact::cleanXml() {
	_weight = _weightOriginal;
	_activity = _activityOriginal;
	_importance = _importanceOriginal;
	_runnableTime = 0;
}

// CInteract::OnUpdate (105D00)
bool Interact::onUpdate(uint elapsed) {
	const bool runnable = canBeRunNow(true);
	if (runnable)
		_runnableTime += elapsed;
	else if (_messageQueue->_state == 0)
		_runnableTime = 0;
	return runnable;
}

// CInteractionController::FindInteraction(scene, object key, a4) (106AE8)
Interact *InteractionController::findInteraction(Scene *scene, int objectKey, int a4) {
	ObjectInteractions *entry = findObjectInteractions(scene->_sceneId, objectKey);
	if (!entry)
		return nullptr;
	if (entry->_interacts.size() == 1)
		return entry->_interacts[0]->_activity >= 0.9999f ? entry->_interacts[0] : nullptr;

	CursorController *cursor = g_ngi->_inputController;
	Interact *best = nullptr;
	for (Interact *candidate : entry->_interacts) {
		if (candidate->_weight == 0 || candidate->_activity < 0.9999f || (best && best->_weight >= candidate->_weight))
			continue;
		const bool incorrectItem = candidate->_actionName == "INT_INCORRECT_ITEM";
		// the wrong-item interaction takes any item; the others need the item (unless a4 = -1)
		if ((incorrectItem && cursor->getObject()) || ((candidate->_cursorObjectId == cursor->getObjectId() || a4 != -1) && !incorrectItem)) {
			if (candidate->_objectStaticId == 0 || candidate->_objectStaticId == static_cast<AniObject *>(candidate->getObject())->getStaticsId())
				best = candidate;
		}
	}
	return best;
}

// CInteractionController::FindInteractionQueue (106C30)
MessageQueue *InteractionController::findInteractionQueue(Scene *scene, int objectKey) {
	Interact *interact = findInteraction(scene, objectKey, -1);
	return interact ? interact->_messageQueue : nullptr;
}

// CInteractionController::IsAnyInteraction (106C48)
bool InteractionController::isAnyInteraction(Scene *scene, int objectKey) {
	ObjectInteractions *entry = findObjectInteractions(scene->_sceneId, objectKey);
	if (!entry)
		return false;
	if (entry->_interacts.size() == 1)
		return entry->_interacts[0]->_activity >= 0.9999f;
	for (Interact *interact : entry->_interacts) {
		if (interact->_weight != 0 && interact->_activity >= 0.9999f)
			return true;
	}
	return false;
}

// CInteractionController::FindInteraction(objects) (106CD0)
Interact *InteractionController::findInteraction(const Common::Array<VisibleObject *> &objects) {
	Scene *scene = g_ngi->getSceneInStack(0);
	if (!findSceneInteractions(scene->_sceneId))
		return nullptr;

	for (VisibleObject *object : objects) {
		if (!(object->_flags & 4))
			continue;
		ObjectInteractions *entry = findObjectInteractions(scene->_sceneId, (uint16)object->_id | (object->_copyId << 16));
		if (!entry) {
			// an object without interaction that takes the touch ends the search, flag 8 does not
			if (!(object->_objectFlags & 8))
				return nullptr;
			continue;
		}
		Interact *best = nullptr;
		if (entry->_interacts.size() == 1 && entry->_interacts[0]->canRun())
			best = entry->_interacts[0];
		for (Interact *candidate : entry->_interacts) {
			if (candidate->_weight != 0 && candidate->canRun() && (!best || best->_weight < candidate->_weight))
				best = candidate;
		}
		if (best)
			return best;
	}
	return nullptr;
}

// CInteractionController::FindInteraction(x, y) (1072AC)
Interact *InteractionController::findInteraction(float x, float y) {
	Scene *scene = g_ngi->getSceneInStack(0);
	Common::Array<VisibleObject *> objects;
	scene->getVisObjsVHitInteract(objects, x, y);
	return findInteraction(objects);
}

// CInteractionController::FindInteractionUnderCursor (106D94)
Interact *InteractionController::findInteractionUnderCursor() {
	return findInteraction(g_ngi->_inputController->getHitObjects(g_ngi->getSceneInStack(0)));
}

// CInteractionController::GetCursorType (106DBA)
int InteractionController::getCursorType() {
	Interact *interact = findInteractionUnderCursor();
	return interact ? interact->_cursor : 0;
}

// CInteractionController::SaveXml (C38C0)
void InteractionController::saveXml(bool temp) {
	GObject::saveXml(temp);
	if (g_ngi->_gameVersion >= 202104 && !temp)
		_interacted = false;
}

// CInteractionController::TryStartInteract (106780)
bool InteractionController::tryStartInteract(Scene *scene, Interact *interact) {
	if (!_enabled)
		return false;
	debugC(1, kDebugInfo, "INFO t %u TryStartInteract %s in the scene %d", g_system->getMillis(), transCyrillic(interact->_actionName), scene->_sceneId);
	if (interact->_type == kInteractHero) {
		// the hero is part of the interaction: the queues of the scene must let him go
		if (!scene->canInterruptQueues())
			return false;
		scene->tryInterruptQueues();
	}
	interact->run(scene);
	if (g_ngi->_gameVersion >= 202104)
		_interacted = true;
	return true;
}

// CInteractionController::FindImportantInteraction (107330): highest importance in the scene
Interact *InteractionController::findImportantInteraction(Scene *scene) {
	if (!findSceneInteractions(scene->_sceneId))
		return nullptr;
	Interact *result = nullptr;
	float importance = 0.0f;
	Common::Array<VisibleObject *> objects = sceneObjects(scene);
	for (VisibleObject *object : objects) {
		// shown and hit when on the screen (IsOnScreen, vtable slot 32) and not blocked (flag 4 of +8)
		if (!(object->_flags & 4) || !object->isOnScreen(scene) || (object->_objectFlags & 4))
			continue;
		ObjectInteractions *entry = findObjectInteractions(scene->_sceneId, (uint16)object->_id | (object->_copyId << 16));
		if (!entry)
			continue;
		for (Interact *interact : entry->_interacts) {
			if (importance < interact->_importance && interact->_activity >= 0.9999f) {
				if (interact->_cursorObjectId == 0) {
					result = interact;
					importance = interact->_importance;
				} else if (g_ngi->_inventory->getItem(interact->_cursorObjectId)->_counter != 0) {
					result = interact;
					importance = interact->_importance;
				}
			}
		}
	}
	return result;
}

// CInteractionController::GetAllImportantInteractions (107508): sorted by weight, the highest first
void InteractionController::getAllImportantInteractions(Scene *scene, Common::Array<Interact *> &result) {
	result.clear();
	if (!findSceneInteractions(scene->_sceneId))
		return;
	Common::Array<VisibleObject *> objects = sceneObjects(scene);
	for (VisibleObject *object : objects) {
		if (!(object->_flags & 4) || !object->isOnScreen(scene) || (object->_objectFlags & 4))
			continue;
		ObjectInteractions *entry = findObjectInteractions(scene->_sceneId, (uint16)object->_id | (object->_copyId << 16));
		if (!entry)
			continue;
		for (Interact *interact : entry->_interacts) {
			if (interact->_importance > 0.0f && interact->_activity >= 0.9999f) {
				if (interact->_cursorObjectId == 0 || g_ngi->_inventory->getItem(interact->_cursorObjectId)->_counter != 0)
					result.push_back(interact);
			}
		}
	}
	// the exchange sort of the original: the weights descend
	for (uint i = 0; i < result.size(); i++) {
		for (uint j = i + 1; j < result.size(); j++) {
			if (result[i]->_weight < result[j]->_weight)
				SWAP(result[i], result[j]);
		}
	}
}

// CInteractionController::GetCurrentInteract (106898) and GetCurrentInteractVisObjId (106842)
Interact *InteractionController::getCurrentInteract(Scene *scene) {
	SceneInteractions *sceneEntry = findSceneInteractions(scene->_sceneId);
	if (!sceneEntry)
		return nullptr;
	for (const ObjectInteractions &entry : sceneEntry->_objects) {
		for (Interact *interact : entry._interacts) {
			if (interact->_messageQueue && interact->_messageQueue->_curIndex != -1)
				return interact;
		}
	}
	return nullptr;
}

int InteractionController::getCurrentInteractObjectKey(Scene *scene) {
	SceneInteractions *sceneEntry = findSceneInteractions(scene->_sceneId);
	if (!sceneEntry)
		return 0;
	for (const ObjectInteractions &entry : sceneEntry->_objects) {
		for (Interact *interact : entry._interacts) {
			if (interact->_messageQueue && interact->_messageQueue->_curIndex != -1)
				return entry._key;
		}
	}
	return 0;
}

// CInteractionController::OnUpdate (105D24)
void InteractionController::onUpdate(uint elapsed) {
	for (const SceneInteractions &scene : _scenes) {
		for (const ObjectInteractions &object : scene._objects) {
			for (Interact *interact : object._interacts)
				interact->onUpdate(elapsed);
		}
	}
}

// CInteractionController::StopAllInteractions (105C36)
void InteractionController::stopAllInteractions() {
	for (const SceneInteractions &scene : _scenes) {
		for (const ObjectInteractions &object : scene._objects) {
			for (Interact *interact : object._interacts)
				interact->stop();
		}
	}
}

// CInteractionController::StoppedAllInteractions (1068EA)
void InteractionController::stoppedAllInteractions(Scene *scene) {
	SceneInteractions *sceneEntry = findSceneInteractions(scene->_sceneId);
	if (!sceneEntry)
		return;
	for (const ObjectInteractions &entry : sceneEntry->_objects) {
		for (Interact *interact : entry._interacts)
			interact->_running = false;
	}
}

// CInteractionController::Create (105D6C)
void InteractionController::create(const XmlNode &node) {
	_cursor = node.attrInt("cursor", 1);
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "FILE")
			_files.push_back(node[i].attrStr("name", ""));
	}
}

// CInteractionController::InitFromFile (107CB0)
void InteractionController::initFromFile(const Common::String &name) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(PathManager::resFilePath(name, false)));
	if (!document) {
		warning("Could not read the quest file %s", transCyrillic(name));
		return;
	}

	const XmlNode &quest = (*document)["QUEST"];
	// the queue stays from the item before when an item finds no interaction
	MessageQueue *queue = nullptr;
	for (uint i = 0; i < quest.childCount(); i++) {
		const XmlNode &item = quest[i];
		if (item.name() != "ITEM")
			continue;

		const Common::String id = item.attrStr("id", "");
		const int sceneId = item.attrInt("sc", 0);
		const int objectKey = item.attrInt("obj", 0);
		const int weight = item.attrInt("ves", 0);
		Interact *interaction = findInteraction(id, sceneId, objectKey);
		if (interaction)
			queue = interaction->_messageQueue;
		if (!queue)
			continue;

		for (uint j = 0; j < item.childCount(); j++) {
			if (item[j].name() == "COMMAND")
				queue->addCommandToEnd(new Command(item[j]));
		}
		Command *setWeight = new Command(kCmdSetVesInteraction);
		setWeight->setParamString("int", id);
		setWeight->setParamInt("sc", sceneId);
		setWeight->setParamInt("obj", objectKey);
		setWeight->setParamInt("ves", weight);
		queue->addCommandToEnd(setWeight);
	}

	const XmlNode &activate = (*document)["ActivateInteractions"];
	MessageQueue *activation = new MessageQueue(nullptr, true, 1);
	for (uint i = 0; i < activate.childCount(); i++) {
		if (activate[i].name() == "COMMAND")
			activation->addCommandToEnd(new Command(activate[i]));
	}
	activation->run(4);
}

// CInteractionController::Init (108054)
void InteractionController::init() {
	for (const Common::String &name : _files)
		initFromFile(name);
	for (SceneInteractions &scene : _scenes) {
		for (ObjectInteractions &object : scene._objects) {
			for (Interact *interact : object._interacts)
				interact->init();
		}
	}
}

// CInteractionController::CleanXml (1056E4)
void InteractionController::cleanXml() {
	for (SceneInteractions &scene : _scenes) {
		for (ObjectInteractions &object : scene._objects) {
			for (Interact *interact : object._interacts)
				interact->cleanXml();
		}
	}
	_enabled = true;
}

// CInteractionController::SetVes (106DC8): the first interaction with the name
bool InteractionController::setVes(const Common::String &name, int sceneId, int objectId, int weight) {
	Interact *interaction = findNamedInteraction(name, sceneId, objectId);
	if (!interaction)
		return false;
	interaction->_weight = weight;
	return true;
}

// CInteract::GetXmlData (10559C)
void Interact::getXmlData(Common::String &text) const {
	xmlSerializeString(text, "id", _actionName);
	xmlSerializeU32(text, "ves", _weight);
	xmlSerializeFloat(text, "act", _activity);
	xmlSerializeFloat(text, "importance", _importance);
	xmlSerializeU32(text, "activityDelay", _runnableTime);
	xmlSerializeU32(text, "sc", _sceneId);
	xmlSerializeU32(text, "obj", _objectId);
}

// CInteract::SetXmlData (105548)
void Interact::setXmlData(const XmlNode &node) {
	_weight = node.attrInt("ves", 0);
	_activity = node.attrFloat("act", 0.0f);
	_importance = node.attrFloat("importance", 0.0f);
	_runnableTime = node.attrInt("activityDelay", 0);
}

// CInteractionController::GetSavePath (105F94)
Common::String InteractionController::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/" + "interactions.sav";
}

// CInteractionController::GetXmlData (105734)
void InteractionController::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "InteractionController");
	xmlStartChildren(text);
	for (const SceneInteractions &scene : _scenes) {
		for (const ObjectInteractions &object : scene._objects) {
			for (const Interact *interact : object._interacts) {
				if (interact->_actionName != "INT_INCORRECT_ITEM") {
					xmlOpenNodeWithAttr(text, "INTERACTION");
					interact->getXmlData(text);
					xmlCloseNodeWithAttr(text);
				}
			}
		}
	}
	xmlCloseNode(text, "InteractionController");
}

// CInteractionController::SetXmlData (107010); "sc" and "obj" are numbers, FindId gives 0 for them
void InteractionController::setXmlData(const XmlNode &node) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() == "INTERACTION") {
			const Common::String name = child.attrStr("id", "");
			const uint sceneId = ids.find(child.attrStr("sc", ""));
			const uint objectKey = ids.find(child.attrStr("obj", ""));
			Interact *interact = findInteraction(name, sceneId, objectKey);
			if (interact)
				interact->setXmlData(child);
		}
	}
}

// CInteractionController::FindInteraction (106F58)
Interact *InteractionController::findInteraction(const Common::String &name, uint sceneId, uint objectKey) {
	for (const SceneInteractions &scene : _scenes) {
		if (sceneId != 0 && static_cast<uint>(scene._sceneId) != sceneId)
			continue;
		for (const ObjectInteractions &object : scene._objects) {
			if (objectKey != 0 && static_cast<uint>(object._key) != objectKey)
				continue;
			for (Interact *interact : object._interacts) {
				if (interact->_actionName == name)
					return interact;
			}
		}
	}
	return nullptr;
}

} // End of namespace NGI
