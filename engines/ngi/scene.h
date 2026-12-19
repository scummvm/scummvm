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

#ifndef NGI_SCENE_H
#define NGI_SCENE_H

#include "common/events.h"
#include "common/hashmap.h"

#include "common/ptr.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/interaction.h"

namespace NGI {

class MessageQueue;
class Interact;
class GameProject;
class BehaviorController;
class DialogController;
class DialogPart;
class MctlCompound;
class PhysListener;
class PhysicalObject;
class Selection;
class Motion8Controller;
class ZController;
class XmlNode;
class ObjectBuilder;
class BitmapFont;

/** RoamingObjectParam (0x20): where a roaming object stood, CScene::AddRoamingObjectParam */
struct RoamingObjectParam {
	Vector2 _center;
	float _z = 0.0f; // +8
	int _staticId = 0; // +12
	bool _mirror = false; // +24
	int _flags = 0; // +28
};

/** an item of the map of the parameters */
struct RoamingParamItem {
	uint _key;
	RoamingObjectParam _param;
};

/** The .FA file of a scene: animations of other scenes that it takes over (Fa, 36 bytes) */
class Fa : public CObject {
public:
	/** The animation of a scene (the 4 byte entries of the list) */
	struct Entry {
		uint16 _sceneId;
		uint16 _aniId;
	};

	/** Fa_ctorFromArchive (47C220) */
	bool load(MfcArchive &file) override;

	uint16 _id = 0;
	Common::String _title;
	Common::Array<Entry> _entries;
};

class Scene : public Background {
 public:
	/** CScene +40, +44: the scroll position */
	float _x = 0.0f;
	float _y = 0.0f;
	/** list items are owned */
	Common::Array<AniObject *> _aniObjects;

