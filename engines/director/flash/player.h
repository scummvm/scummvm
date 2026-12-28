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

#include "director/flash/movie.h"

namespace Director {

namespace Flash {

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
	void queueActions(const Common::SharedPtr<Clip> &clip, int frame);
	void runActions();

	void draw(Raster &raster, const Transform &transform, const ColorTransform &colors);

	bool _areActionsEnabled = true;
	uint _changes = 0;		// Counts the changes of the picture
	bool _hasMissingActions = false;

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

	void drawClip(Raster &raster, const Clip &clip, Transform transform, ColorTransform colors);
	uint drawChild(Raster &raster, const Clip &parent, uint index, const Transform &transform, const ColorTransform &colors);

	const Movie *_movie = nullptr;
	Common::SharedPtr<Clip> _main;
	Common::Array<QueuedAction> _queue;
	uint _clipCount = 0, _nameCount = 0;
};

} // End of namespace Flash

} // End of namespace Director

#endif
