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
#include "director/flash/sound.h"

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
	Common::Array<SoundStart> sounds;
	Common::Array<byte> streamBlock;	// Its part of the sound of the timeline
};

struct Timeline : public Common::Array<Frame> {
	Sound stream;
};

// Letters of a text with the same look
struct TextRun {
	const Character *font = nullptr;
	bool hasNewColor = false;	// It covers the runs before
	uint32 color = 0;
	Common::Point32 place;
	uint16 height = 0;
	struct Glyph {
		uint index;
		int width;
	};
	Common::Array<Glyph> glyphs;
};

enum ButtonStates {
	kButtonUp = 1 << 0,
	kButtonOver = 1 << 1,
	kButtonDown = 1 << 2,
	kButtonHitArea = 1 << 3
};

// Bits in the conditions of the actions
enum ButtonChange {
	kIdleToOverUp,
	kOverUpToIdle,
	kOverUpToOverDown,
	kOverDownToOverUp,
	kOverDownToOutDown,
	kOutDownToOverDown,
	kOutDownToIdle,
	kIdleToOverDown,	// The last two only for parts of a menu
	kOverDownToIdle
};

struct ButtonPart {
	byte states = 0;
	Placement placement;
};

struct ButtonAction {
	uint16 conditions = 0;
	Common::Array<byte> actions;
};

struct Character {
	enum Type {
		kUnknown,
		kShape,
		kMorphShape,
		kText,
		kSprite,
		kButton,
		// These cannot be placed
		kFont,
		kBitmap,
		kSound
	};

	bool canBeDrawn() const { return type >= kShape && type <= kText; }

	Type type = kUnknown;
	uint16 tag = 0;
	Common::SWFShape shape, endShape;	// The second one of a morph shape
	Timeline frames;
	Common::SWFMatrix textMatrix;
	Common::Array<TextRun> runs;
	Common::Array<Common::SWFShape> glyphs;
	int glyphHeight = 1024;
	Common::Array<ButtonPart> parts;
	Common::Array<ButtonAction> buttonActions;
	bool isMenu = false;	// The button follows the mouse also if it was pressed elsewhere
	SoundStart buttonSounds[4];	// For the first four changes
	Bitmap bitmap;
	Sound sound;
};

class Movie {
public:
	// Tells if it is a Flash movie. The size is also known if it is none which this Director can read
	bool load(const Common::Array<byte> &data, bool canBeCompressed);

	const Bitmap *findBitmap(uint16 id) const;	// Or null
	int findLabel(const Timeline &frames, const Common::String &label) const;	// Or -1

	uint32 _size = 0;			// Without compression
	byte _version = 0;
	Common::Rect32 _rect;		// In twips
	double _frameRate = 0;
	int _frameCount = 0;		// As the header says
	uint32 _backgroundColor = 0xffffffff;
	Timeline _frames;
	int _editTextFrame = -1;	// The first one with a text which can be changed
	bool _isAnimated = false;	// It or one of its sprites has frames, or there are buttons
	Common::String _missing;	// Tags without an effect here

private:
	void readTimeline(Common::SWFReader &reader, Timeline &frames, int depth = 0);
	void readPlacement(Common::SWFReader &reader, const Common::SWFTag &tag, Placement &placement);
	void readButton(Common::SWFReader &reader, const Common::SWFTag &tag, Character &button);
	void readFont(Common::SWFReader &reader, const Common::SWFTag &tag, Character &font);
	void readText(Common::SWFReader &reader, const Common::SWFTag &tag, Character &text);
	void readSoundStart(Common::SWFReader &reader, SoundStart &start);	// None if the sound is missing
	void readBitmap(Common::SWFReader &reader, const Common::SWFTag &tag, Bitmap &bitmap);
	const Character *findCharacter(uint16 id) const;	// Or null

	Common::Array<byte> _jpegTables;
	Common::HashMap<uint16, Common::SharedPtr<Character> > _characters;
};

} // End of namespace Flash

} // End of namespace Director

#endif