	// Includes non-owning references to roaming XML actors from other scenes.
	Common::Array<AniObject *> _renderableAnis;
	/** CScene +176 (201509): every object in render order, kept between the frames */
	Common::Array<VisibleObject *> _renderables;
	void repopulateRenderables();
	void sortRenderablesPersistent();
	void renderableAdded(VisibleObject *object) override;
	/** CScene +152 (map +156): the roaming objects, key id | copy << 16, unique, not owned */
	Common::Array<VisibleObject *> _roamingObjects;
	/** the roaming animations (key order) that the scene does not own */
	Common::Array<AniObject *> getRoamingAnis() const;
	VisibleObject *findRoamingObject(uint key) const;
	/** AddRoamingObjects (12300C), AddRoamingObject (123D0C): nothing when the key is taken */
	void insertRoamingObject(VisibleObject *object);
	/** CScene +309, the attribute "picNotLoad": the pictures are not loaded with the scene */
	bool _picNotLoad = false;
	/** CScene +356, +360: the objects a load goes through and how many are done */
	uint _loadingTotal = 0;
	uint _loadingCurrent = 0;
	void updateLoadingTotal();
	void resetCurrLoadingObj() { _loadingCurrent = 0; }
	uint getLoadingPercent();
	// CScene::LoadPictures ... UnloadAdditonal (CPreloadManager calls them), each returns the size;
	// the wait screen runs after each object ("waitscreen"); "all" adds the roamings of scenes below
	uint loadPictures();
	uint unloadPictures();
	uint loadAnis();
	uint unloadAnis();
	uint loadRoamings(bool all);
	uint unloadRoamings(bool all);
	/** AddRoamingObject 123DF0, RemoveRoamingObject 121E8A, RemoveRoamingObjectAnyCopes 121EBC */
	void addRoamingObject(VisibleObject *object, bool load);
	/** CScene::AddRoamingObjects (12300C), run by Init: the ADDANI and ADDPIC nodes */
	void addRoamingObjects();
	/** CScene::SetupRoamingObjects (1221D0): the ADDANI and ADDPIC nodes, or the stored parameters */
	void setupRoamingObjects();
	void removeRoamingObject(uint key);
	void removeRoamingObjectAnyCopies(uint id);
	uint loadMovement(int aniId, int movementId);
	uint unloadMovement(int aniId, int movementId);
	/** CScene::LoadAdditonal (11F484) and UnloadAdditonal (11F496), vtable slots 54 and 55 */
	virtual uint loadAdditional();
	virtual uint unloadAdditional();
	Common::Array<Entrance> _entrances;
	int16 _heroId = 0;
	/** CScene +388: the hero, found at Init (own animations, then the roaming map) */
	AniObject *_hero = nullptr;
	/** CScene::GetSceneDims (+312): SCENE width and height, the screen size when missing */
	Dims _dims;
	/** +348 (drawOffset): 0 draws into the widescreen margins, else black bars; -1 decides by width */
	int _drawOffset = -1;
	Common::ScopedPtr<GuiManager> _guiManager;
	/** XML PHYSICS (+56): the Box2D world and the physical objects (physics.h) */
	Common::ScopedPtr<PhysListener> _physListener;
	/** XML SELECTION, owned (stubs, sceneobjects.h) */
	Common::Array<Selection *> _selections;
	/** CScene +188 (201509): the grid objects by id | copy << 16, owned; not in the picture list */
	Common::Array<GridObject *> _gridObjects;
	/** XML MOTIONCONTROLLER (CScene+68, stub) */
	Common::ScopedPtr<Motion8Controller> _motion8Controller;
	/** XML ZCONTROLLER (CScene+72) */
	Common::ScopedPtr<ZController> _zController;
	/** CScene +76: the document the scene was made from, kept for CleanXml; owned */
	Common::ScopedPtr<XmlNode> _xmlDocument;
	/** CScene +80: SetObjectBuilder (11F694) replaces the builder, owned */
	Common::ScopedPtr<ObjectBuilder> _objectBuilder;
	void setObjectBuilder(ObjectBuilder *builder);
	/** CScene +364: the parameters of the roaming objects, a map kept in key order (12172C) */
	Common::Array<RoamingParamItem> _roamingParams;
	void clearRoamingParams();
	const RoamingObjectParam *findRoamingParam(uint key) const;
	/** _M_insert_unique: a parameter of a key that is there stays */
	void insertRoamingParam(uint key, const RoamingObjectParam &param);
	/** CScene::AddRoamingObjectParam (121BB2): where the animation stands, when it is serializable */
	void addRoamingObjectParam(AniObject *ani);
	/** CScene::UpdateRoamingsParams (121D7E): clear, then a parameter per roaming animation */
	void updateRoamingsParams();
	/** CScene::GetSavePath (120088): the profile folder (temp for a snapshot) and the scene name */
	Common::String getSavePath(bool temp) override;
	/** CScene::SaveXml (11F508) and LoadXml (11F522): the scene, then its controller */
	void saveXml(bool temp) override;
	void loadXml(bool temp) override;
	/** CScene::GetXmlData (1201A4): the scene node with its serializable objects */
	void getXmlData(Common::String &text) override;
	/** CScene::SetXmlData (123E10): the scene node with its objects */
	void setXmlData(const XmlNode &node) override;
	/** CScene::CleanXml (121770): the design node again */
	void cleanXml() override;
	/** CScene +48 (SetController): the logic of the scene, owned here */
	Common::ScopedPtr<class ISceneController> _controller;
	void setController(ISceneController *controller);
	/** CScene +344 "align", +324 PrintTextOnCursor, +328 FontTextOnCursor, +332/+336 ofs X/Y */
	Common::String _align;
	bool _printTextOnCursor = false;
	const BitmapFont *_cursorFont = nullptr;
	float _textOnCursorOfsX = 0.0f;
	float _textOnCursorOfsY = 0.0f;
	/** CScene +392 (GetCurrentEntranceId): the entrance the scene was shown through, 0 if none */
	int _currentEntranceId = 0;
	/** CScene +304 (>= 201501): the "entrance" attribute of SCENE, taken by SetCurrentEntranceId(0) */
	int _defaultEntranceId = 0;
	/** CScene::SetCurrentEntranceId (11F6E0) */
	void setCurrentEntranceId(uint id);
	/** CScene +308 (IsSoundPaused): PopScene does not resume the sounds of a scene with this set */
	bool _soundPaused = false;
	bool isSoundPaused() const { return _soundPaused; }
	void setSoundPause(bool paused) { _soundPaused = paused; }
	/** CScene::OnResetRender (11F784) and OnLostDevice (11F790): the controller's slots */
	void onResetRender();
	void onLostDevice();
	/** CScene::Suspend (11FF76), Resume (120E84) */
	void suspend();
	void resume();
	/** CScene +37 (SCENE putPrev): the scene is drawn over the one below it instead of replacing it */
	bool _putPrev = false;
	/** CScene +352 ("waitscreen", default true): show the wait screen while the textures load */
	bool _waitscreen = true;
	/** CScene::OnStartQueue (121DB8) / OnStopQueue (11FFF8) */
	void onStartQueue(uint32 queueId, uint32 sceneId);
	void onStopQueue();
	/** CScene::IsEntranceQueue (11FFCC): the queue is the one of an entrance of the scene */
	bool isEntranceQueue(uint32 queueId) const;
	/** CScene::Entrance (1225FA): runs the queue of the entrance of the scene (+392) */
	void entrance();
	/** CScene +340: id of the last started queue; +5 is GObject::_snapshotTaken */
	int _runningQueueId = -1;
	/** CScene::OnShow (12129C) / OnHide (121C12) */
	virtual void onShow();
	virtual void onHide();
	/** the +5 branch of OnShow and OnHide */
	void loadSnapshots();
	/** CScene::OnMouseLKeyDown ...: controller (Top), GUI, controller */
	virtual bool onMouseLKeyDown(uint32 id, float x, float y);
	virtual bool onMouseLKeyUp(uint32 id, float x, float y);
	virtual bool onMouseRKeyDown(uint32 id, float x, float y);
	virtual bool onMouseRKeyUp(uint32 id, float x, float y);
	virtual bool onMouseMove(uint32 id, float x, float y);
	/** CScene::OnKeyDown (12071A), OnChar (11FD5E), OnKeyUp (11FD80): the controller only */
	void onKeyDown(uint32 key);
	void onChar(char ch);
	void onKeyUp(uint32 key);
	/** CScene::Message: the controller gets the message by its name */
	void message(const Common::String &name, const Common::String &param, MessageQueue *queue);
	bool isInventoryRendered() const;
	bool isInventoryEnabled() const;
	/** CScene::CreateCustomGui (11F6C6): the controller makes the element, null without one */
	GuiElement *createCustomGui(const XmlNode &node);
	/** CScene::DialogStop (1206DE): stops the part of the dialog (0 = the current one) */
	void dialogStop(uint partId);
	/** CScene::DialogSay (1206CC), IsTalked (1206FA), GetCurTalkId (1206EE),
	 * FindDialogPart (12070A) */
	void dialogSay(uint partId);
	bool isTalked(uint partId) const;
	uint getCurTalkId() const;
	DialogPart *findDialogPart(uint partId) const;
	/** CScene +208 (200502): the dialogs of the scene, owned, null without them */
	DialogController *_dialogs = nullptr;
	void onGuiEvent(const Common::String &id, const Common::String &event);
	// CScene +212: the XML queues, owned. From >= 201501 they run in place and Update polls them;
	// the queues of SC_COMMON are copied in by CFPController::OnSceneInit (shared before 201501)
	Common::Array<MessageQueue *> _messageQueues;
	Scene *_commonQueueScene = nullptr;
	/** Queues made by the code (CScene::AddQueue), owned, polled like _messageQueues (>= 201501) */
	Common::Array<MessageQueue *> _madeQueues;
	/** Made queues whose key was taken: the original's map did not take them, they are never polled */
	Common::Array<MessageQueue *> _unmappedQueues;
	/** the further entries in the map +212 of a queue added again */
	struct QueueEntry {
		uint _key;
		MessageQueue *_queue;
	};
	Common::Array<QueueEntry> _requeued;
	/** CScene +264: key of the next made queue; initFromDocument sets 0 */
	uint _queueCounter = 0x10000;
	/** CScene +38: set by OnShow, the objects and queues are updated only after it */
	bool _shown = false;
	/** The queue of the map after the key (the map of the original is ordered by key) */
	MessageQueue *nextQueueByKey(bool first, uint &key) const;
	bool isEnteredQueue(const MessageQueue *queue) const;
	void insertQueue(MessageQueue *queue, uint key);
	/** CScene +236 (>= 201501): the interaction queues (AddInteractionQueue), owned, polled too */
	Common::Array<MessageQueue *> _interactionQueues;
	/** CScene +260: key of the next interaction queue (AddInteractionQueue), 0 after CScene::Init */
	uint _interactionQueueCounter = 0;
	/** CScene::AddInteractionQueue(CXmlNode &, CInteract *) (1227AE) */
	MessageQueue *addInteractionQueue(const XmlNode &node, Interact *interact);
	/** CScene::AddInteractionQueue(CMessageQueue *, CInteract *) (12280A): the scene keeps a copy */
	MessageQueue *addInteractionQueue(MessageQueue *source, Interact *interact);
	/** CScene +292: DeleteObjAfter queues, deleted by RemoveObjectSafe at the end of the update */
	Common::Array<MessageQueue *> _deleteAfterQueues;
	/** The scene is being deleted: its queues do not look for animations pointing to them */
	bool _destroying = false;
	/** CScene +144: the .FA lists of the scene (2000 builds), owned */
	Common::Array<Fa *> _faObjects;
	Common::ScopedPtr<Shadows> _shadows;
	Common::ScopedPtr<SoundList> _soundList;
	Common::ScopedPtr<BehaviorController> _behaviorController;
	Common::ScopedPtr<MctlCompound> _motionController;
	int16 _sceneId;
	Common::String _sceneName;
	int _field_BC;
	Common::ScopedPtr<Common::Archive> _libHandle;

