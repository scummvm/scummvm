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

#ifndef TOPGUN_GAMES_MOL_LINMGR_H
#define TOPGUN_GAMES_MOL_LINMGR_H

#include "common/array.h"
#include "common/list.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kLinMgrFunctionCount = 21,
	kLinMgrMaxArguments = 16,
	kLinMgrMaxRunArguments = 6,
	kLinMgrWaveResourceType = 12,
	kLinMgrGroupResourceType = 16,
	kLinMgrQueueResourceType = 18,
	kLinMgrScriptResourceType = 19,
	kLinMgrSpriteResourceType = 20,
	kLinMgrCommandScript = 1,
	kLinMgrCommandGroupScript = 2,
	kLinMgrCommandWave = 3,
	kLinMgrCommandMarker = 4,
	kLinMgrCommandOverrideLevel = 0x700,
	kLinMgrCommandResetLevel = 0x701,
	kLinMgrCommandSetDefaultLevel = 0x702,
	kLinMgrCommandSetIdleAtEnd = 0x703,
	kLinMgrNotifySequenceBegin = 500,
	kLinMgrNotifyCommandBegin = 501,
	kLinMgrNotifyCommandEnd = 502,
	kLinMgrNotifySequenceEnd = 503,
	kLinMgrNotifyMarker = 504
};

enum LinMgrFunction {
	kLinMgrFunctionInit,
	kLinMgrFunctionDefineObject,
	kLinMgrFunctionAddSprite,
	kLinMgrFunctionAddWave,
	kLinMgrFunctionOverrideLevel,
	kLinMgrFunctionResetLevel,
	kLinMgrFunctionSetDefaultLevel,
	kLinMgrFunctionEnableIdleAtEnd,
	kLinMgrFunctionCallback,
	kLinMgrFunctionAbort,
	kLinMgrFunctionSequenceAppend,
	kLinMgrFunctionSequencePlay,
	kLinMgrFunctionSequencePlaySingle,
	kLinMgrFunctionGoToMarker,
	kLinMgrFunctionSetAnimationHook,
	kLinMgrFunctionIsAnimating,
	kLinMgrFunctionIsAborting,
	kLinMgrFunctionCleanUp,
	kLinMgrFunctionBeginAnimation,
	kLinMgrFunctionEndAnimation,
	kLinMgrFunctionPlay
};

struct LinMgrObject {
	int32 id = 0;
	int32 sprite = 0;
	int32 idleQueue = 0;
	int32 level = 0;
	int32 defaultLevel = 0;
};

struct LinMgrSpriteEntry {
	int32 objectId = 0;
	int32 current = 0;
	int32 pending = 0;
	int32 pendingQueue = 0;
	int32 idleAtEnd = 0;
};

struct LinMgrCommand {
	int32 id = 0;
	int32 type = 0;
	int32 hasScript = 0;
	int32 script = 0;
	int32 waveFlag = 0;
	int32 groupId = 0;
	int32 value = 0;
	Common::Array<int32> arguments;
	Common::Array<int32> waves;
	bool retired = false;
};

typedef Common::List<LinMgrCommand> LinMgrCommandList;
typedef Common::List<LinMgrSpriteEntry> LinMgrSpriteEntryList;
typedef Common::List<LinMgrObject> LinMgrObjectList;

struct LinMgrContext {
	bool ready = false;
	int32 animating = 0;
	int32 aborting = 0;
	int32 hookValid = 0;
	LinMgrCommandList commands;
	LinMgrSpriteEntryList spriteEntries;
	LinMgrObjectList objects;
	LinMgrCommand *current = nullptr;
	LinMgrCommand *previous = nullptr;
	LinMgrCommand *chainMark = nullptr;
	int32 notifyScript = 0;
	int32 hookScript = 0;
	int32 playWaveScript = 0;
	int32 stopWaveScript = 0;
	int32 playSingleWaveScript = 0;
	int32 sequenceId = 0;
	int32 firstArgument = 0;
	int32 defaultLevel = 0;
};

class LinMgrPlugin : public Plugin32 {
public:
	LinMgrPlugin(PluginServices32 *host);
	~LinMgrPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;

private:
	PluginServices32 *_host;
	LinMgrContext *_context = nullptr;
	uint32 _callDepth = 0;
	bool _freePending = false;

	// Lifecycle
	bool initPluginContext();
	void freePluginContext();
	bool pluginSubsystemsInit();
	void pluginSubsystemsFree();
	bool linearStateInit();
	void linearStateFree();

	// Lists
	LinMgrCommand *commandHead();
	LinMgrCommand *commandNext(LinMgrCommand *command);
	LinMgrCommand *findCommand(int32 id);
	LinMgrSpriteEntry *findSpriteEntry(int32 id);
	LinMgrObject *findObject(int32 id);
	void retireCommands();
	void deleteRetiredCommands();

	// Commands
	int32 runFunction(int function, const int32 *values, uint32 count);
	bool checkResourceType(int32 id, int32 type);
	int32 resolveSpriteHandle(int32 id);
	void advanceOnCallback();
	int32 runScript1WithValue(int32 value);
	int32 runScript2WithValue(int32 value);
	int32 runScript3WithValue(int32 value);
	void freeCommandArguments(LinMgrCommand &command);
	void replayLevelCommand(const LinMgrCommand &command);
	void startSequence();
	void beginAnimationState();
	void runNextCommand();
	void endAnimationState();
	int32 stepCommand(int32 begin);
	LinMgrCommand *preloadGroupChain(LinMgrCommand *first, int32 load);
	int32 notifySequence(int32 code, int32 value);
	int32 runCommandScript(LinMgrCommand *command);
	void preloadSpriteEntry(const LinMgrSpriteEntry &entry);
	void releaseSpriteEntry(LinMgrSpriteEntryList::iterator entry, int32 force);
	void applySpriteEntry(LinMgrSpriteEntry &entry);
	void stopWaveEntry(int32 wave);
	void preloadWaveEntry(int32 wave);
	void preloadCommand(LinMgrCommand *command);
	void releaseCommand(LinMgrCommand *command);
	void applyCommandSprites(LinMgrCommand *command);

	// Functions called by scripts
	int32 scriptInit(int32 first, int32 playWave, int32 stopWave, int32 playSingleWave);
	int32 scriptDefineObject(int32 id, int32 sprite, int32 queue, int32 level, int32 now);
	int32 scriptAddSprite(int32 objectId, int32 sprite, int32 queue);
	int32 scriptAddWave(int32 wave, int32 flag);
	int32 scriptOverrideLevel(int32 objectId, int32 level);
	int32 scriptResetLevel(int32 objectId);
	int32 scriptSetDefaultLevel(int32 level);
	int32 scriptEnableIdleAtEnd(int32 objectId, int32 flag);
	int32 scriptCallback();
	int32 scriptAbort();
	int32 scriptSequenceAppend(const int32 *values, uint32 count);
	int32 scriptSequencePlay(int32 script, int32 id);
	int32 scriptSequencePlaySingle(const int32 *values, uint32 count);
	int32 scriptGoToMarker(int32 id);
	int32 scriptSetAnimationHook(int32 script);
	int32 scriptIsAnimating();
	int32 scriptIsAborting();
	int32 scriptCleanUp();
	int32 scriptBeginAnimation();
	int32 scriptEndAnimation();
	int32 scriptPlay();
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_LINMGR_H
