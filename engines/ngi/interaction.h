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

#include "common/array.h"
#include "common/str.h"

#include "ngi/utils.h"
#include "ngi/vector2.h"

#include "ngi/gfx.h"
#include "ngi/gobject.h"

namespace NGI {

class VisibleObject;
class MessageQueue;
class AniObject;
class Scene;
class XmlNode;

int handleObjectInteraction(AniObject *subject, VisibleObject *object, int invId);
bool canInteractAny(VisibleObject *obj1, VisibleObject *obj2, int invId);

/** InteractType, +16 of CInteract (Run 106468): kInteractHero when the XML names a hero */
enum InteractType {
	kInteractObject = 0, // only the object runs the queue
	kInteractHero = 1 // the hero (+28) runs it too
};

class Interact : public CObject {
 public:
	int _objectId;
	InteractType _type = kInteractObject; // +16
	int _heroId;
	int _cursorObjectId;
	int _objectStaticId;
	int _heroStaticId;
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
	float _activity = 1.0f; // CInteract act: below 0.9999 the interaction cannot run

	// CInteract fields at _gameVersion >= 201501; _messageQueue (+24) belongs to the scene
	/** +12: child DESCRIPTION of the XML node */
	Common::String _description;
	/** +20: cursor type (attribute "cursor", else the controller's) */
	int _cursor = 0;
	/** +32, +36: the hero's point next to the object, the XML x and y */
	float _heroX = 0.0f;
	float _heroY = 0.0f;
	/** +56: copy of the object (attribute "copy") */
	int _copy = 0;
	/** +28: the hero (CAniObject of scene "heroScene"), found by the constructor */
	AniObject *_hero = nullptr;
	/** +76, +84, +92: the originals of ves, act and importance (CleanXml restores them) */
	int _weightOriginal = 0;
	float _activityOriginal = 1.0f;
	float _importance = 0.0f;
	float _importanceOriginal = 0.0f;
	/** +100: milliseconds the interaction could run (OnUpdate) */
	uint _runnableTime = 0;
	/** +104: Run started it and its queue has not ended */
	bool _running = false;
	/** +68: the scene of the constructor; +52: the object found in it by getObject, kept */
	Scene *_scene = nullptr;
	VisibleObject *_object = nullptr;

 public:
	Interact();
	/** CInteract::CInteract(scene, node, cursor) (106010) */
	Interact(Scene *scene, const XmlNode &node, int cursor);
	~Interact() override;

	bool load(MfcArchive &file) override;
	bool canRun(VisibleObject *obj1, VisibleObject *obj2, int invId);
	/** CInteract::CanRun (105E48), _gameVersion >= 201501: the item is the cursor controller's */
	bool canRun();
	bool isOverlapping(AniObject *subj, VisibleObject *obj);
	/** CInteract::GetObject (105A84): the object, looked up in its scene (FindVis) */
	VisibleObject *getObject();
	/** CInteract::GetObjectId (105A6E): the copy and the id of the object */
	int getObjectId() const { return (_copy << 16) | _objectId; }
	/** CInteract::GetObjectOriginal (105A7A) and GetSceneId (105A7E) */
	int getObjectOriginal() const { return _objectId; }
	int getSceneId() const { return _sceneId; }
	AniObject *getHero() const { return _hero; }
	/** CInteract::GetHeroPos (105A9E): the hero's center in the interaction statics; (0, 0) if none */
	Vector2 getHeroPos();
	/** CInteract::Run (106468): INTERACT_PRESTART, movements to the statics, INTERACT_STARTED */
	void run(Scene *scene);
	/** CInteract::Stop (105A5A) and Init (105A4C): the current values become the originals */
	void stop();
	void init();
	/** CInteract::OnUpdate (105D00): counts the time the interaction could run */
	bool onUpdate(uint elapsed);
	/** CInteract::CleanXml (105534): the design values, no time that the interaction could run */
	void cleanXml();
	/** CInteract::GetXmlData (10559C) and SetXmlData (105548) */
	void getXmlData(Common::String &text) const;
	void setXmlData(const XmlNode &node);
	/** CInteract::CanBeRunnedNow: active, object visible, needed static; checkItem: inventory item */
	bool canBeRunNow(bool checkItem = false);
};

/** The interactions of one object (key = object id and copy), in XML order */
struct ObjectInteractions {
	int _key;
	Common::Array<Interact *> _interacts;
};

/** The interactions of a scene, objects ordered by key (std::map) */
struct SceneInteractions {
	int _sceneId;
	Common::Array<ObjectInteractions> _objects;
};

class InteractionController : public GObject {
	friend struct LoadDump;
	friend struct XmlCheck;
	friend struct SceneDesignAccess;
	friend void checkOnShow();
	friend bool canInteractAny(VisibleObject *obj1, VisibleObject *obj2, int invId);

public:
	typedef ObList<Interact> InteractionList;
	bool _enabled;
	/** CInteractionController +7 (202104): an interaction has run, the scenes save the game on show */
	bool _interacted = false;

 private:
	InteractionList _interactions;
	static bool compareInteractions(const Interact *i1, const Interact *i2);
	/** CInteractionController +8 (_gameVersion >= 201501): map<scene, map<object key, vector>> */
	Common::Array<SceneInteractions> _scenes;
	SceneInteractions *findSceneInteractions(int sceneId);
	ObjectInteractions *findObjectInteractions(int sceneId, int objectKey);

 public:
	InteractionController() : _enabled(true) {}
	~InteractionController() override;

	bool load(MfcArchive &file) override;
	/** CInteractionController::SaveXml (C38C0, 202104): a real save clears _interacted */
	void saveXml(bool temp) override;

