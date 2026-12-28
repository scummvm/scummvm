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

#ifndef DIRECTOR_FLASH_PLAYER_H
#define DIRECTOR_FLASH_PLAYER_H

#include "common/str-array.h"
#include "director/flash/edittext.h"
#include "director/flash/script.h"

namespace Director {

namespace Flash {

enum ButtonState {
	kButtonIdle,
	kButtonOverUp,		// The mouse is above it
	kButtonOverDown,	// It is pressed
	kButtonOutDown		// It was pressed, but the mouse went away
};

// Scripts count depths from here on, what a timeline places is below
const int kScriptDepth = 16384;

// What a script has drawn into a sprite
struct Drawing {
	Common::SWFShape shape;
	Common::Point32 place, start;	// Where the fill began
	uint fill = 0, line = 0;
	bool isMoved = true;	// The next line begins a new path
	bool hasBounds = false;
};

// A character in the picture. The movie itself and its sprites have a timeline of their own
struct Clip {
	Clip *parent = nullptr;
	const Character *character = nullptr;	// Not of the movie itself
	const Timeline *frames = nullptr;
	int depth = 0;
	uint16 ratio = 0;
	uint16 maskDepth = 0;
	Common::SWFMatrix matrix;
	ColorTransform colors;
	Common::String name;

	int frame = -1;		// Counted from 0, -1 as long as nothing was shown
	bool isPlaying = true;
	Common::Array<Common::SharedPtr<Clip> > children;	// The lowest one first
	uint number = 0;	// Counts all clips
	ButtonState buttonState = kButtonIdle;
	bool isRemoved = false;
	bool isLeaving = false;		// Removed as soon as the last actions have run

	// For scripts
	bool canHaveObject() const { return frames || (character && (character->type == Character::kButton || character->type == Character::kEditText)); }
	void move(const Common::SWFMatrix &newMatrix);
	void splitMatrix();
	void joinMatrix();		// Of these three, the angle between the axes stays
	double xScale = 100, yScale = 100, rotation = 0;
	double skew = 0;
	bool isSplit = false;
	bool isLoaded = false;		// It had its first event
	bool isScripted = false;	// Its timeline does not move it any more
	bool isVisible = true;
	bool isMask = false;		// Of another sprite
	Common::SharedPtr<Clip> mask;
	Object *object = nullptr;
	const Common::Array<ClipAction> *clipActions = nullptr;
	Common::SharedPtr<Drawing> drawing;
	Common::SharedPtr<TextField> text;
	Common::SharedPtr<Clip> textTarget;	// Has its variable
	Common::String textVariable;
};

// One performance of a movie
class Player : public Common::NonCopyable {
public:
	Player() : _main(new Clip()) {}
	~Player() { clear(); }

	void clear();	// Another movie can start

	void start(const Movie &movie);
	bool hasStarted() const { return _main->frames != nullptr; }

	const Common::SharedPtr<Clip> &getMain() const { return _main; }
	// The path has names with . or /, and _root, _parent, _level0 or "..". Null if there is nothing
	Common::SharedPtr<Clip> findClip(const Common::SharedPtr<Clip> &from, const Common::String &path);

	// All timelines go on by a frame. The main one stops at its end if it does not loop
	void step(bool isLooping, bool isMoving = true);	// Without moving, the sprites only hear of the frame
	void runTimers();
	void goToFrame(const Common::SharedPtr<Clip> &clip, int frame);	// Without its actions, they wait for runActions
	void setPlaying(const Common::SharedPtr<Clip> &clip, bool isPlaying);	// The sound of its frames ends with it
	void startSounds(const Common::SharedPtr<Clip> &clip, int frame);
	void queueActions(const Common::SharedPtr<Clip> &clip, int frame);
	void runActions();

	// Which is at this point of the raster, or null. It can be invisible
	Common::SharedPtr<Clip> findButton(Raster &raster, const Transform &transform, int x, int y);
	bool isHit(Raster &raster, const Transform &transform, int x, int y);	// If something is drawn there
	// The mouse is above this button, or none
	void trackMouse(const Common::SharedPtr<Clip> &button, bool isDown);
	bool hasEditText() const { return _hasEditText; }	// It was defined in one of the frames so far
	bool hasButton() const { return _button && !_button->isRemoved; }	// Which follows the mouse

	void draw(Raster &raster, const Transform &transform, const ColorTransform &colors);