  public:
	Scene();
	/** CScene::CScene (12137C): the project's scene holds its document and has no object yet; owned */
	Scene(int sceneId, XmlNode *document);
	~Scene() override;

	bool load(MfcArchive &file) override;

	void initStaticANIObjects();
	/** Scene_load (40E590): the shadows of the files of the scene */
	virtual void loadShadows();
	using GameObject::init;
	void init();
	virtual void render(bool clear = true);
	/** Scene_draw (43D5D0, slot 5), 200408: render without the scrolling update */
	virtual void draw();
	/** The objects of the Windows render, in z order (Scene_draw, Scene_render after the scrolling) */
	void drawObjects();
	void renderMiddleLayer();
	void renderShown(VisibleObject *object);
	/** CScene::RenderDbg: outlines, enabled with --debugflags=bounds */
	void renderDebug();
	void drawContent(int minPri, int maxPri, bool drawBG);
	void updateScrolling();
	/** the camera in whole pixels, as the rasterizer places the float CScene +40, +44 (D800) */
	Common::Point getPixelScroll() const;
	void updateScrolling2();

	/** Returns true if the scene may need redrawing. */
	virtual bool update(int counterdiff);
	/** CScene::GetCursorType (120C94) and IsCursorObjectRender (11F6F4); x, y in scene coordinates */
	virtual int getCursorType(float x, float y);
	bool isCursorObjectRender(float x, float y);
	/** The objects and the GUI of CScene::Update (what a scene that is not the current one updates) */
	bool updateObjects(int counterdiff);

