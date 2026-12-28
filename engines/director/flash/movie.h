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

#ifndef DIRECTOR_FLASH_MOVIE_H
#define DIRECTOR_FLASH_MOVIE_H

#include "common/hashmap.h"
#include "common/ptr.h"

#include "director/flash/raster.h"

namespace Director {

namespace Flash {

struct Character;

// Puts a character into the picture, changes or removes one
struct Placement {
	enum Flags {
		kMove = 1 << 0,
		kCharacter = 1 << 1,
		kMatrix = 1 << 2,
		kColors = 1 << 3,
		kRatio = 1 << 4,
		kName = 1 << 5,
		kMask = 1 << 6,
		kActions = 1 << 7
	};

	int flags = 0;			// 0 removes it
	uint16 depth = 0;		// Higher ones cover the others
	const Character *character = nullptr;
	Common::SWFMatrix matrix;
	ColorTransform colors;
	uint16 ratio = 0;		// Of a morph shape
	uint16 maskDepth = 0;	// Up to there it hides what is outside of it
	Common::String name;
};

struct Frame {
	Common::String label;
	Common::Array<Placement> placements;
	Common::Array<Common::Array<byte> > actions;
};

typedef Common::Array<Frame> Timeline;

// What can be placed
struct Character {
	enum Type {
		kUnknown,
		kShape,
		kSprite
	};

	Type type = kUnknown;
	uint16 tag = 0;
	Common::SWFShape shape;
	Timeline frames;
};

class Movie {
public:
	// Tells if it is a Flash movie. The size is also known if it is none which this Director can read
	bool load(const Common::Array<byte> &data, bool canBeCompressed);

	int findLabel(const Timeline &frames, const Common::String &label) const;	// Or -1

	uint32 _size = 0;			// Without compression
	byte _version = 0;
	Common::Rect32 _rect;		// In twips
	double _frameRate = 0;
	int _frameCount = 0;		// As the header says
	uint32 _backgroundColor = 0xffffffff;
	Timeline _frames;
	bool _isAnimated = false;	// It or one of its sprites has frames
	Common::String _missing;	// Tags without an effect here

private:
	void readTimeline(Common::SWFReader &reader, Timeline &frames, int depth = 0);
	void readPlacement(Common::SWFReader &reader, const Common::SWFTag &tag, Placement &placement);

	Common::HashMap<uint16, Common::SharedPtr<Character> > _characters;
};

} // End of namespace Flash

} // End of namespace Director

#endif