	// For scripts
	Script &getScript();	// Made when it is needed
	const Movie &getMovie() const { return *_movie; }
	Common::SharedPtr<Clip> getShared(const Clip *clip) const;	// Or null
	Common::Array<Common::SharedPtr<Clip> > getQueuedClips() const;
	Common::String getPath(const Common::SharedPtr<Clip> &clip, bool hasSlashes) const;
	int findFrame(const Common::SharedPtr<Clip> &clip, const Common::String &name) const;	// A label or number, or -1
	const Character *findExport(const Common::String &name) const { return _movie->findExport(name); }
	Common::SharedPtr<Clip> attach(const Common::SharedPtr<Clip> &parent, const Character &character, const Common::String &name, int depth, const Value &properties);
	Common::SharedPtr<Clip> duplicate(const Common::SharedPtr<Clip> &clip, const Common::String &name, int depth);
	void empty(const Common::SharedPtr<Clip> &clip);
	void removeClip(const Common::SharedPtr<Clip> &clip);	// Only which scripts have made
	void changeDepth(const Common::SharedPtr<Clip> &clip, int depth);
	Transform getGlobalTransform(const Clip &clip) const;	// To the space of the movie
	Common::Rect32 getClipBounds(const Clip &clip, const Transform &transform) const;	// The transform includes its matrix
	bool isClipAt(const Common::SharedPtr<Clip> &clip, const Common::Point32 &place);	// In the space of the movie
	void bindText(const Common::SharedPtr<Clip> &clip, bool isNew = true);	// To its variable
	void changeVariable(const Common::SharedPtr<Clip> &clip, const Common::String &name);	// Shows it in the texts
	void sendTextToVariable(const Common::SharedPtr<Clip> &clip);
	void startDrag(const Common::SharedPtr<Clip> &clip, bool isCentered, const Common::Rect32 *limits);
	void stopDrag() { _dragged.reset(); }
	Common::String getDropTarget() const { return ""; }
	void setMouse(const Common::Point32 &place, bool isDown);	// In the space of the movie
	Common::Point32 getMouse(const Clip &clip) const { return getGlobalTransform(clip).getInverse().apply(_mouse, 0x3ffffff); }
	void pressKey(int code, int ascii, bool isDown);	// The codes are those of Windows
	bool isKeyDown(int code) const { return _keys.contains(code); }
	void stopSounds();
	uint startSound(const Character &sound, double offset, int loops, int volume, int pan, TargetObject *object);
	void openLink(const Common::String &url, const Common::String &window);
	uint32 getTime() const;
	static Common::Rect32 makeRect(double left, double top, double right, double bottom);	// From pixels, sorted

	Common::SharedPtr<SoundPlayer> _sounds;	// Null if there is nobody to hear them
	bool _isMuted = false;		// No new ones begin
	bool _areActionsEnabled = true;
	uint _changes = 0;		// Counts the changes of the picture
	int _keyCode = 0, _keyAscii = 0;
	Common::String _url;		// Of the movie
	bool _isMouseShown = true;	// shortcut: only known to scripts, the pointer belongs to Lingo
	Common::StringArray _links;		// Which it wants to open, each is followed by its window

private:
	struct QueuedAction {
		Common::SharedPtr<Clip> clip;
		const Code *actions = nullptr;
		int event = -1;			// Or the one of this event
	};

	void showFrame(const Common::SharedPtr<Clip> &clip, int frame);
	Common::SharedPtr<Clip> place(Clip &clip, const Placement &placement);	// Null if something was removed
	void remove(const Common::SharedPtr<Clip> &clip);
	bool unload(const Common::SharedPtr<Clip> &clip);
	void retire(Clip &parent, const Common::SharedPtr<Clip> &clip);
	Common::Array<Common::SharedPtr<Clip> > _leaving;
	void mergeChildren(Clip &clip, Common::Array<Common::SharedPtr<Clip> > &oldChildren);
	static void queue(Common::Array<QueuedAction> &list, const Common::SharedPtr<Clip> &clip, const Code *actions, int event = -1);
	void queueEvent(const Common::SharedPtr<Clip> &clip, ClipEvent event);
	void sendEvent(const Common::SharedPtr<Clip> &clip, ClipEvent event);	// At once
	void sendToAll(ClipEvent event, const char *source);
	void construct(const Common::SharedPtr<Clip> &clip);
	bool isButton(const Clip &clip);
	bool isMenu(const Clip &clip);	// It follows the mouse also if that was pressed elsewhere
	void moveDragged();
	void setButtonState(Clip &button, ButtonState state);
	void changeButton(const Common::SharedPtr<Clip> &button, ButtonChange change);
	Common::SharedPtr<Clip> getTimeline(const Clip &clip) const;

	bool hitClip(Raster &raster, const Common::SharedPtr<Clip> &clip, Transform transform, int x, int y, bool isButton, Common::SharedPtr<Clip> &hit);
	void drawCharacter(Raster &raster, const Character &character, uint16 ratio, const Transform &transform, const ColorTransform &colors, uint mask);
	void drawText(Raster &raster, const Common::Array<TextRun> &runs, const Transform &transform, const ColorTransform &colors, uint mask);
	void drawShape(Raster &raster, const Common::SWFShape &shape, const Common::SWFShape *endShape, uint16 ratio, const Transform &transform, const ColorTransform &colors, uint mask);
	uint addFill(Raster &raster, const Common::SWFFillStyle &style, const Transform &transform, const ColorTransform &colors);

	void drawTextField(Raster &raster, TextField &field, const Transform &transform, const ColorTransform &colors, uint mask);
	void drawContent(Raster &raster, const Clip &clip, const Transform &transform, const ColorTransform &colors, uint mask);
	void drawClip(Raster &raster, const Clip &clip, const Transform &transform, ColorTransform colors, uint mask = 0);
	uint drawChild(Raster &raster, const Clip &parent, uint index, const Transform &transform, const ColorTransform &colors);

	const Movie *_movie = nullptr;
	Common::SharedPtr<Clip> _main;
	bool _hasEditText = false;
	Common::SharedPtr<Clip> _button;	// Can be removed already, the next one at its place goes on
	Common::Array<QueuedAction> _queue, _initQueue;	// The second one goes first
	bool _isRunning = false;
	uint _clipCount = 0, _nameCount = 0;
	Common::SharedPtr<Script> _script;
	int _initFrame = 0;		// The ones before have run their first actions
	Common::Array<Common::SharedPtr<Clip> > _textFields;	// With a variable
	Common::Point32 _mouse;
	bool _isMouseDown = false;
	Common::SharedPtr<Clip> _dragged;
	Common::Point32 _dragOffset;
	bool _isDragLimited = false;
	Common::Rect32 _dragLimits;
	Common::HashMap<int, bool> _keys;
	uint32 _startTime = 0;
	Transform _view;		// Of the picture which is drawn
};

} // End of namespace Flash

} // End of namespace Director

#endif
