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

#ifndef NANCY_SCRIPT_RECORD_H
#define NANCY_SCRIPT_RECORD_H

#include "common/keyboard.h"
#include "common/str.h"

#include "engines/nancy/script/mathtypes.h"

struct lua_State;

namespace Nancy {

struct NancyInput;

namespace Script {

class Animator;
class BlendStages;
class GraphNode;
class SceneContext;
struct RecordNodeState;

// The types of records a script can make, in the order of their names
enum RecordType {
	kRecordNavLogic		= 0,
	kRecordSummary		= 1,
	kRecordOverlay		= 2,
	kRecordMovie		= 3,
	kRecordSound		= 4,
	kRecordVideoConvo	= 5,
	kRecordSoundConvo	= 6,
	kRecordText			= 7,
	kRecordOverride		= 8,
	kRecordParticle		= 9,
	kRecordAnimOverlay	= 10,
	kRecordPhysics		= 11,	// Nancy21
	kRecordXsheet		= 12,	// Nancy22
	kRecordTransformer	= 13,	// Nancy22
	kRecordTimer		= 14,	// Nancy24
	kRecordHotspot		= 15,	// Nancy26
	kRecordSink			= 16,
	kRecordButton		= 17,
	kRecordEditBox		= 18,
	kRecordRadioButton	= 19,
	kRecordCheckBox		= 20,
	kRecordSlider		= 21,
	kRecordOverlayCombiner	= 22,	// Nancy29
	kRecordFlashlight	= 23,	// Lights, Camera, Curses
	kRecordAchievement	= 24,	// Nancy21

	kNumRecordTypes		= 25
};

// What the player does that records get told about
enum RecordEvent {
	kEventLeftClick		= 0,
	kEventRightClick	= 1,
	kEventLeftDown		= 2,
	kEventLeftUp		= 3,
	kEventRightDown		= 4,
	kEventRightUp		= 5,
	kEventKeyDown		= 6,
	kEventKey			= 7,
	kEventKeyUp			= 8,

	kNumRecordEvents	= 9
};

// One of the things a scene of Nancy19 and up is made of, the way action records
// were before. A scene's script makes its records by handing tables to the "AR"
// object:
//
//   door_HS = AR:NavLogic({ onScreen = Rect:New(...), scene = 2010,
//                           active = function() return Flags.Got_Key end })
//
// There are only a handful of kinds, since what used to take a record type of its
// own is now written in the scripts themselves. A record is active while its
// "active" value, or the function in its place, says so; an active record runs
// every frame until it calls itself done. Scripts read each other's "active" and
// "done" to chain records together.
//
// Besides the fields its kind knows, a record keeps whatever else a script
// stores in it. That includes the functions the engine calls at certain points
// (RunOnce, OnDone, OnReset...), which every kind of record can have.
class Record {
public:
	Record(SceneContext &context, const char *typeName);
	virtual ~Record();

	const char *getTypeName() const { return _typeName; }

	// Where what the record draws goes among the things at the same z
	uint32 getDrawOrder() const { return _drawOrder; }

	// Once a frame, the records made since the last one join the others
	void join() { _hasJoined = true; }

	// Which of the types above the record is
	virtual RecordType getType() const = 0;

	SceneContext &getContext() const { return _context; }

	// Takes over the fields of the table that made the record
	void create(int tableIndex);

	// Pushes an object for the scripts that stands for this record
	void push();

	// Nancy20: a record made with "scriptOwns" lives only as long as scripts can
	// still reach it. Once the last object standing for it has been collected, it
	// stops and is taken out of the scene.
	void onObjectCollected();
	bool isDropped() const { return _isDropped; }

	// One frame. Times are in seconds.
	void update(double sceneTime, double elapsedTime);

	// The record has done its job, and stops running
	void finish();

	// Makes a record that ran start over. Only some kinds can.
	bool reset();

	// Nancy22: works like reset(), but makes the record active as well
	bool restart();

