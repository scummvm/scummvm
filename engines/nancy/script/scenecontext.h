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

#ifndef NANCY_SCRIPT_SCENECONTEXT_H
#define NANCY_SCRIPT_SCENECONTEXT_H

#include "common/array.h"
#include "common/hash-str.h"
#include "common/keyboard.h"
#include "common/str.h"

#include "engines/nancy/script/types.h"

#ifdef ENABLE_NANCY_V5
#include "engines/nancy/script/v5/streamtree.h"
#endif

struct lua_State;

namespace Nancy {

struct NancyInput;
struct ViewTransform;

namespace Script {

class LuaState;
class Record;
struct RefImage;
class ConvoRecord;
class GraphNode;
struct ConvoResponse;
class SummaryRecord;

// One scene of a stream in Nancy19 and up, where it takes the place of the action
// records read from a scene's IFF. A scene is a Lua script, which is run once to
// make its records, and then kept around for the functions the records call.
// Every scene has an interpreter of its own, so the scripts of two scenes share
// nothing but what the engine keeps for them.
class SceneContext {
public:
	SceneContext(const Common::String &streamName, const Common::String &sceneName, uint frame, int32 zOffset);
	~SceneContext();

	// Runs the scripts every scene includes, and compiles the script of the
	// scene. Returns false when it is missing or doesn't compile.
	bool load();

	// Runs the script of the scene, once the scene that was there before has
	// ended. Returns false when it doesn't make a summary.
	bool activate();

	// Whether the script of the scene is running for the first time, before
	// the scene belongs to its stream
	bool isLoading() const { return _isLoading; }

	// One frame, which lasted the given number of seconds
	void run(double elapsedTime);
	void handleInput(NancyInput &input);

	// The keys that went down or up in a frame, as the records hear of them
	struct KeyEvent {
		int event;
		Common::KeyCode key;
	};

	void takeKeyEvents(const NancyInput &input, Common::Array<KeyEvent> &events);

	// Tells the records that the game is about to be saved under the given name
	void onSave(const Common::String &saveName);

	// Tells the records that the scene is being left, while the game goes on.
	// They use it to undo what they did to the rest of the game, the UI for one.
	void end();

	// The scene is being deleted
	bool isEnding() const { return _isEnding; }

	// Puts what the records draw back on the screen
	void registerGraphics();

	// The Ref image of that name, which the records of the scene share. Places
	// outside of it take the nearest pixel.
	const RefImage *loadRef(const Common::String &name);

	// Hands a message to the scene when it is the one it names, and to the
	// records that go by that name otherwise, until one of them takes it.
	// Returns false when the message is for neither.
	bool receiveMessage(const Message &message, bool &wasTaken);

	lua_State *getLua() const;

	// A new record only joins the scene at the start of the next frame. Until then
	// it doesn't run, isn't drawn, and scripts that go over the records of the scene
	// don't come across it.
	void addRecord(Record *record) { _newRecords.push_back(record); }
	bool hasRecords() const { return !_records.empty() || !_newRecords.empty(); }
	const Common::Array<Record *> &getRecords() const { return _records; }

	// The records in the order they get the input in, the frontmost first
	const Common::Array<Record *> &getInputOrder() const { return _inputOrder; }

	// For the debugger: the global a script keeps the record in, like "doorNAV",
	// or an entry of a table in one, like "laptopSFX[2]"; empty for none
	Common::String findGlobalName(const Record *record) const;

	// The record that describes the scene, which is always the first one
	SummaryRecord *getSummary() const { return _summary; }

	const Common::String &getStreamName() const { return _streamName; }
	const Common::String &getSceneName() const { return _sceneName; }
	uint getFrame() const { return _frame; }
	void setFrame(uint frame) { _frame = frame; }
	int32 getZOffset() const;

	// Scene:PauseStream and Scene:ResumeStream, Lights, Camera, Curses. The
	// records get paused or go on at the start of the next frame.
	void requestStreamPause(bool isPaused) { _streamPauseRequest = isPaused ? kRequestPause : kRequestResume; }

	// Whether the stream is paused, or is about to be
	bool isPausedByScript() const {
		return _streamPauseRequest == kRequestNone ? _isStreamPausedByScript : _streamPauseRequest == kRequestPause;
	}

#ifdef ENABLE_NANCY_V5
	// Nancy26: the stream of the scene was put at another place among the
	// others, so everything it draws goes elsewhere
	void onBandChanged();

	// Nancy26: what the stream of the scene says about all its records
	bool isStreamEnabled() const;
	bool isStreamVisible() const { return !_streamState || _streamState->isVisible; }
	bool isStreamPaused() const { return _streamState && _streamState->isPaused; }
#endif

	// Nancy21: the zoom of the stream the scene is in
	const ViewTransform *getViewTransform() const;

	// The seconds the scene has been running for
	double getTime() const { return _time; }
	double getElapsedTime() const { return _elapsedTime; }	// of the last frame

