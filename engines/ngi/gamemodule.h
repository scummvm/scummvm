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

#ifndef NGI_GAMEMODULE_H
#define NGI_GAMEMODULE_H

#include "common/error.h"
#include "common/path.h"
#include "common/rect.h"
#include "graphics/pixelformat.h"
#include "common/str.h"

namespace Common {
class Archive;
class SeekableReadStream;
}

namespace NGI {

namespace DT {
struct SceneSound;
}

namespace Barmalei {
class Core;
}

class AniObject;
class BehaviorController;
class Command;
class CursorController;
class GameLoader;
class InteractionController;
class MctlCompound;
class MfcArchive;
class MessageQueue;
class NGIEngine;
class Scene;
struct Entrance;

/** The panel of the inventory (Inventory_recalcItemPos, Inventory_render) */
struct InventoryLayout {
	int itemX;
	int hiddenTop;
	int panelWidth;
	int rowBottom;
	/** the picture at the cursor is kept inside the window */
	bool keepsPictureInWindow;
};

// What differs from game to game: the engine calls the module of the running game
// (createGameModule), never tests the game id. Hooks that few games use have a default.
class GameModule {
public:
	explicit GameModule(NGIEngine *vm) : _vm(vm) {}
	virtual ~GameModule() {}

	/** CGame::DoSetScene: the scene of the entrance becomes the current one */
	virtual bool doSetScene(const Entrance &entrance) = 0;
	/** The game state may be saved now */
	virtual bool canSaveGameState() = 0;
	/** The game state may be loaded (the XML games of 2015 and later, the games that have saves) */
	virtual bool canLoadGameState();
	virtual Common::Error loadGameState(int slot) = 0;
	virtual Common::Error saveGameState(int slot, const Common::String &description, bool isAutosave) = 0;

	// start and end

	/** GameProject::load: the version of the project data (the first game has none in the file) */
	virtual uint32 readProjectVersion(MfcArchive &file);
	/** Loads the game data and the start scene (scene -1: a save is loaded after it) */
	virtual bool loadGameData(int scene) = 0;
	virtual void restartGame() = 0;
	/** The restart of the game that the loop asks for (_needRestart) */
	virtual void restartFromLoop() = 0;
	virtual void freeGameLoader() = 0;
	/** The settings stored when the game ends */
	virtual void storeSettings() {}

	// the loop