	// Draws an active record right away, where its transform puts it on the
	// screen. Scripts do this for what hangs off the cursor.
	void render();

	// A record another one keeps for later stays out of the way until it is
	// released, and then runs right away
	void hold();
	void release();

	// The game is about to be saved under the given name, which is when the
	// records that keep something across scenes store it. The name is empty
	// when the scene is left.
	virtual void onSave(const Common::String &saveName) {}

	// The scene of the record is being taken down. Nancy26 lets every record's
	// script know with OnDie; before, only an Override has it.
	virtual void onDie();

	// Whether messages sent to the given name are for this record
	virtual bool hasMessagingName(const Common::String &name) { return false; }

	bool isActive() const;
	bool isDone() const { return _isDone; }

	// Lights, Camera, Curses: the stream of the record was paused. The record
	// stays where it is and is still drawn, but doesn't run or hear the player.
	void setStreamPaused(bool isPaused);
	bool isStreamPaused() const { return _isStreamPaused; }

	// Lights, Camera, Curses: a masked record doesn't show where a Flashlight
	// record drawn before it lights the scene up
	bool isMasked() const { return _isMasked; }
	bool hasStarted() const { return _hasStarted; }
	bool hasRunOnce() const { return _hasRunOnce; }
	// Counted from the node the record is under, when it is under one
	double getZ() const;
	double getLocalZ() const { return _z; }

	// Puts the record no closer to the player than the given z
	void limitZ(double z);

	// Reads or writes one of the fields of the record on behalf of a script.
	// The key is at stack index 2, and a new value at 3.
	int getScriptField();
	int setScriptField();

	// What scripts stored in the record under a name, which the fields of its
	// kind don't go through. AR:GetActualField (Nancy24) reads it.
	void pushStoredValue(const char *name);

	// Nancy24: clears everything scripts stored in the record, the function
	// that says whether it is active as well
	void clean();

	// Calls a function a script stored in the record, with the record itself in
	// front of the arguments on the stack. Returns false when there is no such
	// function, or when it failed; no results are left then.
	bool callFunction(const char *name, int numArgs = 0, int numResults = 0);

	// What the player does goes to every record that is active, as a call to
	// the function a script gave the record for it, or to what the kind of
	// record does by itself. Positions are in the coordinates of the viewport.
	// A click, a key and the cursor are up to the first record that takes them.
	void sendMouseMove(const Common::Point32 &point, bool inViewport);
	bool sendChangeCursor(const Common::Point32 &point, bool inViewport, uint &cursorType, bool &isHot);
	bool sendMouseEvent(RecordEvent event, const Common::Point32 &point, bool inViewport);
	bool sendKeyEvent(RecordEvent event, Common::KeyCode key);
	void sendMouseScroll(const Common::Point32 &point, bool inViewport, int notches);

	// Where the record puts what it shows, for the kinds that show something,
	// after the nodes it is under moved it
	ScriptMatrix getTransform() const;

	// The record's own, before the nodes it is under: the product of its blend
	// stages when it has any
	ScriptMatrix getLocalTransform() const;

	// Whether what the record draws gets shown: while it is visible from Nancy26
	// on, while it is active before
	bool isShown() const;

	// Nancy26: the part of the screen the Transformers the record is under let it
	// draw in; empty for all of it
	Common::Rect getScreenClip() const;

	// Nancy26: whether a point of the screen is in the clip rects of those
	// Transformers, which keep the mouse away from what they cut off
	bool isInClip(const Common::Point32 &point) const;

	// A color what the record draws gets multiplied with, made as see-through
	// as the record is
	uint32 applyAlpha(uint32 modColor) const;

	// The same, for a picture that gets drawn now. Nancy26 draws it again once
	// the record is made more or less see-through.
	uint32 takeModColor(uint32 modColor);
	bool hasAlphaChanged() const;

