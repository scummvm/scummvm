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

#ifndef NGI_MESSAGEQUEUE_H
#define NGI_MESSAGEQUEUE_H

#include "ngi/utils.h"
#include "ngi/gobject.h"
#include "ngi/inventory.h"
#include "ngi/gfx.h"
#include "ngi/sound.h"
#include "ngi/scene.h"
#include "ngi/vector2.h"

namespace NGI {

class Interact;

enum QueueFlags {
	kInGlobalQueue = 2,
	kBehaviorQueue = 8
};

/** Command kinds (Message::_cmd): the Windows numbers plus 64..77 (commandKindFromOriginal) */
enum CommandKind {
	kCmdNone = 0,
	kCmdStartMovement = 1,        // Android START_MOVEMENT
	kCmdSetAniQueue = 2,
	kCmdSetSceneY = 3,
	kCmdSetSceneX = 4,
	kCmdShow = 5,                 // Android SHOW
	kCmdHide = 6,                 // Android HIDE
	kCmdScrollScene = 7,
	kCmdStartAnimEx = 8,
	kCmdUnused9 = 9,              // no-op in the original
	kCmdShow2 = 10,
	kCmdUnused11 = 11,            // no-op; the dialog say of the 2005 build
	kCmdUnused12 = 12,            // no-op
	kCmdMessage = 17,             // Android MESSAGE, _messageNum selects the message
	kCmdPostQueueHead = 23,       // 200408: posts the first command of the queue of the ani
	kCmdQueue = 18,               // Android QUEUE
	kCmdMoveToStatic = 19,
	kCmdStartSliding = 20,        // Android START_SLIDING
	kCmdPlayIdle = 21,
	kCmdSetStatic = 22,           // Android STATIC
	kCmdShowFromScene = 27,
	kCmdSetFlags = 34,            // Android SET_FLAGS
	kCmdSound = 35,               // Android SOUND
	kCmdStartWalkTo = 51,
	kCmdDoSomeAnimation = 52,
	kCmdDoSomeAnimation2 = 53,
	kCmdObjectInteraction = 55,
	kCmdAddInvItem = 56,          // Android ADD_INV_ITEM
	kCmdRemoveInvItem = 57,       // Android REMOVE_INV_ITEM
	kCmdSetCursor = 58,
	kCmdDisableInput = 59,
	kCmdEnableInput = 60,
	kCmdUser = 63,                // Android USER
	// Only produced by the XML loader, not present in the Windows engine
	kCmdPause = 64,               // Android PAUSE
	kCmdSetScene = 65,            // Android SETSC
	kCmdMoveTo = 67,              // Android MOVETO
	kCmdTalk = 68,                // Android TALK
	kCmdMovie = 69,               // Android MOVIE
	kCmdFade = 70,                // Android FADE
	kCmdSetVesInteraction = 71,   // Android SET_VES_INTERACTION
	kCmdSetActiveInteraction = 72, // Android SET_ACTIVE_INTERACTION
	kCmdSetImpInteraction = 73,   // Android SET_IMPORTANCE_INTERACTION
	kCmdRemoveAllInv = 74,        // Android REMOVE_ALL_INV
	kCmdEnableBhvr = 75,          // Android ENABLE_BHVR
	kCmdPopScene = 76,            // Android POP_SCENE
	kCmdStopMovement = 77         // Android STOP_MOVEMENT
};

/** Messages of kCmdMessage (_messageNum) that the engine handles itself, not the scene MSG_* ids */
enum MessageKind {
	kMsgAniMovementStarted = 23,  // Windows only: posted by AniObject::startMovement / startSliding
	kMsgAniMovementEnded = 24,    // Windows only: posted by AniObject::stopMovement
	kMsgSetAniCallback = 25,
	kMsgClearPhaseMessage = 26,
	kMsgSetAniZ = 28,
	kMsgLButtonDown = 29,
	kMsgLButtonUp = 30,
	kMsgMouseMove = 31,
	kMsgUpdate = 33,              // Windows: all handlers; Android: scene handler only, _param in ms
	kMsgKeyDown = 36,             // also keymapper actions, _param is the action or key
	kMsgKeyUp = 37,
	kMsgPreloadScene = 61,
	kMsgSetScene = 62,
	kMsgResetDest = 64,           // Android MSG_RESETDEST
	kMsgInventory = 65,           // _auxParam selects slide (10) or item click (11)
	kMsgRButtonDown2004 = 38,     // 200408: the right button, handled as the left click without the scroll offset
	kMsgRButtonDown = 107
};

class Message : public CObject {
 public:
	int _cmd;
	int _parentId;
	int _x;
	int _y;
	int _z;
	int _sceneClickX;
	int _sceneClickY;
	int _invId;
	int _wait;
	int _param;
	int _auxParam;
	int _oneShot;
	int _armed;