	// Nancy31: whether Lua only collects garbage once a frame, as it always
	// does from Nancy20 on, or whenever it likes
	bool isGCThrottled() const { return _isGCThrottled; }
	void setGCThrottled(bool isThrottled);

	// Enhancement: skips the movies that are playing. They are played through
	// a frame at a time, without their sounds, so that everything the scripts
	// tie to them still happens. Returns false when there is nothing to skip.
	bool skipMovies();
	bool isSkipping() const { return _isSkipping; }

	// Enhancement: ends what the characters of the scene are saying. Returns false
	// when nobody is talking.
	bool skipSpeech();

	// The conversation of the scene, once one has begun
	ConvoRecord *getConvo() const { return _convo; }
	void setConvo(ConvoRecord *convo) { _convo = convo; }

	// Keeps a response the scripts made for as long as the scene lasts
	void addConvoResponse(ConvoResponse *response) { _convoResponses.push_back(response); }

	// The panels a scene adds to the UI call into its scripts, so they go when it does
	void setMakesUI() { _makesUI = true; }

	// Nancy21: a new node to group records under, which lasts as long as the scene.
	// A Transformer record owns the one it is.
	GraphNode *createGraphNode(Record *owner = nullptr);

	// Lets the records under a node know that it changed its z or transform,
	// once the frame is over
	void onGraphNodeChanged(GraphNode *node);
	void applyGraphNodeChanges();

	// Runs another script as a part of this scene. From Nancy20 on, a script
	// that the scene already included is left out, since scripts include each
	// other, e.g. ThemeManager_SC and ThemeControls_SC in Nancy22.
	bool include(const Common::String &name);

	// Changes the scene of a stream; no name stands for the one this scene is in
	void changeScene(const Common::String &streamName, const Common::String &sceneName, uint16 frame);

	// Scripts can take over parts of what a scene does by setting functions
	// on the "Scene" object. Takes the function at the top of the stack.
	void setSceneFunction(const char *name);

	// Nancy22: keeps the function at the top of the stack, which describes the
	// manager of that name for the debugger. Returns false when the name is taken.
	bool addManager(const Common::String &name);
	void getManagerNames(Common::Array<Common::String> &names) const;

	// What the function of a manager gives, or the error it ran into. Returns
	// false when the scene has no manager of that name.
	bool describeManager(const Common::String &name, Common::String &text);

	// Where the mouse is in the viewport. Returns whether it is inside of it.
	static bool getViewportMouse(const NancyInput &input, Common::Point32 &point);

private:
	bool callSceneFunction(const char *name, int numArgs);
	void pushMessage(const Message &message);
	void runFrame(double elapsedTime);
#ifdef ENABLE_NANCY_V5
	void updateDrawRanks();	// Nancy26
#endif
	void deleteDroppedRecords();
	void applyStreamPause();
	void renderAttachment();
	bool hasSkippableRecord() const;
	void pushSceneFunctions();
	void sendMouseEvent(int event, const Common::Point32 &point, bool inViewport);
	void sendKeyEvent(int event, Common::KeyCode key);

	enum StreamPauseRequest {
		kRequestNone,
		kRequestPause,
		kRequestResume
	};

	Common::String _streamName;
	Common::String _sceneName;
	StreamPauseRequest _streamPauseRequest = kRequestNone;
	bool _isStreamPausedByScript = false;
	bool _isEnding = false;
	bool _isLoading = false;
	uint _frame;
	int32 _zOffset;

#ifdef ENABLE_NANCY_V5
	const StreamNodeState *_streamState = nullptr;	// Nancy26
#endif

	LuaState *_lua;
	Common::Array<Record *> _records;
	Common::Array<Record *> _newRecords;
	Common::Array<Record *> _inputOrder;	// the records, in the order the player's input goes to them
	SummaryRecord *_summary = nullptr;
	ConvoRecord *_convo = nullptr;
	Common::Array<ConvoResponse *> _convoResponses;
	Common::Array<GraphNode *> _graphNodes;
	Common::Array<GraphNode *> _changedNodes;	// since the last frame
	Common::HashMap<Common::String, RefImage *, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _refs;
	Common::HashMap<Common::String, bool, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _includedNames;

	struct ManagerFunction {
		Common::String name;
		int reference;	// in the registry
	};

	Common::Array<ManagerFunction> _managers;

	double _time = 0.0;
	double _elapsedTime = 0.0;
	bool _isGCThrottled = true;
	bool _hasRunOnce = false;
	bool _makesUI = false;
	bool _isSkipping = false;
	bool _hasChangedScene = false;

	// The keys records were told are down
	uint16 _heldMoveKeys = 0;
	Common::Array<Common::KeyCode> _pressedKeys;
};

} // End of namespace Script
} // End of namespace Nancy

#endif // NANCY_SCRIPT_SCENECONTEXT_H