	/** An update is due after this many ms */
	virtual bool updateDue(uint32 elapsed);
	/** The time of an update in ms */
	virtual uint32 frameMs();
	/** The game paces itself (updateDue, passDelay), the speed switch of the engine does not apply */
	virtual bool hasOwnTiming() { return false; }
	/** The wait at the end of a pass of the loop in ms */
	virtual uint32 passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates);
	/** The scene is rendered without a scene (the screen is cleared) */
	virtual void renderWithoutScene() {}
	virtual bool updateEvents() = 0;
	virtual void updateCursorCommon() = 0;
	/** The modal object is closed (the top one of the chain) */
	virtual void closeModalObject() = 0;
	/** CMessageQueue callback 1 (queue 16 finished): the autosave of the classic builds */
	virtual void messageQueueCallback1(MessageQueue *queue, int par) = 0;
	/** Queue_execCommand (401A20, 199705): the command that the queue took off runs */
	virtual void executeQueueCommand(MessageQueue *queue, Command *cmd);
	/** The behaviors of the animations */
	virtual BehaviorController *createBehaviorController();
	/** The loader of the game data (CGame, GameLoader) and its input controller */
	virtual GameLoader *createGameLoader();
	virtual CursorController *createInputController();
	/** The archive of a savegame counts the class and the object separately (several trees) */
	virtual bool savesSeveralTrees() { return false; }
	/** The global message handler 3 (the handler of the game replaces the common one) */
	virtual int (*messageHandler3())(Command *cmd);
	/** The messages of the global handler 4 that the game handles itself; true: handled */
	virtual bool handleUnk3Message(Command *cmd) { return false; }
	virtual bool handleSoundMessage(Command *cmd) { return false; }
	/** The message handler 4 of the game: the message that posts the head of a queue; true: handled */
	virtual bool handlePostQueueHead(Command *cmd) { return false; }
	/** kCmdStartMovement: before the movement starts (the movement -1 is picked at random) */
	virtual void onStartMovement(Command *cmd) {}
	/** kCmdHide and kCmdShow for an animation that the scene does not have (a picture of the id) */
	virtual void onHideMissingAni(Command *cmd) {}
	virtual void onShowMissingAni(Command *cmd) {}
	/** The scene of the id, null when there is none (the project of the game) */
	virtual Scene *findScene(int sceneId);
	/** The scenes are the repositories of the project, no current scene of the engine (debug tools) */
	virtual bool hasRepositoryScenes() { return false; }
	/** The update and the drawing of a frame; false: the engine does it */
	virtual bool updateScreen(uint32 elapsed) { return false; }
	virtual void updateScrollSpeed() {}
	/** The inventory is drawn in the scene (without the XML project) */
	virtual bool isInventoryDrawn();
	/** The size of the game screen (800 x 600 unless the game says otherwise) */
	virtual Common::Point screenSize() { return Common::Point(800, 600); }
	/** Where the area of the scene starts on the game screen (games of the 2000 engine) */
	virtual Common::Point playOrigin() { return Common::Point(); }
	/** The format of the virtual screen (the format of the host is the default) */
	virtual Graphics::PixelFormat screenFormat(const Graphics::PixelFormat &host);
	/** The virtual screen is created */
	virtual void screenCreated() {}
	/** Present area of the virtual screen with a conversion of the game; false: the engine converts */
	virtual bool presentArea(const Common::Rect &area, const Graphics::PixelFormat &host);
	/** The animation is drawn by the game (true) or by the engine */
	virtual bool renderAniObject(AniObject *ani) { return false; }
	/** The pictures of the animations are scaled by AniObject::_scale (false: drawn at their size) */
	virtual bool scalesAnimations() { return true; }
	/** The 32 bit pictures are blitted with the arithmetic of the Ngi32 DLL (vrtPutDib) */
	virtual bool usesVrtPutDib() { return false; }
	/** The state of an object for the interactions (the game variable of its name) */
	virtual int stateOfObject(const Common::String &name);
	virtual InteractionController *createInteractionController();
	virtual MctlCompound *createMctlCompound();
	/** The movie player: keys and mouse that end a video, the cursor, the start of a movie */
	virtual bool videoEndsOnKey() { return false; }
	virtual bool videoEndsOnMouse() { return false; }
	virtual bool videoHidesCursor() { return false; }
	virtual void onVideoPlayerCreated() {}
	virtual void onVideoPlay() {}
	virtual void onVideoEnd() {}
	/** The scene object of a scene file (createSceneObjectByClass 405EB0) */
	virtual Scene *createScene(int sceneId);
	/** The directory of the sounds of a scene in SOUNDS (loose waves) */
	virtual Common::String soundDirName(int sceneId);
	/** The sounds with the volume at the minimum hold no mixer channel (the mixer has 32 of them) */
	virtual bool cullsSilentSounds() { return false; }
	/** The most sounds that play at once, a start above it is dropped (32 mixer channels); 0 = none */
	virtual int maxSoundVoices() { return 0; }
	/** The file name on the host of a loose wave (the path is in the encoding of the game) */
	virtual Common::String waveFileName(const Common::String &path) { return path; }
	/** rsOpenLib: the library of a scene or of its waves (the .nl file of the name) */
	virtual Common::Archive *createLibrary(const Common::Path &name);
	/** A member that is a file of the game folder (the loose build); null when there is none */
	virtual Common::SeekableReadStream *openLooseFile(const Common::Path &name) { return nullptr; }
	/** The name of a member as the library has it (the directories of the name are dropped) */
	virtual Common::String memberName(const Common::String &name);
	/** The waves of a scene are in its .nls library (useSoundLibs 47FFF8), not loose files */
	virtual bool usesSoundLibs();
	/** The pan and volume of a sound by its animation are not touched without a current scene */
	virtual bool panNeedsScene() { return false; }
	/** The layout of the inventory panel (popovich 441A90, 441E90) */
	virtual InventoryLayout inventoryLayout() { return InventoryLayout{ 36, -72, 2, 10, false }; }
	/** The fade of a scene: the step of the brightness */
	virtual int sceneFadeStep() { return 20; }
	/** The debug tools list the NL files of the game folder and its subfolders up to this depth */
	virtual int archiveFolderDepth() { return 0; }
	/** The debug tools take a file of that lower case name for an NL file (.nl and .nls by default) */
	virtual bool isArchiveName(const Common::String &lowerName);
	/** Group and scene of an archive in a subfolder (lower case path), false: named by its folder */
	virtual bool describeArchive(const Common::String &lowerPath, Common::String &group, int &sceneId) { return false; }
	/** The member of the same archive that holds the palette of a picture; empty: the first palette */
	virtual Common::String picturePalette(const Common::String &member) { return Common::String(); }
	/** The NL files hold the scripts of a script driven game (.scn .ob .chr .fs .ngb .fad ...) */
	virtual bool hasScriptMembers() { return false; }
	/** The archives of the game have .ngb pictures and .fad shade tables (Archives tool) */
	virtual bool hasNgbMembers() { return false; }
	/** Scene sound lists a game keeps its own way (Sounds tool); false: the engine lists them */
	virtual bool collectSceneSounds(Common::Array<DT::SceneSound> &rows) { return false; }
	/** The running scene for the debug tools (_currentScene unless the game keeps its own) */
	virtual Scene *runningScene();
	/** The game of the Barmaley family that runs (the shared code asks for it), null for the others */
	virtual Barmalei::Core *activeGame() { return nullptr; }
	/** The game keeps several scenes of its project in memory at once */
	virtual bool keepsLoadedScenes() { return false; }
	/** The debug tools may read the animations of a scene from its NL file (.ani members) */
	virtual bool readsSceneArchives() { return false; }

protected:
	NGIEngine *_vm;
};

/** The module of the game that the engine runs */
GameModule *createGameModule(NGIEngine *vm);

} // End of namespace NGI

#endif
