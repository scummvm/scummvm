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

#ifndef NGI_LOSTPILOTS_FRAMEWORK_H
#define NGI_LOSTPILOTS_FRAMEWORK_H

#include "common/scummsys.h"

#include "common/array.h"
#include "common/path.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/aw/lostpilots/lostpilots.h"
#include "ngi/aw/lostpilots/classes.h"

// Code of lostpilots.exe; names are those of its IDB
// The classes are in classes.h.

namespace NGI {

class Command;
class GameVar;
class Message;
class MessageQueue;
struct MessageHandler;
class Scene;
struct Entrance;

namespace Lostpilots {

// The entry points of the engine (ngi.cpp, scenes.cpp, scene.cpp, input.cpp, messages.cpp)
// game_init (412770): the start of the game, boot is the boot parameter (0 = default start)
bool load(int boot);
// the project has no doSetScene: the entry only keeps the engine from running the Full Pipe code
bool doSetScene(const Entrance &entrance);
bool restartGame();
void GameLoader_freeMem();
// updateEvents: the events of the window (mainWindowProc 4091D0)
bool updateEvents();
// frame_tick (413DF0): true when a frame has to be run, elapsedMs since the last one
bool updateDue(uint32 elapsedMs);
// frame_tick (413DF0) with project_update (413DD0) and frame_render (413D00)
void updateScreen(uint32 elapsedMs);
// dword_5161C0: the step mode of the debug key
extern int g_stepMode;
// CInputController_onKey (45C7E0)
void CInputController_onKey(CInputController *controller, int msg, int wParam, int lParam);
extern int g_frameMs; // the measured frame time that is handed to the update (the physics step is ms * 0.001)
// The scene object of a scene id
Scene *createSceneObject(int sceneId);
void updateCursorCommon();
// messageQueueCallback1
void messageQueueCallback1(MessageQueue *queue, int par);
// the modal object on top has closed
void modalClosed();
// The original has no saves: the level select is the registry value LastLevel
bool canSaveGame();
// settings_save: the volumes and the key table
void storeVolumeToRegistry();

// The XML data layer: the nodes of lostpilots.axml, repo*.xml and scene*.xml are GameVar trees
// (popovich/xmlreader.cpp), children are _subVars, attributes _firstChild.
// Every class reads its m_* members in serialize (slot 5, load direction only).
// Serializable_memberName (450CE0): the attribute of a member, "m_nId" is "nId"
const char *Serializable_memberName(const char *name);
// Serializable_className (450D50): the node name of a class, "CAwPicture" is "AWPICTURE"
const char *Serializable_className(const char *name);
// Serializable_createByName (450EA0, 450DB0): the object of the class of a node name, or null
CSerializable *Serializable_createByName(const char *nodeName);
// isKindOf (451140): the MFC IsKindOf with the class name of the CRuntimeClass
bool isKindOf(const CSerializable *object, const char *className);
// the sub node of a member: GameVar_findSubVarByAttrString(node, className, "sName", memberName)
GameVar *Serializable_findMember(GameVar *node, const char *member);
// the load direction of an embedded object: the member node is serialized if it is there
void Serializable_loadMember(GameVar *node, const char *member, CSerializable *object, int flag);
// the load direction of an ARRAY node: one object per child, made by the node name
void Serializable_loadArray(GameVar *node, const char *member, Common::Array<CSerializable *> &array, int flag);
// GameVar_getAttrInt (415EE0), GameVar_getAttrAsFloat (415F30), GameVar_getAttrString (415F60)
int Serializable_getInt(GameVar *node, const char *member);
double Serializable_getFloat(GameVar *node, const char *member);
// null becomes the empty string (CString::operator= of a null pointer)
Common::String Serializable_getString(GameVar *node, const char *member);

// The project (CProject, global at 5161C4)
CProject *getProject();                                 // 456B20
void setProject(CProject *project);                     // 456B40
CAwModalObject *getCurrentSceneEntry();                 // 456B30
int getProjectFlags();                                  // 456B50
WinPoint getCursorPos();                                // 456B70
// vrtPutText with the font 1 / font 2 of the project (456BA0, 456BD0)
void drawText(const char *text, int x, int y);
void drawText2(const char *text, int x, int y);
// project_sendKey (456C00): the message handler 16727 of the project
int project_sendKey(Command *message);
// getMessageHandlerByIndex (41E590)
MessageHandler *getMessageHandlerByIndex(int index);
// dword_5150B4: the sound volume of the effects, -10000 to 0
extern int g_sfxVolume;
// dbl_516060
extern double g_vectorLength;
// dist2d (452390)
double dist2d(const WinPoint &a, const WinPoint &b);
// nextPowerOfTwo (48B140), randomRange (48B1C0)
int nextPowerOfTwo(int value);
int randomRange(int a, int b);

} // End of namespace Lostpilots

} // End of namespace NGI

#endif