	// The blend stages of the record: Nancy22 has them in Transformers, and
	// Nancy26 in every record
	BlendStages &getStages();
	virtual void onStagesChanged();

#ifdef ENABLE_NANCY_V5
	// Nancy26: works like reset(), but leaves the record inactive
	bool resetInactive();

	// Nancy26 orders records like a tree: a record's z only places it among the
	// records under the same node, and a node with all it holds goes where its
	// own z puts it. The scene works out the place of every record in that
	// order, and getZ() then gives a z that keeps it.
	void setDrawRank(int rank);

	// Nancy26: every record is a node of a tree, which can be enabled (gets the
	// player's input), visible (gets drawn) and paused (doesn't run), and can be
	// see-through. A record is each of them when it says so itself, and the
	// Transformers it is attached to don't say otherwise. "active" stands for
	// all three: enabled, visible and not paused.
	bool isNodeEnabled() const;
	bool isNodeVisible() const;
	bool isNodePaused() const;
	double getAlpha() const;
	void setLocalEnabled(bool isEnabled);
	void setLocalVisible(bool isVisible);
	void setLocalPaused(bool isPaused);
	void setActiveFlags(bool isActive);

	// Nancy26: the order keys go to the records in, highest first
	double getKeyZ() const;

	// Nancy26: the record's own transform changed, by its stages or a script
	virtual void onLocalTransformChanged();

	// Nancy29: the animator that moves, rotates, scales and fades the record,
	// and the transform and the alpha that the record gets from it
	Animator *getAnimator() const;
	double getLocalAlpha() const;
	void setAnimatedTransform(const ScriptMatrix &transform);
	void setAnimatedAlpha(double alpha);

	// Nancy26: the records the mouse can be over, which take the clicks. The
	// point is in the coordinates of the screen. A button is 0 for the left one
	// and 1 for the right one.
	virtual bool isMouseRegion() const { return false; }
	virtual bool hitTest(const Common::Point32 &point) const { return false; }
	virtual void setMouseOver(bool isOver) {}
	virtual bool pressRegion(int button) { return false; }	// returns whether it took the click
	virtual void releaseRegion(int button) {}
	virtual bool getRegionCursor(uint &cursorType, bool &isHot) const { return false; }

	// Nancy26: the mouse wheel turned while the mouse was at the point, in the
	// coordinates of the screen. Returns whether the record took it.
	virtual bool scrollRegion(const Common::Point32 &point, int notches) { return false; }

	// Nancy26: whether the keys go no further than this record
	virtual bool capturesKeys() const { return false; }

	// Nancy26: a key that went down, for the records that type; returns
	// whether the record took it
	virtual bool handleKey(Common::KeyCode key, uint16 ascii) { return false; }

	// Nancy26: the name the record goes by of its own, and the one its
	// messages come from
	const Common::String &getUniqueAlias() const;
	const Common::String &getName() const;

	// Nancy26: a message another record sent, from the Lua state L, with numArgs
	// arguments from firstArg on. Leaves what the record's Receive function
	// returned on the stack of L, and returns how many values that is.
	int receiveMessage(lua_State *L, const Common::String &sender, const Common::String &action, int firstArg, int numArgs);
#endif

	// Nancy21: puts the record under a node; null for none
	GraphNode *getParentNode() const { return _parentNode; }
	void setParentNode(GraphNode *node);

	// A node above the record changed its z or its transform
	void onParentNodeChanged();

	// Shows or hides what the record draws, once the records of a frame have run
	virtual void updateGraphics() {}

	// Puts what the record draws back on the screen, after a change of the
	// state of the engine took everything off it
	virtual void registerGraphics() {}

	// Enhancement: the player can skip what a scene plays. Whether the record is
	// something that can be skipped, and what it does when the skipping begins.
	virtual bool isSkippable() const { return false; }
	virtual void onSkip() {}

	// A record that ended during a skip doesn't keep it going when the scripts
	// start it over, as the random fidget movies do
	bool canBeSkipped() const { return !_hasEndedInSkip && isSkippable(); }
	void onSkipEnded() { _hasEndedInSkip = false; }

