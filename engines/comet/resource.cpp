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

#include "comet/resource.h"
#include "comet/graphics.h"
#include "comet/screen.h"
#include "common/file.h"
#include "common/stream.h"
#include "audio/decoders/raw.h"
#include "audio/decoders/voc.h"

namespace Comet {

// GenericResource

void GenericResource::internalLoad(Common::MemoryReadStream &stream) {
}

// TextResource

TextResource::TextResource() : _data(NULL), _stringCount(0), _textSize(0), _stringOffsets(NULL) {
}

TextResource::~TextResource() {
	free();
}

void TextResource::free() {
	delete[] _stringOffsets;
	delete[] _data;
}

void TextResource::internalLoad(Common::MemoryReadStream &stream) {
	uint32 firstOffs = stream.readUint32LE();
	uint32 size = stream.size();
	if (firstOffs < 4 || firstOffs > size)
		error("TextResource::internalLoad() Invalid text table");
	_stringCount = firstOffs / 4;
	_stringOffsets = new uint32[_stringCount + 1];
	_stringOffsets[0] = 0;
	for (uint i = 1; i < _stringCount; i++)
		_stringOffsets[i] = stream.readUint32LE() - firstOffs;
	_stringOffsets[_stringCount] = size - firstOffs;
	size -= firstOffs; // size of text data
	_textSize = size;
	// One byte more: loadString() copies up to the '*' that follows a string, also for the last one
	_data = new byte[size + 1];
	stream.read(_data, size);
	// decrypt the text data
	for (uint i = 0; i < size; i++)
		_data[i] = _data[i] - 0x54 * (i + 1);
	_data[size] = '*';
}

bool TextResource::hasString(uint stringIndex) const {
	return stringIndex < _stringCount && _stringOffsets[stringIndex] < _textSize;
}

byte *TextResource::getString(uint stringIndex) {
	//	We add 1 to the offset since that's where the actual text starts.
	//	The leftover byte at the beginning is the '*'-character, which
	//	serves as string terminator for the preceeding string.
	// Some tables end in garbage offsets (one of the German ones does)
	if (!hasString(stringIndex)) {
		warning("TextResource::getString() No string %u", stringIndex);
		static byte emptyText[] = { '*', 0 };
		return emptyText;
	}
	return _data + _stringOffsets[stringIndex] + 1;
}

void TextResource::loadString(uint stringIndex, byte *buffer, uint bufferSize) {
	assert(bufferSize >= 2);
	const byte *text = getString(stringIndex);
	uint32 length = 0;
	bool cut = true;
	if (hasString(stringIndex)) {
		const uint32 start = _stringOffsets[stringIndex], end = _stringOffsets[stringIndex + 1];
		cut = end <= start || end > _textSize;
		length = (cut ? _textSize : end) - start;
		if (length > bufferSize - 2) {
			length = bufferSize - 2;
			cut = true;
		}
	}
	memcpy(buffer, text, length);
	if (cut) {
		buffer[length] = 0;
		buffer[length + 1] = '*';
	}
}

// FontResource

FontResource::FontResource() : _fontData(NULL) {
}

FontResource::~FontResource() {
	free();
}

void FontResource::free() {
	delete[] _fontData;
}

void FontResource::internalLoad(Common::MemoryReadStream &stream) {
	_fontData = new byte[stream.size()];
	stream.read(_fontData, stream.size());
	uint16 skipChars = _fontData[0] * 2;
	_charHeight = _fontData[2];
	_bytesPerLine = _fontData[3];
	if (_bytesPerLine == 0)
		_bytesPerLine = READ_LE_UINT16(_fontData + 4);
	_charData = _fontData + 8;
	_charInfo = _fontData + READ_BE_UINT16(_fontData + 6) - skipChars;
}

void FontResource::drawText(int x, int y, byte *destBuffer, const byte *text, byte color) {
	static const byte startFlags[] = {
		0x80, 0x40, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01
	};

	while (*text) {
		uint16 charOfs = text[0] * 2;
		uint16 charInfo = READ_BE_UINT16(_charInfo + charOfs);
		byte charWidth = (charInfo & 0xF000) >> 12;

		if (charWidth > 0) {
			charInfo = charInfo & 0x0FFF;
			byte *charData = _charData + (charInfo >> 3);
			for (int h = 0; h < _charHeight; h++) {
				byte charMask = startFlags[charInfo & 7];
				byte charByte = charData[0];
				byte dataOfs = 0;
				for (int w = 0; w < charWidth; w++) {
					const int px = x + w, py = y + h;
					if ((charMask & charByte) && px >= 0 && px < 320 && py >= 0 && py < 200)
						destBuffer[px + py * 320] = color;
					if (charMask & 1) {
						dataOfs++;
						charByte = charData[dataOfs];
						charMask = 0x80;
					} else {
						charMask >>= 1;
					}
				}
				charData += _bytesPerLine;
			}
			x += charWidth + 1;
		} else {
			x += 3;
		}
		text++;
	}
}

int FontResource::getTextWidth(const byte *text) {
	int textWidth = 0;
	while (*text) {
		uint16 charOfs = text[0] * 2;
		uint16 charInfo = READ_BE_UINT16(_charInfo + charOfs);
		byte charWidth = (charInfo & 0xF000) >> 12;
		if (charWidth > 0)
			textWidth += charWidth + 1;
		else
			textWidth += 3;
		text++;
	}
	return textWidth;
}

// AnimationCommand

void AnimationCommand::loadFromStream(Common::SeekableReadStream &stream, bool ptAsByte) {
	_cmd = stream.readByte();
	byte pointsCount = stream.readByte();
	_arg1 = stream.readByte();
	_arg2 = stream.readByte();
	while (pointsCount--) {
		Common::Point pt;
		if (ptAsByte) {
			pt.x = (int8)stream.readByte();
			pt.y = (int8)stream.readByte();
		} else {
			pt.x = (int16)stream.readUint16LE();
			pt.y = (int16)stream.readUint16LE();
		}
		_points.push_back(pt);
	}
}

void AnimationCommand::draw(CometSurface *destSurface, AnimationResource *animation, int16 x, int16 y, byte parentFlags, bool scaled, int16 scale) {

	Common::Array<Common::Point> points;

	// The commands' points need to be adjusted according to the parentFlags and the x/y position
	points.reserve(_points.size() + 1);
	for (uint i = 0; i < _points.size(); i++) {
		int16 ax = _points[i].x;
		int16 ay = _points[i].y;
		if (parentFlags & 0x80)
			ax = -ax;
		if (parentFlags & 0x20)
			ay = -ay;
		if (scaled) {
			ax = (int16)((ax * scale) >> 8);
			ay = (int16)((ay * scale) >> 8);
		}
		points.push_back(Common::Point(x + ax, y + ay));
	}

	// Inside a scaled draw, nested elements and bitmaps get no inherited mirror flags. The original gives them a leftover
	// value from the last unscaled draw instead, which the engine has no equivalent of
	if (scaled)
		parentFlags = 0;

	switch (_cmd) {

	case kActElement:
	{
		int16 subElementIndex = getArgAsInt16() & 0x0FFF;
		AnimationElement *subElement = animation->getElement(subElementIndex);
		subElement->draw(destSurface, animation, points[0].x, points[0].y, parentFlags | (_arg2 & 0xA0));
		break;
	}

	case kActCelSprite:
	{
		int16 celIndex = getArgAsInt16() & 0x0FFF;
		int16 celX = points[0].x, celY = points[0].y;
		if (parentFlags & 0x80)
			celX -= animation->getCelWidth(celIndex);
		if (parentFlags & 0x20)
			celY += animation->getCelHeight(celIndex);
		// The bitmap's own mirror request is toggled by the inherited flags (a nested element, in contrast, adds its flags)
		destSurface->drawAnimationCelSprite(*animation->getCel(celIndex), celX, celY, parentFlags ^ (_arg2 & 0xA0));
		break;
	}

	case kActFilledPolygon:
		destSurface->drawFilledPolygon(points, _arg2, _arg1);
		break;

	case kActRectangle:
		destSurface->drawRectangle(points, _arg2, _arg1);
		break;

	case kActPolygon:
		destSurface->drawPolygon(points, _arg2);
		break;

	case kActPixels:
		destSurface->drawPixels(points, _arg2);
		break;

	case kActCelRle:
	{
		AnimationCel *cel = animation->getCel(getArgAsInt16() & 0x3FFF);
		destSurface->drawAnimationCelRle(*cel, points[0].x, points[0].y - cel->getHeight() + 1);
		break;
	}

	default:
		warning("Screen::drawAnimationCommand() Unknown command %d", _cmd);

	}

}

bool AnimationCommand::getBlockingRect(AnimationResource *animation, Common::Rect &blockingRect) {
	// Only element pieces have a size here: for the other piece types the original reads the two bytes in front of
	// the record, which are 0 in every overlay of the game, so those pieces make no rectangle
	byte elemWidth = 0, elemHeight = 0;
	if (_cmd == 0) {
		AnimationElement *objectElement = animation->getElement(getArgAsInt16() & 0x7FFF);
		elemWidth = objectElement->getWidth();
		elemHeight = objectElement->getHeight();
	}
	if (elemWidth / 2 > 0) {
		// The position and the half width are each halved (truncating) before they are added or subtracted
		blockingRect.left = _cmd == 0 ? _points[0].x / 2 - elemWidth / 2 : _points[0].x / 2;
		blockingRect.top = _points[0].y - (elemHeight / 16 % 4 * 4 + 4);
		blockingRect.right = _points[0].x / 2 + elemWidth / 2;
		blockingRect.bottom = _points[0].y;
		return true;
	}
	return false;
}

// AnimationElement

AnimationElement::~AnimationElement() {
	for (Common::Array<AnimationCommand*>::iterator iter = _commands.begin(); iter != _commands.end(); ++iter)
		delete (*iter);
}

void AnimationElement::loadFromStream(Common::SeekableReadStream &stream) {
	_width = stream.readByte();
	_height = stream.readByte();
	_flags = stream.readByte();
	byte cmdCount = stream.readByte();
	while (cmdCount--) {
		AnimationCommand *animationCommand = new AnimationCommand();
		animationCommand->loadFromStream(stream, _flags & 0x10);
		_commands.push_back(animationCommand);
	}
}

void AnimationElement::draw(CometSurface *destSurface, AnimationResource *animation, int16 x, int16 y, byte parentFlags, bool scaled, int16 scale) {
	byte flags = _flags | (parentFlags & 0xA0);
	for (Common::Array<AnimationCommand*>::iterator iter = _commands.begin(); iter != _commands.end(); ++iter)
		(*iter)->draw(destSurface, animation, x, y, flags, scaled, scale);
}

// AnimationCel

AnimationCel::~AnimationCel() {
	delete[] _data;
}

void AnimationCel::loadFromStream(Common::SeekableReadStream &stream) {
	_flags = stream.readUint16LE();
	_width = stream.readByte() * 16;
	_height = stream.readByte();
	byte *data = new byte[_dataSize];
	stream.read(data, _dataSize);
	_data = data;
}

// AnimationFrame

void AnimationFrame::loadFromStream(Common::SeekableReadStream &stream) {
	_elementIndex = stream.readUint16LE();
	_flags = stream.readUint16LE();
	_xOffs = (int16)stream.readUint16LE();
	_yOffs = (int16)stream.readUint16LE();
}

void AnimationFrame::accumulateDrawOffset(int &x, int &y) {
	x += _xOffs;
	y += _yOffs;
}

// AnimationFrameList

AnimationFrameList::~AnimationFrameList() {
	for (Common::Array<AnimationFrame*>::iterator iter = _frames.begin(); iter != _frames.end(); ++iter)
		delete (*iter);
}

void AnimationFrameList::loadFromStream(Common::SeekableReadStream &stream) {
	_priority = stream.readByte();
	byte frameCount = stream.readByte();
	while (frameCount--) {
		AnimationFrame *animationFrame = new AnimationFrame();
		animationFrame->loadFromStream(stream);
		_frames.push_back(animationFrame);
	}
}

void AnimationFrameList::accumulateDrawOffset(int &x, int &y, int targetFrameIndex) {
	for (int frameIndex = 0; frameIndex <= targetFrameIndex; ++frameIndex)
		_frames[frameIndex]->accumulateDrawOffset(x, y);
}

// AnimationResource

AnimationResource::AnimationResource() {
}

AnimationResource::~AnimationResource() {
	free();
}

void AnimationResource::drawElement(CometSurface *destSurface, int elementIndex, int16 x, int16 y, byte parentFlags) {
	if (_elements.size() <= (uint)elementIndex || _elements[elementIndex] == nullptr)
		return;
	_elements[elementIndex]->draw(destSurface, this, x, y, parentFlags);
}

AnimationCel *AnimationResource::getCelByElementCommand(int elementIndex, int commandIndex) {
	AnimationCommand *cmd = _elements[elementIndex]->getCommand(commandIndex);
	return _cels[cmd->getArgAsInt16() & 0x0FFF];
}

AnimationCommand *AnimationResource::getElementCommand(int elementIndex, int commandIndex) {
	return _elements[elementIndex]->_commands[commandIndex];
}

void AnimationResource::free() {
	for (Common::Array<AnimationElement*>::iterator iter = _elements.begin(); iter != _elements.end(); ++iter)
		delete (*iter);
	_elements.clear();
	for (Common::Array<AnimationCel*>::iterator iter = _cels.begin(); iter != _cels.end(); ++iter)
		delete (*iter);
	_cels.clear();
	for (Common::Array<AnimationFrameList*>::iterator iter = _anims.begin(); iter != _anims.end(); ++iter)
		delete (*iter);
	_anims.clear();
}

void AnimationResource::internalLoad(Common::MemoryReadStream &stream) {
	OffsetArray sectionOffsets, offsets;

	loadOffsets(stream, sectionOffsets);

	if (sectionOffsets.size() < 4)
		error("Animation::load() Unexpected section count");

	// Load animation elements
	stream.seek(sectionOffsets[0]);
	loadOffsets(stream, offsets);
	for (uint i = 0; i < offsets.size(); i++) {
		stream.seek(sectionOffsets[0] + offsets[i] - 2);
		AnimationElement *animationElement = new AnimationElement();
		animationElement->loadFromStream(stream);
		_elements.push_back(animationElement);
	}

	// Load animation cels
	stream.seek(sectionOffsets[1]);
	loadOffsets(stream, offsets);
	offsets.push_back(sectionOffsets[2] - sectionOffsets[1]);
	for (uint i = 0; i < offsets.size() - 1; i++) {
		uint32 celDataSize = offsets[i + 1] - offsets[i] - 2;
		stream.seek(sectionOffsets[1] + offsets[i] - 2);
		AnimationCel *animationCel = new AnimationCel(celDataSize);
		animationCel->loadFromStream(stream);
		_cels.push_back(animationCel);
	}

	// Load animation frames
	stream.seek(sectionOffsets[2]);
	loadOffsets(stream, offsets);
	for (uint i = 0; i < offsets.size(); i++) {
		stream.seek(sectionOffsets[2] + offsets[i]);
		AnimationFrameList *animationFrameList = new AnimationFrameList();
		animationFrameList->loadFromStream(stream);
		_anims.push_back(animationFrameList);
	}

	// NOTE Load section 4 data (never used in Comet, maybe in Eternam)
}

void AnimationResource::loadOffsets(Common::SeekableReadStream &sourceS, OffsetArray &offsets) {
	offsets.clear();
	uint32 offset = sourceS.readUint32LE();
	uint count = offset / 4;
	while (count--) {
		offsets.push_back(offset);
		offset = sourceS.readUint32LE();
	}
}

// ScreenResource

ScreenResource::ScreenResource() : _screen(NULL) {
}

ScreenResource::~ScreenResource() {
	free();
}

void ScreenResource::free() {
	delete[] _screen;
}

void ScreenResource::internalLoad(Common::MemoryReadStream &stream) {
	if (stream.size() != 64000)
		error("ScreenResource::internalLoad() Unexpected data size (%d)", (int)stream.size());
	_screen = new byte[stream.size()];
	stream.read(_screen, stream.size());
}

// PaletteResource

PaletteResource::PaletteResource() : _palette(NULL) {
}

PaletteResource::~PaletteResource() {
	free();
}

void PaletteResource::free() {
	delete[] _palette;
}

void PaletteResource::internalLoad(Common::MemoryReadStream &stream) {
	if (stream.size() != 768)
		error("PaletteResource::internalLoad() Unexpected data size (%d)", (int)stream.size());
	_palette = new byte[stream.size()];
	stream.read(_palette, stream.size());
}

// SoundResource

SoundResource::SoundResource() : _data(NULL), _dataSize(0) {
}

SoundResource::~SoundResource() {
	free();
}

void SoundResource::free() {
	delete[] _data;
	_data = NULL;
}

void SoundResource::internalLoad(Common::MemoryReadStream &stream) {
	_dataSize = stream.size();
	if (_dataSize == 0)
		return;
	_data = new byte[_dataSize];
	stream.read(_data, _dataSize);
	// For speech sounds, the VOC header's first byte is '\0' instead of 'C' so we have to work around it
	_data[0] = 'C';
}

Audio::SeekableAudioStream *SoundResource::makeAudioStream() {
	// A spoken line can be several VOC files one after the other, they are joined into one sample here.
	if (!_data)
		return NULL;
	const uint kHeaderSize = 26, kBlockHeaderSize = 4;
	if (_dataSize > (int32)(kHeaderSize + kBlockHeaderSize + 2) && _data[0] == 'C' && _data[kHeaderSize] == 1) {
		uint pos = 0, pieces = 0, pcmSize = 0;
		int rate = 0;

		while (pos + kHeaderSize + kBlockHeaderSize + 2 <= (uint)_dataSize && _data[pos + kHeaderSize] == 1) {
			const uint blockSize = READ_LE_UINT24(_data + pos + kHeaderSize + 1);
			const byte divisor = _data[pos + kHeaderSize + kBlockHeaderSize];
			if (pieces == 0)
				rate = 1000000 / (256 - divisor);
			pcmSize += blockSize - 2;
			pieces++;
			pos += kHeaderSize + kBlockHeaderSize + blockSize + 1;
		}
		if (pieces > 1) { // merge the multiple VOC pieces into one PCM stream
			byte *pcm = (byte *)malloc(pcmSize);
			uint out = 0;
			pos = 0;
			for (uint piece = 0; piece < pieces; piece++) {
				const uint blockSize = READ_LE_UINT24(_data + pos + kHeaderSize + 1);
				memcpy(pcm + out, _data + pos + kHeaderSize + kBlockHeaderSize + 2, MIN<uint>(blockSize - 2, _dataSize - (pos + kHeaderSize + kBlockHeaderSize + 2)));
				out += blockSize - 2;
				pos += kHeaderSize + kBlockHeaderSize + blockSize + 1;
			}
			return Audio::makeRawStream(pcm, pcmSize, rate, Audio::FLAG_UNSIGNED, DisposeAfterUse::YES);
		}
	}
	Common::MemoryReadStream *vocStream = new Common::MemoryReadStream(_data, _dataSize, DisposeAfterUse::NO);
	return Audio::makeVOCStream(vocStream, Audio::FLAG_UNSIGNED, DisposeAfterUse::YES);
}

// ScriptResource

ScriptResource::ScriptResource() : _scriptData(NULL), _scriptSize(0) {
}

ScriptResource::~ScriptResource() {
	free();
}

byte *ScriptResource::getScript(int index) {
	if (index < 0 || (uint32)(index + 1) * 2 > _scriptSize)
		error("ScriptResource::getScript() No script %d", index);
	const uint16 offset = READ_LE_UINT16(_scriptData + index * 2);
	if (offset > _scriptSize)
		error("ScriptResource::getScript() Invalid offset of script %d", index);
	return _scriptData + offset;
}

int ScriptResource::getCount() {
	return _scriptSize >= 2 ? READ_LE_UINT16(_scriptData) / 2 : 0;
}

void ScriptResource::free() {
	delete[] _scriptData;
}

void ScriptResource::internalLoad(Common::MemoryReadStream &stream) {
	_scriptSize = stream.size();
	_scriptData = new byte[_scriptSize];
	stream.read(_scriptData, _scriptSize);
}

} // End of namespace Comet