	/** CInteractionController::AddInteract (107988): into the map of its scene and object */
	void addInteract(Interact *interaction);
	/** CInteractionController::AddInteract(node, scene) (107BFC) */
	void addInteract(const XmlNode &node, Scene *scene);
	/** +32 (the 2005 build): nDefaultHeroId of the XML */
	int16 _defaultHeroId = 0;
	/** The XML interactions of the 2005 build are appended in the order of the file */
	void addInteractWin(Interact *interaction) { _interactions.push_back(interaction); }
	void enable() { _enabled = true; }
	void disable() { _enabled = false; }
	/** +40: cursor type of an interaction whose XML node has none (root attribute "cursor", 1) */
	int _cursor = 1;
	/** +32: the FILE names of the project node (quest files) */
	Common::Array<Common::String> _files;

	virtual void sortInteractions(int sceneId);
	/** the list of the Windows games, for the popovich code */
	InteractionList &interactions() { return _interactions; }

	/** CInteractionController::OnStartQueue (105C18) / OnStopQueue (105C30): flag +5 */
	void onStartQueue();
	void onStopQueue() { _snapshotTaken = false; }
	/** CInteractionController::GetSavePath (105F94), GetXmlData (105734), SetXmlData (107010) */
	Common::String getSavePath(bool temp) override;
	void getXmlData(Common::String &text) override;
	void setXmlData(const XmlNode &node) override;

	/** _gameVersion >= 201509: FindInteraction(objects) plus TryStartInteract; not in the original */
	virtual bool handleInteraction(AniObject *subj, VisibleObject *obj, int invId);

	Interact *findInteraction(int obId, int obId2, int obId3);
	/** CInteractionController::FindInteraction(name, 0, 0): the first interaction with that name */
	Interact *findInteractionByName(const Common::String &name);
	/** CInteractionController::FindInteraction(scene, object key, a4) (106AE8): best of the object */
	Interact *findInteraction(Scene *scene, int objectKey, int a4);
	/** CInteractionController::FindInteractionQueue (106C30) */
	MessageQueue *findInteractionQueue(Scene *scene, int objectKey);
	/** CInteractionController::IsAnyInteraction (106C48): the object has an active interaction */
	bool isAnyInteraction(Scene *scene, int objectKey);
	/** CInteractionController::FindInteraction(objects) (106CD0): lowest z first, first that runs */
	Interact *findInteraction(const Common::Array<VisibleObject *> &objects);
	/** CInteractionController::FindInteraction(x, y) (1072AC): the objects at the point */
	Interact *findInteraction(float x, float y);
	/** CInteractionController::FindInteractionUnderCursor (106D94) and GetCursorType (106DBA) */
	Interact *findInteractionUnderCursor();
	/** CInteractionController::FindInteraction (106F58): by name; a scene or object key of 0 is any */
	Interact *findInteraction(const Common::String &name, uint sceneId, uint objectKey);
	int getCursorType();
	/** CInteractionController::TryStartInteract (106780) */
	bool tryStartInteract(Scene *scene, Interact *interact);
	/** CInteractionController::FindImportantInteraction (107330), GetAllImportant... (107508) */
	Interact *findImportantInteraction(Scene *scene);
	void getAllImportantInteractions(Scene *scene, Common::Array<Interact *> &result);
	/** CInteractionController::GetCurrentInteract (106898) / GetCurrentInteractVisObjId (106842) */
	Interact *getCurrentInteract(Scene *scene);
	int getCurrentInteractObjectKey(Scene *scene);
	/** CInteractionController::OnUpdate (105D24), StopAll... (105C36), StoppedAll... (1068EA) */
	void onUpdate(uint elapsed);
	Interact *findNamedInteraction(const Common::String &name, int sceneId, int objectKey);
	void stopAllInteractions();
	void stoppedAllInteractions(Scene *scene);
	/** CInteractionController::Create (105D6C): the cursor and the FILE children */
	void create(const XmlNode &node);
	/** CInteractionController::InitFromFile (107CB0): the quest file of a FILE child */
	void initFromFile(const Common::String &name);
	/** CInteractionController::Init (108054): the files, then CInteract::Init of every interaction */
	void init();
	/** CInteractionController::CleanXml (1056E4): every interaction back to the design, enabled */
	void cleanXml() override;

	// CInteractionController::SetActive: the first interaction with this name sets act, or adds it
	bool setActive(const Common::String &name, int sceneId, int objectId, float act, float add);
	/** CInteractionController::SetVes (106DC8) */
	bool setVes(const Common::String &name, int sceneId, int objectId, int weight);

	/** CInteractionController::GetAllRunableInteractions: those of visible objects that can run */
	void getAllRunnableInteractions(Scene *scene, Common::Array<Interact *> &result);
};

/** CEntrance: a CGameObject (class id 7) with the queue (+40) and the hero (+44) */
struct Entrance : public GameObject {
	int32 _sceneId;
	int32 _queueId;
	int32 _heroId;
	/** dobrynya +12 nIdFromSaveQueue: the queue that runs when the scene comes from a save */
	int32 _fromSaveQueueId = 0;

	Entrance();
	Entrance(int32 sceneId, int32 id, int32 queueId, int32 heroId);
	/** CEntrance::CEntrance: CGameObject::CGameObject(scene) */
	explicit Entrance(Scene *scene);
	/** CEntrance::Init (120034): CGameObject::Init, queue, hero */
	void init(const XmlNode &node) override;

	bool load(MfcArchive &file) override;
};

} // End of namespace NGI

#endif /* NGI_INTERACTION_H */