 public:
	Message();

	Message(int parentId, int messageKind, int x, int y, int a6, int a7, int sceneClickX, int sceneClickY, int a10);
};

class XmlNode;

/** CCommand +4: std::map<std::string, std::string>, the names are compared with case */
typedef Common::HashMap<Common::String, Common::String> CommandParams;

class Command : public Message {
 public:
	Common::String _messageName;
	// Android: every attribute of the XML command (the original keeps them as named parameters).
	CommandParams _args;
	bool _mirror = false;
	/** START_MOVEMENT "reverse": the movement plays backwards (CAniObject::StartMovement a6) */
	bool _reverse = false;
	int _messageNum;
	/** bFree: 1 = the queue frees the command */
	int _freeWithQueue;
	int _excFlags;
	int _parId;

	Command();
	Command(Command *src);
	/** CCommand::CCommand(CmdCommand, bool) (10CA08) */
	Command(int kind, bool wait);
	/** CCommand::CCommand(CmdCommand) (10CA38) */
	explicit Command(int kind);
	/** CCommand::CCommand(CXmlNode &) (10EDBC) */
	explicit Command(const XmlNode &node);
	Command(int parentId, int messageKind, int messageNum, int x, int y, int a7, int a8, int sceneClickX, int sceneClickY, int a11);
	~Command() override {}

	bool load(MfcArchive &file) override;

	virtual Command *createClone();

	/** ExCommand_dropSpecial (46CE40, 200008): the command of the story start loses its object */
	void dropSpecial();

	/** CCommand::GetParamFloat: the attribute of the XML command, the default when it has none */
	float getParamFloat(const char *name, float defaultValue) const;
	/** CCommand::SetParamFloat (10F494): sets the attribute and keeps the x, y, z fields in step */
	void setParamFloat(const char *name, float value);
	/** CCommand::GetParamBool (10CCC8): "true", "1" or "yes", the default when it has none */
	bool getParamBool(const char *name, bool defaultValue) const;
	/** CCommand::GetParamString (10CD74): the attribute, the default when it has none */
	Common::String getParamString(const char *name, const Common::String &defaultValue) const;
	/** CCommand::GetParamVector2 (10CAE8): the parameters name + xSuffix and name + ySuffix */
	Vector2 getParamVector2(const char *name, const char *xSuffix, const char *ySuffix, float defaultX, float defaultY) const;
	/** CCommand::SetParamString (10F204) */
	void setParamString(const char *name, const Common::String &value);
	/** CCommand::SetParamBool (10FE7C): "1" or "0" */
	void setParamBool(const char *name, bool value);
	/** The parameters that CMessageQueueBuilder::AddCmdStartMove (EDBC0) sets: ani, move, copy ... */
	void setMovementParams(int aniId, int moveId, int copy, bool cycled, bool mirror, bool reverse, int stopFrame, int startFrame);
	/** The parameters of AddCmdStatic (EEA04) and of AddCmdHide (EDB00): ani or object, copy */
	void setStaticParams(int aniId, int staticId, int copy);
	void setHideParams(int objectId, int copy);
	/** x, y or z as a float of the parameters (as the original keeps them), else the field */
	float getPositionParam(const char *name, int field) const;
	/** CCommand::GetParamInt (10CBF0): the attribute, the default when it has none */
	int getParamInt(const char *name, int defaultValue) const;
	/** CCommand::SetParamInt (10F384): sets the attribute and the matching fields */
	void setParamInt(const char *name, int value);
	/** CCommand::SetObjectCopy (10F45C): the parameter "copy" */
	void setObjectCopy(int copyId);
	bool handleMessage();
	/** CMessageQueue::Execute: the handlers get the command, a scene message goes to its controller
	    by name (ExecuteCmdMsg); the queue polls it, the command is not deleted (>= 201501) */
	int dispatch();
	void sendMessage();
	void postMessage();
	void handle();