	AniObject *getAniMan();
	AniObject *findAniObjectById(int obj, int copyId);
	/** copy -1: any copy (not in CScene::FindAniObject) */
	AniObject *findAniObjectByCopy(int obj, int copyId = -1);
	AniObject *getStaticANIObject1ByName(const Common::String &name, int a3);
	MessageQueue *findMessageQueue(int messageId);
	// CScene::RunQueue (1225A4): false without such a queue; interruptState 4 keeps the queue's own;
	// from >= 201509 the queue itself runs (again if running), before that a copy of the template
	bool runQueue(int queueId, int interruptState = 4, bool setHero = false);
	/** CScene::RunQueue (12287E): a queue the code made */
	bool runQueue(MessageQueue *queue, int interruptState = 4, bool setHero = false);
	/** CScene::AddQueue (12285A): the scene owns the queue from now on and Update polls it */
	void addQueue(MessageQueue *queue);
	/** CScene::AddQueue (122934): with the key of the queue (CFPController::CopyCommonQeueus) */
	void addQueue(MessageQueue *queue, uint key);
	/** CScene::DeleteObjAfter (122B78), RemoveObjectSafe (11FF24): delete at the end of the update */
	void deleteObjAfter(MessageQueue *queue);
	void removeObjectSafe();
	/** CScene::RemoveQueue (11FDA2), and no animation keeps a pointer to the queue any more */
	void forgetQueue(MessageQueue *queue);
	/** The queue of the scene with this id (a template or one the code made) */
	MessageQueue *findQueueById(int id);
	/** CScene::HowManyQueuesProcessed (11FBFE), TryInterruptQueues (11FC50), CanInterruptQueues */
	int howManyQueuesProcessed() const;
	bool tryInterruptQueues();
	bool canInterruptQueues() const;
	/** not stopped (CMessageQueue +52 != 0) / started and not stopped since (+56 != -1) / stop */
	bool isQueueRunning(int queueId);
	bool isQueueStarted(int queueId);
	void stopQueue(int queueId);
	/** The scene keeps this queue (CScene +212) */
	bool ownsQueue(const MessageQueue *queue) const;
	/** CScene::RunQueueByIdWithAni (12263E), RunQueueWithAni (1228AE): the object gets the queue */
	bool runQueueWithAni(int queueId, AniObject *ani, int interruptState = 4);
	/** CScene::RunQueue / RunQueueWithAni with a queue of the caller; deleted if it does not start */
	bool runQueueObject(MessageQueue *queue, AniObject *ani, int interruptState = 4);
	/** CScene::ExecCmd (1228CA): a copy of the command runs in a queue of its own (Android) */
	void execCmd(Command *cmd, int interruptState);
	/** CScene::StopAllQueues (120C40); StoppedAllInteractions is not ported */
	void stopAllQueues();
	/** CScene::IsQueuesProcessed (11FB98): copies of the template queues run in the global list */
	bool isQueuesProcessed(bool ignoreInterruptState3) const;
	/** the order of CScene::RepopulateRenderables (123688), without selections and grids */
	void getRenderables(Common::Array<VisibleObject *> &result) const;
	/** CScene::IsAnyoneMoves (11FD24) */
	bool isAnyoneMoves() const;
	MessageQueue *getMessageQueueByName(const Common::String &name);

