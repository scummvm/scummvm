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
#include "common/hash-str.h"
#include "common/ptr.h"
#include "common/ustr.h"

#include "director/flash/raster.h"
#include "director/flash/sound.h"

namespace Director {

namespace Flash {

struct Character;

// Puts a character into the picture, changes or removes one
// Bits of the events a sprite can have actions for
enum ClipEvent {
	kEventLoad,
	kEventEnterFrame,
	kEventUnload,
	kEventMouseMove,
	kEventMouseDown,
	kEventMouseUp,
	kEventKeyDown,
	kEventKeyUp,
	kEventData,
	kEventInitialize,
	kEventPress,
	kEventRelease,
	kEventReleaseOutside,
	kEventRollOver,
	kEventRollOut,
	kEventDragOver,
	kEventDragOut,
	kEventKeyPress,
	kEventConstruct
};

struct ClipAction {
	uint32 events = 0;
	byte key = 0;		// For kEventKeyPress
	Common::Array<byte> actions;
};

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
	int depth = 0;			// Higher ones cover the others
	const Character *character = nullptr;
	Common::SWFMatrix matrix;
	ColorTransform colors;
	uint16 ratio = 0;		// Of a morph shape
	uint16 maskDepth = 0;	// Up to there it hides what is outside of it
	Common::String name;
	Common::Array<ClipAction> clipActions;
};

struct Frame {
	Common::String label;
	Common::Array<Placement> placements;
	Common::Array<Common::Array<byte> > actions;
	Common::Array<uint> actionPlaces;	// How many placements come before each of them
	Common::Array<Common::Array<byte> > initActions;	// Only once, before the others. They make classes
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
	int line = 0;		// Of a text which can be changed
};

struct TextFormat {
	enum Alignment {
		kLeft,
		kRight,
		kCenter,
		kJustify
	};

	bool operator==(const TextFormat &other) const;

	const Character *font = nullptr;	// The name counts if scripts change it
	Common::String fontName = "Times New Roman";
	int height = 240;		// In twips, as the others
	uint32 color = 0xff000000;
	bool isBold = false, isItalic = false, isUnderlined = false;
	int align = kLeft, leftMargin = 0, rightMargin = 0, indent = 0, leading = 0, letterSpacing = 0;
	Common::String url;
};

struct EditText {
	enum AutoSize {
		kNoAutoSize,
		kAutoLeft,
		kAutoCenter,
		kAutoRight
	};

	Common::Rect32 bounds;
	TextFormat format;
	Common::String variable;	// A path, its value is the text
	Common::U32String text;
	int maxLength = 0;
	int autoSize = kNoAutoSize;
	bool isWrapped = false, isMultiline = false, isPassword = false, isInput = false, isSelectable = true, isHTML = false, hasOutlines = false;
	bool hasBorder = false, hasBackground = false;
	uint32 borderColor = 0xff000000, backgroundColor = 0xffffffff;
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
	uint16 conditions = 0;	// Bits of ButtonChange, the upper ones are a key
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
		kEditText,
		// These cannot be placed
		kFont,
		kBitmap,
		kSound
	};

	Character(Type type_ = kUnknown) : type(type_) {}

	int findGlyph(uint32 letter) const;	// Or -1
	int getAdvance(int glyph) const { return glyph < (int)advances.size() ? advances[glyph] : 0; }
	bool canBeDrawn() const { return type >= kShape && type <= kText; }

	Type type;
	Common::String exportName;
	uint16 tag = 0;
	Common::SWFShape shape, endShape;	// The second one of a morph shape
	Timeline frames;
	Common::SWFMatrix textMatrix;
	Common::Array<TextRun> runs;
	Common::Array<Common::SWFShape> glyphs;
	int glyphHeight = 1024;
	Common::String fontName;
	bool isBold = false, isItalic = false;
	Common::Array<uint16> letters;	// Of each glyph
	Common::Array<uint16> advances;
	int ascent = 0, descent = 0;
	EditText editText;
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
	// With glyphs, or null. Texts without outlines use the fonts of the system
	const Character *findFont(const TextFormat &format, bool hasOutlines) const;
	const Character *findExport(const Common::String &name) const;	// Or null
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
	void readClipActions(Common::SWFReader &reader, uint32 end, Placement &placement);
	void readEditText(Common::SWFReader &reader, EditText &text);
	void readFont(Common::SWFReader &reader, const Common::SWFTag &tag, Character &font);
	void readText(Common::SWFReader &reader, const Common::SWFTag &tag, Character &text);
	void readSoundStart(Common::SWFReader &reader, SoundStart &start);	// None if the sound is missing
	void readBitmap(Common::SWFReader &reader, const Common::SWFTag &tag, Bitmap &bitmap);
	const Character *findCharacter(uint16 id) const;	// Or null

	Common::Array<byte> _jpegTables;
	Common::Array<const Character *> _fonts;
	mutable Common::Array<Common::SharedPtr<Character> > _systemFonts;
	const Character *findSystemFont(const TextFormat &format) const;
	Common::HashMap<uint16, Common::SharedPtr<Character> > _characters;
	Common::HashMap<Common::String, const Character *, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _exports;
};

} // End of namespace Flash

} // End of namespace Director

#endif