	void firef34();
	void setf3c(int val);
};

/** The kind of ours for the kind of the Android CCommand (+32), 0 for none */
int commandKindFromOriginal(int originalKind);

class ExCommand2 : public Command {
 public:
	PointList _points;

	ExCommand2(int messageKind, int parentId, const PointList &points);
	ExCommand2(ExCommand2 *src);

	ExCommand2 *createClone() override;
};

class ObjstateCommand : public Command {
 public:
	Common::String _objCommandName;
	int _value;

 public:
	ObjstateCommand();
	ObjstateCommand(ObjstateCommand *src);

	bool load(MfcArchive &file) override;

	ObjstateCommand *createClone() override;
};

/** CMessageQueue: a CGameObject (class id 6); ids above 32767 exist (QU_SC16_GIRLDRINK) */
class MessageQueue : public GameObject {
  public:
	/** the number in the list of the running queues (Windows: compact() of the global list) */
	int _listId;
	/** key in the queue map of the scene (CScene +212): the queue id, or the counter of AddQueue */
	uint _sceneKey = 0;
	CObject *_field_14;
	int _counter;
	int _field_38;
	int _isFinished;
	int _parId;
	int _flag1;
	/** +68: the interaction of the queue (CScene::AddInteractionQueue), else null */
	Interact *_interact = nullptr;
	/** +60: CScene::DeleteObjAfter when the queue stops */
	bool _deleteAfter = false;
	/** +64: the interrupt state (CanInterrupt, SetIntState); -1 until the first Run of an XML queue */
	int _interruptState = 0;
	/** +52: 0 stopped, 1 running (in Next), 2 waiting for the command, 3 paused (>= 201501) */
	int _state = 0;
	/** +56: the current command, -1 when not running; the commands stay in the queue */
	int _curIndex = -1;
	/** MessageQueue +48 (199705): the queue holds the commands of another queue and frees none of
	    them but the owned ones (_excFlags 2) */
	bool _sharesCommands = false;

  private:
	Common::List<Command *> _commands;

	/** MessageQueue_next (40A990) and MessageQueue_update (40A8D0), 199705 */
	void next1997();
	void update1997();
	/** MessageQueue_next (46DAE0) and MessageQueue_update (46D940), 200008 */
	void next2000();
	void update2000();

 public:
	MessageQueue();
	MessageQueue(int dataId);
	/** CMessageQueue::CMessageQueue(scene, deleteAfter, interruptState) (10C900) */
	MessageQueue(Scene *scene, bool deleteAfter, int interruptState);
	/** CMessageQueue::Init (10FFE0) */
	void init(const XmlNode &node) override;
	/** CMessageQueue::CheckId (10C72A): a queue without an id takes this one */
	void checkId(uint id);
	MessageQueue(MessageQueue *src, int parId, int field_38);
	~MessageQueue() override;

	bool load(MfcArchive &file) override;
	/** Android model: the state +52 is not 0 */
	bool isRunning() const { return _state != 0; }

	int getFlags() { return _objectFlags; }
	void setFlags(int flags) { _objectFlags = flags; }

	uint getCount() { return _commands.size(); }

	void addCommandToFront(Command *ex);
	void addCommandToEnd(Command *ex);
	void addCommand(int pos, Command *ex);
	Command *getCommandByIndex(uint idx);
	void removeCommand(uint idx, bool doFree);

	/** the commands of mq go to the end; from 201501 they are copied and mq is deleted */
	void mergeQueue(MessageQueue *mq);

	void setObjectCopy(int key1, int key2);

	/** MessageQueue_next (430A40, 200502): the dialog animations get the flag 0x80 around say */
	void wrapDialogRun();

	/** `ani` will own `this` if `run` returns true; from _gameVersion >= 201501 the scene owns the
	    queue (Scene::runQueueObject) and polls it in CScene::Update */
	bool run(AniObject *ani);
	void update();
	void next();

