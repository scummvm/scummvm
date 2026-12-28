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
#include "director/flash/movie.h"

namespace Director {

namespace Flash {

enum ButtonState {
	kButtonIdle,
	kButtonOverUp,		// The mouse is above it
	kButtonOverDown,	// It is pressed
	kButtonOutDown		// It was pressed, but the mouse went away
};

// A character in the picture. The movie itself and its sprites have a timeline of their own
struct Clip {
	Clip *parent = nullptr;
	const Character *character = nullptr;	// Not of the movie itself
	const Timeline *frames = nullptr;
	uint16 depth = 0;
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
};

// One performance of a movie
class Player {
public:
	Player() : _main(new Clip()) {}

	void start(const Movie &movie);
	bool hasStarted() const { return _main->frames != nullptr; }

	const Common::SharedPtr<Clip> &getMain() const { return _main; }
	// The path has names with . or /, and _root, _parent, _level0 or "..". Null if there is nothing
	Common::SharedPtr<Clip> findClip(const Common::SharedPtr<Clip> &from, const Common::String &path);

	// All timelines go on by a frame. The main one stops at its end if it does not loop
	void step(bool isLooping);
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

	Common::SharedPtr<SoundPlayer> _sounds;	// Null if there is nobody to hear them
	bool _isMuted = false;		// No new ones begin
	bool _areActionsEnabled = true;
	uint _changes = 0;		// Counts the changes of the picture
	bool _hasMissingActions = false;
	Common::StringArray _links;		// Which it wants to open, each is followed by its window

private:
	struct QueuedAction {
		Common::SharedPtr<Clip> clip;
		const Common::Array<byte> *actions;
	};

	void showFrame(const Common::SharedPtr<Clip> &clip, int frame);
	void place(Clip &clip, const Placement &placement);
	void remove(Clip &clip);
	void mergeChildren(Clip &clip, Common::Array<Common::SharedPtr<Clip> > &oldChildren);
	void runAction(QueuedAction action);
	void setButtonState(Clip &button, ButtonState state);
	void changeButton(const Common::SharedPtr<Clip> &button, ButtonChange change);
	Common::SharedPtr<Clip> getTimeline(const Common::SharedPtr<Clip> &clip);

	bool hitClip(Raster &raster, const Common::SharedPtr<Clip> &clip, Transform transform, int x, int y, bool isButton, Common::SharedPtr<Clip> &hit);
	void drawCharacter(Raster &raster, const Character &character, uint16 ratio, const Transform &transform, const ColorTransform &colors, uint mask);
	void drawText(Raster &raster, const Character &text, const Transform &transform, const ColorTransform &colors, uint mask);
	void drawShape(Raster &raster, const Common::SWFShape &shape, const Common::SWFShape *endShape, uint16 ratio, const Transform &transform, const ColorTransform &colors, uint mask);
	uint addFill(Raster &raster, const Common::SWFFillStyle &style, const Transform &transform, const ColorTransform &colors);

	void drawClip(Raster &raster, const Clip &clip, Transform transform, ColorTransform colors);
	uint drawChild(Raster &raster, const Clip &parent, uint index, const Transform &transform, const ColorTransform &colors);

	const Movie *_movie = nullptr;
	Common::SharedPtr<Clip> _main;
	bool _hasEditText = false;
	Common::SharedPtr<Clip> _button;	// Can be removed already, the next one at its place goes on
	Common::Array<QueuedAction> _queue;
	uint _clipCount = 0, _nameCount = 0;
};

} // End of namespace Flash

} // End of namespace Director

#endif