	void removeAni(AniObject *obj);
	/** CScene::RemoveCopies: the copies of the objects (copy id != 0) are removed and destroyed */
	void removeCopies();
	/** CScene::AddAni (122E60), takes ownership: a3 false = next free copy number, true = keeps it */
	void addAni(AniObject *obj, bool a3);
	/** the Windows games: addList2 also lists the animation in _renderableAnis */
	void addStaticAni(AniObject *obj, bool addList2);
	/** CScene::AddGameObject for a CPhysicalObject: the copy id, then the physics listener keeps it */
	void addPhysicalObject(PhysicalObject *object);
	/** CScene::FindPhysicalObject (11F896) */
	PhysicalObject *findPhysicalObject(uint id, int copyId) const;
	/** CScene::GetObjectsAmount (1224D8): the copy number of the next object with the id */
	int getObjectsAmount(int id);
	/** CScene::AddGameObject (123398): the copy number first, then the list; the XML load also
	 * counts the creation order (_objectOrder) for the z sort of equal z */
	void addGameObject(PictureObject *picture);
	void addGameObject(AniObject *ani);
	void addGameObject(Selection *selection);
	void addGameObject(GridObject *grid);
	void addGameObject(MessageQueue *queue);
	void addGameObject(Entrance &entrance);
	uint _objectOrder = 0;

	/** Scene_setPictureObjectsFlag4 (403F20): the pictures are shown (200408 hides them with false) */
	void setPictureObjectsFlag4(bool visible = true);
	PictureObject *findPictureObjectById(int objId, int flags);
	/** CScene::GetFirstPictureObject (11F79C), GetNextPictureObject (11F7B8): in map order */
	PictureObject *getFirstPictureObject() const;
	PictureObject *getNextPictureObject(const PictureObject *picture) const;
	/** CScene::FindVisibleObject: a picture, selection or animation by id and copy id */
	VisibleObject *findVisibleObject(int objectId, int copyId);
	/** CScene::FindVisibleObjectAnyCopy (11F7EC): the first object of the id, whatever the copy */
	VisibleObject *findVisibleObjectAnyCopy(int objectId);
	/** CScene::FindGridObject (1220DC): the grid, else the object of the visible map */
	VisibleObject *findGridObject(int objectId, int copyId);
	PictureObject *getPictureObjectByName(const Common::String &name, int keyCode);
	void removePicture(PictureObject *obj);
	/** CScene::RemoveSelection (122D88): out of the map and the render list, the object stays */
	void removeSelection(Selection *obj);
	void addPicture(PictureObject *picture);
	void preloadMovements(GameVar *var);