	/** The Android queue (>= 201501): Run (10F6F4) starts at the first command, Next (10F690) runs
	    them (Execute 10F59C) up to one that waits, Update (10FD44) polls it (UpdateCmd*) */
	void run(int interruptState);
	/** CMessageQueue::Next (10F690) */
	void nextCommand();
	/** CMessageQueue::Execute (10F59C) */
	void execute(Command *cmd);
	/** CMessageQueue::Update (10FD44) */
	void update(uint32 elapsed);
	/** CMessageQueue::UpdateCmdStartMove (10F740): the animation (all copies: one of them) stands */
	void updateCmdStartMove(Command *cmd);
	/** CMessageQueue::UpdateCmdStartSliding (10F81C) */
	void updateCmdStartSliding(Command *cmd);
	/** CMessageQueue::UpdateCmdQueue (10FBD8): the other queue is stopped */
	void updateCmdQueue(Command *cmd);
	/** CMessageQueue::UpdateCmdPause (10FCF8): the timer counts down by the elapsed ms */
	void updateCmdPause(Command *cmd, uint32 elapsed);
	void updateCmdMoveTo(Command *cmd);
	/** CMessageQueue::UpdateCmdSnd (10F984): the sound is not played any more */
	void updateCmdSnd(Command *cmd);
	/** CMessageQueue::UpdateUserCmd (10FA14): the controller says that the command is done */
	void updateUserCmd(Command *cmd, uint32 elapsed);
	/** CMessageQueue::ExecuteCmdPause (10F574): the timer starts at the delay */
	void executeCmdPause(Command *cmd);
	void executeCmdMoveTo(Command *cmd);
	/** CMessageQueue::ExecuteCmdQueue (10E390): CScene::RunQueue(scene, id, state, setHero) */
	void executeCmdQueue(Command *cmd);
	/** CMessageQueue::ExecuteCmdMsg (10D780): CScene::Message(scene, msg, param, queue) */
	void executeCmdMsg(Command *cmd);
	/** CMessageQueue::ExecuteCmdSetSc (10D908): PushScene or SetScene */
	void executeCmdSetSc(Command *cmd);
	/** CMessageQueue::ExecuteCmdSnd (10DA24): CSoundManager Play or Stop */
	void executeCmdSnd(Command *cmd);
	/** CMessageQueue::ExecuteCmdSetVesInteraction (10DACC), ExecuteCmdSetImpInteraction (10DBF0),
	    ExecuteCmdSetActiveInteraction (10DD28) */
	void executeCmdSetVesInteraction(Command *cmd);
	void executeCmdSetImpInteraction(Command *cmd);
	void executeCmdSetActiveInteraction(Command *cmd);
	/** CMessageQueue::ExecuteUserCmd (10E68C): the controller of the scene gets the command */
	void executeUserCmd(Command *cmd);
	/** CMessageQueue::ExecuteCmdAddInvItem (10DF08), ExecuteCmdRemoveInvItem (10DF68),
	    ExecuteCmdRemoveAllInv (10C81A) */
	void executeCmdAddInvItem(Command *cmd);
	void executeCmdRemoveInvItem(Command *cmd);
	void executeCmdRemoveAllInv(Command *cmd);
	/** CMessageQueue::ExecuteCmdSetFlags (10E14C), ExecuteCmdPopScene (10C82C) */
	void executeCmdSetFlags(Command *cmd);
	void executeCmdPopScene(Command *cmd);
	/** CMessageQueue::ExecuteCmdTalk (10D678), UpdateCmdTalk (10F918) */
	void executeCmdTalk(Command *cmd);
	void updateCmdTalk(Command *cmd);
	/** CMessageQueue::ExecuteCmdMovie (10DE64), UpdateCmdMovie (10F9FC) */
	void executeCmdMovie(Command *cmd);
	void updateCmdMovie(Command *cmd);
	/** CMessageQueue::ExecuteCmdFade (10CC48), UpdateCmdFade (10FBAC) */
	void executeCmdFade(Command *cmd);
	void updateCmdFade(Command *cmd);
	/** CMessageQueue::ExecuteCmdShow (10CE00), ExecuteCmdHide (10D184), ExecuteCmdStartMove (10D2C0),
	    ExecuteCmdStartSliding (10D49C), ExecuteCmdStopMovement (10E248), ExecuteCmdStatic (10E514),
	    ExecuteCmdEnableBhvr (10DFD0) */
	void executeCmdShow(Command *cmd);
	void executeCmdHide(Command *cmd);
	void executeCmdStartMove(Command *cmd);
	void executeCmdStartSliding(Command *cmd);
	void executeCmdStopMovement(Command *cmd);
	void executeCmdStatic(Command *cmd);
	void executeCmdEnableBhvr(Command *cmd);
	void pause();
	void resume();
	void finishNow();
	void tryInterrupt();
	bool isNeedSave();
	void setIntState(int state);
	int getCurCommandNum() const { return _curIndex; }
	Command *getCurCommand();
	/** CMessageQueue::IsCommand (10C76E): a command of this kind from the start (or current) on */
	bool isCommand(int kind, bool fromCurrent);
	/** CMessageQueue::CheckInterruptable (10C73A): every command that waits is a sound */
	bool checkInterruptable();