	// Enhancement: what a character says can be skipped as well. Returns
	// whether the record was saying something.
	virtual bool skipSpeech() { return false; }

	// For the debugger: what the scripts gave the record, as "name = value"
	void describeFields(Common::Array<Common::String> &lines);

	// For the console: what the kind of record is up to, beyond its fields
	virtual void describeState(Common::Array<Common::String> &lines) const {}

protected:
	lua_State *getLua() const;

	// The fields of the kind of record, from the table that made it
	virtual void readTable(int tableIndex) {}

	// What the record does when no script took its place
	virtual void runOnce() {}
	virtual void run(double sceneTime, double elapsedTime) {}

	// Called every frame, whether the record is active or not
	virtual void onFrame() {}
	virtual void onActivation() {}
	virtual void onDeactivation() {}
	virtual void onZChanged() {}
	virtual void renderNow() {}

	// Whether the record can start over, after getting itself ready for it
	virtual bool prepareReset() { return false; }

	// A paused record doesn't run at all, not even once, until it goes on
	virtual bool isPaused() const { return false; }

	// What plays on by itself holds still with the stream of the record
	virtual void onStreamPaused(bool isPaused) {}

	// Whether the functions of the scripts take the place of what the record does
	// by itself: Run, Render, and everything the player does
	virtual bool isScripted() const { return false; }

	virtual void onMouseMove(const Common::Point32 &point, bool inViewport) {}
	virtual bool getCursor(const Common::Point32 &point, bool inViewport, uint &cursorType, bool &isHot) { return false; }
	virtual bool onMouseEvent(RecordEvent event, const Common::Point32 &point, bool inViewport) { return false; }

	// Whether the kind of record has a "transform", and what to do when it changes
	virtual bool hasTransform() const { return false; }
	virtual void onTransformChanged() {}

	// The fields of the kind of record. Reading pushes the value and returns true;
	// writing takes the value at index 3. Both return false for unknown fields.
	virtual bool getField(const Common::String &key) { return false; }
	virtual bool setField(const Common::String &key) { return false; }

	void storeValue(const char *name);	// pops the value

private:
	void pushStorage();

	SceneContext &_context;
	const char *_typeName;
	uint32 _drawOrder;
	bool _hasJoined = false;

	double _z = 0.0;
	ScriptMatrix _transform;
	GraphNode *_parentNode = nullptr;
	bool _hasActiveFunction = false;
	bool _hasStarted = false;
	bool _isActive = true;
	bool _wasActive = false;
	bool _isDone = false;
	bool _isFinishing = false;	// while OnDone runs
	bool _isStreamPaused = false;
	bool _isMasked = false;
	bool _hasEndedInSkip = false;
	bool _hasRunOnce = false;

	bool _isScriptOwned = false;
	uint _numObjects = 0;	// the objects standing for the record that Lua still has
	bool _isDropped = false;

	BlendStages *_stages = nullptr;

#ifdef ENABLE_NANCY_V5
	// Nancy26: what makes the record a node of the tree, and what goes with it.
	// The other games have none.
	void createNodeState();
	void destroyNodeState();
	void readNodeFields(int tableIndex);
	void updateNode(double sceneTime, double elapsedTime);
	int getNodeScriptField(const Common::String &key);
	bool getNodeField(const Common::String &key);
	bool setNodeField(const Common::String &key);

	RecordNodeState *_nodeState = nullptr;
#endif
};

// Makes the "AR" object, and the types of the records
void registerRecordAPI(lua_State *L);

// The record a script handed in, or a script error
Record *checkRecord(lua_State *L, int index);

// The record a value stands for, or null when it is something else
Record *toRecord(lua_State *L, int index);

// For the debugger: a value of the scripts as text
Common::String describeValue(lua_State *L, int index);

} // End of namespace Script
} // End of namespace Nancy

#endif // NANCY_SCRIPT_RECORD_H