	/** CScene::GetVisObjsVHitInteract (122A9C): hit objects without flag 8, lowest z first */
	void getVisObjsVHitInteract(Common::Array<VisibleObject *> &result, float x, float y);
	/** CScene::GetVisObjVHitInteract (11FE6C): the first of them */
	VisibleObject *getVisObjVHitInteract(int x, int y);
	/** CScene::GetVisObjVHit (11FDE0): int points; the hit mask a4 is read by no Hit */
	VisibleObject *getVisObjVHit(int x, int y);
	/** CScene::FindAniObject (11F8A8): the hit object of the lowest z, no flag test */
	VisibleObject *findAniObjectAt(float x, float y);
	/** CScene::FindPictureObject (11F94C): the hit object of the lowest z, no flag test */
	VisibleObject *findPictureObjectAt(float x, float y);
	AniObject *findAniObjectAtPos(int x, int y);
	PictureObject *findPictureObjectAtPos(int x, int y);
	int getPictureObjectIdAtPos(int x, int y);
	/** The object under a point: the animation unless a picture is in front of it */
	VisibleObject *findGameObjectAtPos(int x, int y);

	void initObjectCursors(const char *name);

	/** CScene::Init (123748): the objects of _xmlDocument, in two passes and the children loop */
	void initFromDocument();
	/** CScene::CreateObjects (11F6AC): the builder's base objects, then its own */
	void createObjects(const XmlNode &node);

	/** Made from the XML node (IObjectBuilder::CreateBaseObjects 112F7C); the caller adds them */
	PictureObject *createPicture(const XmlNode &node);
	GridObject *createGrid(const XmlNode &node);
	Selection *createSelection(const XmlNode &node);
	/** The animation of the tag, not initialised (addAni clears the flags, so it comes first) */
	AniObject *createAni(const Common::String &tag);
	/** CScene::Init QUEUE and ENTRANCE (123748) */
	MessageQueue *createQueue(const XmlNode &node);
	Entrance createEntrance(const XmlNode &node);
	/** CScene::Init SOUND, BEHAVIORCONTROLLER, DIALOGCONTROLLER, PRELOAD: the scene keeps them */
	void createSound(const XmlNode &node);
	void createBehavior(const XmlNode &node);
	void createDialogController(const XmlNode &node);
	void createPreload(const XmlNode &node);
	/** CScene::Init GUIMNGR, ZCONTROLLER, MOTIONCONTROLLER, MCTL_COMPOUND (CFPController::InitMctl) */
	void createGuiManager(const XmlNode &node);
	void createZController(const XmlNode &node);
	void createMotion8Controller(const XmlNode &node);
	void createMctl(const XmlNode &node);

	void stopAllSounds();

  protected:
	template<typename T>
	void sortRenderables(Common::Array<T*> &list, uint startIndex = 0);
};

class SceneTag : public CObject {
 public:
	Common::String _tag;
	/** owned, but cannot use ScopedPtr because this object must be copyable */
	Scene *_scene;
	int16 _sceneId;
	/** the content is made (CScene::Init ran, loadScene); a shell of CreateContent has none */
	bool _initialized;

 public:
	SceneTag();
	/** SceneTag_ctor (42DC40, 200502): the tag of a scene that is made */
	explicit SceneTag(Scene *scene);
	~SceneTag() override;

	bool load(MfcArchive &file) override;
	void loadScene();
	/** CGame::CreateContent (FD88C): the file is parsed, CScene::CScene (12137C) */
	void createScene();
	/** CScene::Init (123748) of the shell: one step of the loop of CGame::OnShow */
	void initScene(const GameProject &project);
};

class SceneTagList : public Common::List<SceneTag>, public CObject {
 public:
	bool load(MfcArchive &file) override;
};

} // End of namespace NGI

#endif /* NGI_SCENE_H */