	void finish();

	void messageQueueCallback1(int par);

	bool checkGlobalExCommandList1();
	bool checkGlobalExCommandList2();

	int calcDuration(AniObject *obj);
	/** CMessageQueue::GetCommandNumByType: index of the first command of this kind, -1 if none */
	int getCommandNumByType(int kind);
	/** CMessageQueue::CanInterrupt (10C7A0): state 0 allows it, 1 while no START_MOVEMENT is left */
	bool canInterrupt();
	/** CMessageQueue::Stop (10C838) / Interrupt (10C882): the remaining commands are dropped and
	    the queue ends; CGame::OnStopQueue and CScene::DeleteObjAfter are not called */
	void stop(bool silent);
	virtual void interrupt(bool silent) { stop(silent); }
	/** CMessageQueue::SetObjectCopy (10F470): the copy of every command, or of those with the key */
	void setObjectCopyAll(int copyId);
	void setObjectCopyForId(int objId, int oldCopyId, int newCopyId);

	int activateExCommandsByKind(int kind);
};

/** CMctrlMessageQueue (1AD824): queue of a motion controller walk, interrupt sends MSG_RESETDEST */
class MctrlMessageQueue : public MessageQueue {
public:
	MctrlMessageQueue(Scene *scene, bool deleteAfter, int interruptState) : MessageQueue(scene, deleteAfter, interruptState) {}

	void interrupt(bool silent) override;
};

class GlobalMessageQueueList : public Common::Array<MessageQueue *> {
public:
	MessageQueue *getMessageQueueById(int id);
	void deleteQueueById(int id);
	void removeQueueById(int id);
	void disableQueueById(int id);
	/** GlobalMessageQueueList_deleteAllById (403F60): the queues of the data id and their commands */
	void deleteAllById(int dataId);
	/** `msg` becomes owned by `this` */
	void addMessageQueue(MessageQueue *msg);
	void clear();

	int compact();

	/** dword_4E95A0 (200008): a queue that ends deletes its parent instead of going on with it */
	bool _deleteParent = false;
};

struct MessageHandler {
	int (*callback)(Command *cmd);
	int16 id;
	int16 padding6;
	int index;
	MessageHandler *nextItem;
};

bool removeMessageHandler(int16 id, int pos);
void updateMessageHandlerIndex(MessageHandler *msg, int offset);
void addMessageHandler(int (*callback)(Command *), int16 id);
MessageHandler *getMessageHandlerById(int16 id);
bool allocMessageHandler(MessageHandler *where, int16 id, int (*callback)(Command *), int index);
int getMessageHandlersCount();
bool addMessageHandlerByIndex(int (*callback)(Command *), int index, int16 id);
bool insertMessageHandler(int (*callback)(Command *), int index, int16 id);
void clearMessageHandlers();
void processMessages();
void updateGlobalMessageQueue(int id, int objid);
void clearMessages();
/** exCommandList_removeByParId (4328E0): the pending commands of the queue (_parId), the count */
int exCommandList_removeByParId(int parId);
/** exCommandList_removeByCmdAndNum (432940): the pending commands of kind and number, the count */
int exCommandList_removeByCmdAndNum(int cmd, int messageNum);
void clearGlobalMessageQueueList();
void clearGlobalMessageQueueList1();
/** Id of a queue of the Android build (_gameVersion >= 201509); never given twice */
int newQueueId();

bool runQueue(int queueId, int flags);
bool runQueueByIdWithAni(AniObject *obj, int queueId, int flags, Scene *scene = nullptr);
void postExCommand(int parentId, int keyCode, int x, int y, int f14, int f20);

} // End of namespace NGI

#endif /* NGI_MESSAGEQUEUE_H */
