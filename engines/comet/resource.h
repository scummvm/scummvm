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

#ifndef COMET_RESOURCE_H
#define COMET_RESOURCE_H

#include "common/scummsys.h"
#include "common/endian.h"
#include "common/memstream.h"
#include "common/system.h"
#include "common/hash-str.h"

#include "common/array.h"

#include "audio/audiostream.h"
#include "audio/mixer.h"

#include "comet/resourcemgr.h"
#include "common/rect.h"
#include "common/util.h"

namespace Comet {

class CometSurface;

// GenericResource

class GenericResource : public BaseResource {
protected:
	void internalLoad(Common::MemoryReadStream &stream);
};

// TextResource

class TextResource : public BaseResource {
public:
	TextResource();
	~TextResource();

	byte *getString(uint stringIndex);
	void loadString(uint stringIndex, byte *buffer, uint bufferSize);
	uint count() const { return _stringCount; }
protected:
	byte *_data;
	uint _stringCount;
	uint32 _textSize;
	uint32 *_stringOffsets;
	bool hasString(uint stringIndex) const;
	void free();
	void internalLoad(Common::MemoryReadStream &stream);
};

// FontResource

class FontResource : public BaseResource {
public:
	FontResource();
	~FontResource();

	void setColor(byte color);
	void drawText(int x, int y, byte *destBuffer, const byte *text, byte color);
	int getTextWidth(const byte *text);
private:
	byte *_fontData;
	byte *_charData;
	byte *_charInfo;
	int _charHeight, _bytesPerLine;
protected:
	void free();
	void internalLoad(Common::MemoryReadStream &stream);
};

enum AnimationCommandType {
	kActElement			= 0,
	kActCelSprite		= 1,
	kActNop0			= 2,
	kActNop1			= 3,
	kActFilledPolygon	= 4,
	kActRectangle		= 5,
	kActPolygon			= 6,
	kActPixels			= 7,
	kActPolygon1		= 8,	// unused in Comet? / Alias for kActPolygon
	kActPolygon2		= 9,	// unused in Comet? / Alias for kActPolygon
	kActCelRle			= 10
};

class AnimationCommand {
public:
	byte _cmd;
	byte _arg1, _arg2;
	Common::Array<Common::Point> _points;
	void loadFromStream(Common::SeekableReadStream &stream, bool ptAsByte);
	void draw(CometSurface *destSurface, AnimationResource *animation, int16 x, int16 y, byte parentFlags, bool scaled = false, int16 scale = 0);
	bool getBlockingRect(AnimationResource *animation, Common::Rect &blockingRect);
	const Common::Point &getPoint(uint pointIndex) const { return _points[pointIndex]; }
	uint16 getArgAsInt16() const { return (_arg2 << 8) | _arg1; }
};

class AnimationElement {
public:
	Common::Array<AnimationCommand*> _commands;
	~AnimationElement();
	void loadFromStream(Common::SeekableReadStream &stream);
	void draw(CometSurface *destSurface, AnimationResource *animation, int16 x, int16 y, byte parentFlags = 0, bool scaled = false, int16 scale = 0);
	uint getCommandCount() const { return _commands.size(); }
	AnimationCommand *getCommand(uint commandIndex) const { return _commands[commandIndex]; }
	byte getWidth() const { return _width; }
	byte getHeight() const { return _height; }
protected:
	byte _width, _height, _flags;
};

class AnimationCel {
public:
	AnimationCel(uint32 dataSize) : _flags(0), _width(0), _height(0), _dataSize(dataSize), _data(0) {}
	~AnimationCel();
	void loadFromStream(Common::SeekableReadStream &stream);
	uint16 getFlags() const { return _flags; }
	uint16 getWidth() const { return _width; }
	uint16 getHeight() const { return _height; }
	const byte *getData() const { return _data; }
protected:
	uint16 _flags;
	uint16 _width, _height;
	uint16 _dataSize;
	const byte *_data;
};

struct AnimationFrame {
public:
	void loadFromStream(Common::SeekableReadStream &stream);
	void accumulateDrawOffset(int &x, int &y);
	uint16 getMaxInterpolationStep() const { return _flags & 0x3FFF; }
	uint16 getDrawMode() const { return _flags >> 14; }
	uint16 getElementIndex() const { return _elementIndex; }
protected:
	uint16 _elementIndex;
	uint16 _flags;
	int16 _xOffs, _yOffs;
};

class AnimationFrameList {
public:
	~AnimationFrameList();
	void loadFromStream(Common::SeekableReadStream &stream);
	void accumulateDrawOffset(int &x, int &y, int targetFrameIndex);
	AnimationFrame *getFrame(uint index) { return _frames[index]; }
	uint getFrameCount() const { return _frames.size(); }
protected:
	byte _priority;
	Common::Array<AnimationFrame*> _frames;
};

#define ASSERT_INDEX(arr, idx) { if (idx < 0 || (uint)idx >= arr.size()) error("Index %d out of bounds in %s (max %d)", idx, SCUMMVM_CURRENT_FUNCTION, arr.size()); }

class AnimationResource : public BaseResource {
public:
	AnimationResource();
	~AnimationResource();
	void drawElement(CometSurface *destSurface, int elementIndex, int16 x, int16 y, byte parentFlags);
	uint getCelCount() const { return _cels.size(); }
	AnimationCel *getCel(int celIndex) const { ASSERT_INDEX(_cels, celIndex); return _cels[celIndex]; }
	AnimationCel *getCelByElementCommand(int elementIndex, int commandIndex);
	int16 getCelWidth(int16 celIndex) const { return getCel(celIndex)->getWidth(); }
	int16 getCelHeight(int16 celIndex) const { return getCel(celIndex)->getHeight(); }
	AnimationCommand *getElementCommand(int elementIndex, int commandIndex);
	uint getFrameListCount() const { return _anims.size(); }
	AnimationFrameList *getFrameList(int frameListIndex) const { ASSERT_INDEX(_anims, frameListIndex); return _anims[frameListIndex]; }
	uint getElementCount() const { return _elements.size(); }
	AnimationElement *getElement(int elementIndex) const { ASSERT_INDEX(_elements, elementIndex); return _elements[elementIndex]; }
	AnimationElement *getElementByFrame(AnimationFrame *frame) const { return getElement(frame->getElementIndex()); }
	AnimationFrame *getFrameListFrame(int frameListIndex, int frameIndex) const { return getFrameList(frameListIndex)->getFrame(frameIndex); }
protected:
	typedef Common::Array<uint32> OffsetArray;
	Common::Array<AnimationElement*> _elements;
	Common::Array<AnimationCel*> _cels;
	Common::Array<AnimationFrameList*> _anims;
	void free();
	void internalLoad(Common::MemoryReadStream &stream);
	void loadOffsets(Common::SeekableReadStream &sourceS, OffsetArray &offsets);
};

// ScreenResource

class ScreenResource : public BaseResource {
public:
	ScreenResource();
	~ScreenResource();

	byte *getScreen() const { return _screen; }
protected:
	byte *_screen;
	void free();
	void internalLoad(Common::MemoryReadStream &stream);
};

// PaletteResource

class PaletteResource : public BaseResource {
public:
	PaletteResource();
	~PaletteResource();

	byte *getPalette() const { return _palette; }
protected:
	byte *_palette;
	void free();
	void internalLoad(Common::MemoryReadStream &stream);
};

// SoundResource

class SoundResource : public BaseResource {
public:
	SoundResource();
	~SoundResource();

	Audio::SeekableAudioStream *makeAudioStream();
	const byte *getData() const { return _data; }
	int32 getSize() const { return _dataSize; }
protected:
	byte *_data;
	int32 _dataSize;
	void free();
	void internalLoad(Common::MemoryReadStream &stream);
};

// ScriptResource

class ScriptResource : public BaseResource {
public:
	ScriptResource();
	~ScriptResource();

	byte *getScript(int index);
	int getCount();
protected:
	byte *_scriptData;
	uint32 _scriptSize;
	void free();
	void internalLoad(Common::MemoryReadStream &stream);
};

} // End of namespace Comet

#endif
