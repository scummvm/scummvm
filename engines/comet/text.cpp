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

#include "common/system.h"
#include "common/util.h"

#include "comet/text.h"

namespace Comet {

TextReader::TextReader(CometEngine *vm)
	: _vm(vm), _cachedTextResource(NULL), _cachedTextResourceTableIndex(-1) {
}

TextReader::~TextReader() {
	delete _cachedTextResource;
}

void TextReader::setTextFilename(const char *filename) {
	_textFilename = filename;	
	_cachedTextResourceTableIndex = -1;
	delete _cachedTextResource;
}

TextResource *TextReader::loadTextResource(uint tableIndex) {
	TextResource *textResource = new TextResource();
	_vm->_res->loadFromCC4(textResource, _textFilename.c_str(), tableIndex);
	return textResource;
}

byte *TextReader::getString(uint tableIndex, uint stringIndex) {
	return getCachedTextResource(tableIndex)->getString(stringIndex);
}

void TextReader::loadString(uint tableIndex, uint stringIndex, byte *buffer) {
	getCachedTextResource(tableIndex)->loadString(stringIndex, buffer);
}

TextResource *TextReader::getCachedTextResource(uint tableIndex) {
	if ((uint)_cachedTextResourceTableIndex != tableIndex || !_cachedTextResource) {
		debug("TextReader::getCachedTextResource() loading table %d", tableIndex);
		delete _cachedTextResource;
		_cachedTextResource = loadTextResource(tableIndex);
		_cachedTextResourceTableIndex = tableIndex;
	}
	return _cachedTextResource;
}

} // End of namespace Comet
