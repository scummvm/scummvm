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

#include "common/endian.h"
#include "common/rect.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "bolt/carnival/cdi_display.h"
#include "bolt/carnival/cdi_pointer.h"

namespace Bolt {

static const uint32 kTransparentBlack = 0x00101010;

static const uint32 kDisplayColors[16] = {
	0x00000000, 0x0000007B, 0x00007B00, 0x00007B7B, 0x007B0000, 0x007B007B, 0x007B7B00, 0x007B7B7B,
	0x00000000, 0x000000F9, 0x0000F900, 0x0000F9F9, 0x00F90000, 0x00F900F9, 0x00F9F900, 0x00F9F9F9
};

static const byte kDyuvDeltas[16] = {
	0, 1, 4, 9, 16, 27, 44, 79, 128, 177, 212, 229, 240, 247, 252, 255
};

CdiCompositor::CdiCompositor(const Graphics::PixelFormat &format) {
	int32 i;

	_format = format;
	_errno = 0;

	if (_format.bytesPerPixel != 4)
		error("CdiCompositor::CdiCompositor(): A 32-bit output format is required");

	_frame.create(kScreenWidth, kScreenHeight, _format);
	_frame.fillRect(Common::Rect(0, 0, kScreenWidth, kScreenHeight), _format.RGBToColor(0, 0, 0));

	_videoPathOpen = false;
	_pointerPathOpen = false;

	_execFct[0] = 0;
	_execFct[1] = 0;
	_executing = false;

	_signalCode = 0;
	_signalArmed = false;
	_interruptPending = false;

	_icm = 0;
	_tcr = 0;
	_planeOrder = 0;
	_backdrop = 0;

	for (i = 0; i < 256; i++) {
		_clut[i] = 0;
		_latchedClut[i] = 0;
	}

	for (i = 0; i < 2; i++) {
		_clutBank[i] = 0;
		_keyColor[i] = 0;
		_maskColor[i] = 0;
		_dyuvStart[i] = 0;
		_weight[i] = 0;
		_displayParams[i] = 0;
		_vsr[i] = 0;
		_dcpLct[i] = -1;
		_dcpLine[i] = 0;
		_latchedKey[i] = 0;
		_latchedMask[i] = 0;
		_latchedDyuvStart[i] = 0;
		_latchedWeight[i] = 0;
	}

	_rowCount = 0;
	_topRows = 0;

	_addressWarned = false;

	_latchedBackdrop = 0;
	_latchedIcm = 0;
	_latchedPlaneOrder = 0;

	_pointer = nullptr;
	_pointerX = 0;
	_pointerY = 0;
	_pointerOrgX = 0;
	_pointerOrgY = 0;
}

CdiCompositor::~CdiCompositor() {
	_frame.free();
}

void CdiCompositor::warnUnregisteredAddress(uint32 address) {
	if (_addressWarned)
		return;

	_addressWarned = true;
	warning("CdiCompositor::warnUnregisteredAddress(): The video start address 0x%06X does not name a registered buffer", address);
}

int32 CdiCompositor::openPath(const Common::String &name) {
	if (name == "/video") {
		_videoPathOpen = true;
		return kVideoPath;
	}

	if (name == "/pointer") {
		_pointerPathOpen = true;
		return kPointerPath;
	}

	_errno = kErrParam;
	return -1;
}

int32 CdiCompositor::closePath(int32 path) {
	if (path == kVideoPath && _videoPathOpen) {
		_videoPathOpen = false;
		_executing = false;
		return 0;
	}

	if (path == kPointerPath && _pointerPathOpen) {
		_pointerPathOpen = false;
		return 0;
	}

	_errno = kErrBadPath;
	return -1;
}

bool CdiCompositor::checkVideoPath(int32 path) {
	if (path != kVideoPath || !_videoPathOpen) {
		_errno = kErrBadPath;
		return false;
	}

	return true;
}

bool CdiCompositor::checkPointerPath(int32 path) {
	if (path != kPointerPath || !_pointerPathOpen) {
		_errno = kErrBadPath;
		return false;
	}

	return true;
}

CdiCompositor::FieldTable *CdiCompositor::getFct(int32 id) {
	if (id < 1 || id > (int32)_fcts.size() || !_fcts[id - 1].used)
		return nullptr;

	return &_fcts[id - 1];
}

CdiCompositor::LineTable *CdiCompositor::getLct(int32 id) {
	if (id < 1 || id > (int32)_lcts.size() || !_lcts[id - 1].used)
		return nullptr;

	return &_lcts[id - 1];
}

uint32 CdiCompositor::registerBuffer(byte *buffer, uint32 size) {
	BusBuffer entry;
	uint32 base = 0x1000;
	uint32 span = (size + 0xFF) & ~0xFFu;
	bool moved;
	uint32 i;

	for (i = 0; i < _busBuffers.size(); i++) {
		if (_busBuffers[i].host == buffer) {
			_busBuffers[i].size = size;
			return _busBuffers[i].base;
		}
	}

	do {
		moved = false;

		for (i = 0; i < _busBuffers.size(); i++) {
			uint32 otherSpan = (_busBuffers[i].size + 0xFF) & ~0xFFu;

			if (base < _busBuffers[i].base + otherSpan && base + span > _busBuffers[i].base) {
				base = _busBuffers[i].base + otherSpan;
				moved = true;
			}
		}
	} while (moved);

	if (base + span > (uint32)kBusLimit) {
		warning("CdiCompositor::registerBuffer(): The bus address space is full");
		return 0;
	}

	entry.host = buffer;
	entry.size = size;
	entry.base = base;
	_busBuffers.push_back(entry);

	return base;
}

void CdiCompositor::unregisterBuffer(byte *buffer) {
	uint32 i;

	for (i = 0; i < _busBuffers.size(); i++) {
		if (_busBuffers[i].host == buffer) {
			_busBuffers.remove_at(i);
			return;
		}
	}
}

uint32 CdiCompositor::busAddress(const byte *pointer) const {
	uint32 i;

	for (i = 0; i < _busBuffers.size(); i++) {
		if (pointer >= _busBuffers[i].host && pointer < _busBuffers[i].host + _busBuffers[i].size)
			return _busBuffers[i].base + (uint32)(pointer - _busBuffers[i].host);
	}

	warning("CdiCompositor::busAddress(): The buffer is not registered");
	return 0;
}

const byte *CdiCompositor::hostPointer(uint32 address, uint32 size) const {
	uint32 i;

	for (i = 0; i < _busBuffers.size(); i++) {
		if (address >= _busBuffers[i].base && address + size <= _busBuffers[i].base + _busBuffers[i].size)
			return _busBuffers[i].host + (address - _busBuffers[i].base);
	}

	return nullptr;
}

const byte *CdiCompositor::hostSpan(uint32 address, uint32 *size) const {
	uint32 i;

	for (i = 0; i < _busBuffers.size(); i++) {
		if (address >= _busBuffers[i].base && address < _busBuffers[i].base + _busBuffers[i].size) {
			*size = _busBuffers[i].base + _busBuffers[i].size - address;
			return _busBuffers[i].host + (address - _busBuffers[i].base);
		}
	}

	*size = 0;
	return nullptr;
}

uint32 CdiCompositor::rl7RowLength(uint32 address) {
	const byte *data;
	uint32 available;
	uint32 position = 0;
	uint32 length;
	int32 x = 0;
	byte value;

	data = hostSpan(address, &available);
	if (data == nullptr)
		return 0;

	while (x < kScreenWidth) {
		if (position >= available)
			break;

		value = data[position++];
		length = 1;

		if (value & 0x80) {
			if (position >= available)
				break;

			length = data[position++];
		}

		if (length == 0)
			length = kScreenWidth - x;

		x += (int32)length;
	}

	if (x < kScreenWidth)
		return 0;

	return position;
}

int32 CdiCompositor::dcCrfct(int32 path, int32 planeno, int32 fctlen, int32 res) {
	FieldTable table;
	int32 i;

	if (!checkVideoPath(path))
		return -1;

	if ((planeno & 0xFFFF) > 1 || (res & 0xFFFF) != 0) {
		_errno = kErrParam;
		return -1;
	}

	table.used = true;

	for (i = 0; i < (fctlen & 0xFFFF); i++)
		table.words.push_back(kNop);

	_fcts.push_back(table);
	return (int32)_fcts.size();
}

int32 CdiCompositor::dcCrlct(int32 path, int32 planeno, int32 lctlen, int32 res) {
	LineTable table;
	int32 i;

	if (!checkVideoPath(path))
		return -1;

	if ((planeno & 0xFFFF) > 1 || (res & 0xFFFF) != 0) {
		_errno = kErrParam;
		return -1;
	}

	table.used = true;
	table.lines = ((lctlen & 0xFFFF) + 1) >> 1;

	for (i = 0; i < table.lines * kLctColumns; i++)
		table.words.push_back(kNop);

	_lcts.push_back(table);
	return (int32)_lcts.size();
}

int32 CdiCompositor::dcIntl(int32 path, int32 mode) {
	if (!checkVideoPath(path))
		return -1;

	return 0;
}

int32 CdiCompositor::dcSetcmp(int32 path, int32 mode) {
	if (!checkVideoPath(path))
		return -1;

	return 0;
}

int32 CdiCompositor::dcFlnk(int32 path, int32 fct, int32 lct, int32 line) {
	FieldTable *table;
	LineTable *target;
	int32 physicalLine = (line & 0xFFFF) >> 1;

	if (!checkVideoPath(path))
		return -1;

	table = getFct(fct & 0xFFFF);
	target = getLct(lct & 0xFFFF);
	if (table == nullptr || target == nullptr || physicalLine >= target->lines) {
		_errno = kErrParam;
		return -1;
	}

	table->linkLct = lct & 0xFFFF;
	table->linkLine = physicalLine;
	return 0;
}

int32 CdiCompositor::dcLlnk(int32 path, int32 lct1, int32 line1, int32 lct2, int32 line2) {
	LineTable *source;
	LineTable *target;
	int32 sourceLine = (line1 & 0xFFFF) >> 1;
	int32 targetLine = (line2 & 0xFFFF) >> 1;

	if (!checkVideoPath(path))
		return -1;

	source = getLct(lct1 & 0xFFFF);
	target = getLct(lct2 & 0xFFFF);
	if (source == nullptr || target == nullptr || sourceLine >= source->lines || targetLine >= target->lines) {
		_errno = kErrParam;
		return -1;
	}

	// The link is stored as a "reload display control pointer and stop" word that names the target table and line
	source->words[sourceLine * kLctColumns + kLctColumns - 1] = 0x30000000 | (((uint32)lct2 & 0xFF) << 16) | ((uint32)targetLine & 0xFFFF);
	return 0;
}

int32 CdiCompositor::dcWrli(int32 path, int32 lct, int32 line, int32 insnum, uint32 instruct) {
	LineTable *table;
	int32 physicalLine = (line & 0xFFFF) >> 1;

	if (!checkVideoPath(path))
		return -1;

	table = getLct(lct & 0xFFFF);
	if (table == nullptr || physicalLine >= table->lines || insnum < 0 || insnum >= kLctColumns) {
		_errno = kErrParam;
		return -1;
	}

	table->words[physicalLine * kLctColumns + insnum] = instruct;
	return 0;
}

int32 CdiCompositor::dcWrfi(int32 path, int32 fct, int32 number, uint32 instruct) {
	FieldTable *table;

	if (!checkVideoPath(path))
		return -1;

	table = getFct(fct & 0xFFFF);
	if (table == nullptr || (number & 0xFFFF) >= (int32)table->words.size()) {
		_errno = kErrParam;
		return -1;
	}

	table->words[number & 0xFFFF] = instruct;
	return 0;
}

int32 CdiCompositor::dcSsig(int32 path, int32 signal, int32 count) {
	if (!checkVideoPath(path))
		return -1;

	_signalCode = signal & 0xFFFF;
	_signalArmed = true;
	return 0;
}

int32 CdiCompositor::dcExec(int32 path, int32 fctA, int32 fctB) {
	if (!checkVideoPath(path))
		return -1;

	_execFct[0] = fctA & 0xFFFF;
	_execFct[1] = fctB & 0xFFFF;
	_executing = true;
	return 0;
}

int32 CdiCompositor::dcPwrlct(int32 path, int32 lct, int32 line, int32 col, int32 numlines, int32 numcols, const byte *buff) {
	LineTable *table;
	int32 y;
	int32 x;

	if (!checkVideoPath(path))
		return -1;

	table = getLct(lct & 0xFFFF);
	line &= 0xFFFF;
	col &= 0xFFFF;
	numlines &= 0xFFFF;
	numcols &= 0xFFFF;

	if (table == nullptr || line + numlines > table->lines || col + numcols > kLctColumns) {
		_errno = kErrParam;
		return -1;
	}

	for (y = 0; y < numlines; y++) {
		for (x = 0; x < numcols; x++) {
			table->words[(line + y) * kLctColumns + col + x] = READ_BE_UINT32(buff);
			buff += 4;
		}
	}

	return 0;
}

int32 CdiCompositor::dcWrfct(int32 path, int32 fct, int32 startins, int32 count, const byte *buff) {
	FieldTable *table;
	int32 i;

	if (!checkVideoPath(path))
		return -1;

	table = getFct(fct & 0xFFFF);
	startins &= 0xFFFF;
	count &= 0xFFFF;

	if (table == nullptr || startins + count > (int32)table->words.size()) {
		_errno = kErrParam;
		return -1;
	}

	for (i = 0; i < count; i++)
		table->words[startins + i] = READ_BE_UINT32(buff + i * 4);

	return 0;
}

int32 CdiCompositor::ptCoord(int32 path, uint32 *buttons, int32 *x, int32 *y) {
	if (!checkPointerPath(path))
		return -1;

	int32 dx = 0;
	int32 dy = 0;

	*buttons = 0;

	if (_pointer != nullptr) {
		_pointer->getDelta(_cursor.enabled, (_cursor.x + _cursor.orgX) >> 1, ((_cursor.y + _cursor.orgY) >> 1) - _topRows, &dx, &dy);
		*buttons = _pointer->getButtons();
	}

	*x = (int16)(_pointerX - _pointerOrgX + dx * 2);
	*y = (int16)(_pointerY - _pointerOrgY + dy * 2);
	return 0;
}

int32 CdiCompositor::ptPos(int32 path, int32 x, int32 y) {
	if (!checkPointerPath(path))
		return -1;

	_pointerX = (int16)x;
	_pointerY = (int16)y;
	return 0;
}

int32 CdiCompositor::ptOrg(int32 path, int32 x, int32 y) {
	if (!checkPointerPath(path))
		return -1;

	_pointerOrgX = (int16)x;
	_pointerOrgY = (int16)y;
	return 0;
}

int32 CdiCompositor::gcOrg(int32 path, int32 x, int32 y) {
	if (!checkVideoPath(path))
		return -1;

	_cursor.orgX = (int16)x;
	_cursor.orgY = (int16)y;
	return 0;
}

int32 CdiCompositor::gcPos(int32 path, int32 x, int32 y) {
	if (!checkVideoPath(path))
		return -1;

	_cursor.x = (int16)x;
	_cursor.y = (int16)y;
	return 0;
}

int32 CdiCompositor::gcShow(int32 path) {
	if (!checkVideoPath(path))
		return -1;

	_cursor.enabled = true;
	return 0;
}

int32 CdiCompositor::gcHide(int32 path) {
	if (!checkVideoPath(path))
		return -1;

	_cursor.enabled = false;
	return 0;
}

int32 CdiCompositor::gcCol(int32 path, uint32 color) {
	if (!checkVideoPath(path))
		return -1;

	_cursor.color = ((color >> 31) & 1) << 3 | ((color >> 23) & 1) << 2 | ((color >> 15) & 1) << 1 | ((color >> 7) & 1);
	return 0;
}

int32 CdiCompositor::gcPtn(int32 path, int32 hitx, int32 hity, int32 width, int32 height, int32 res, const byte *pattern) {
	int32 i;

	if (!checkVideoPath(path))
		return -1;

	_cursor.hitX = (int16)hitx;
	_cursor.hitY = (int16)hity;

	for (i = 0; i < 16; i++)
		_cursor.pattern[i] = READ_BE_UINT16(pattern + i * 2);

	return 0;
}

int32 CdiCompositor::gcBlnk(int32 path, uint32 blnkconst) {
	if (!checkVideoPath(path))
		return -1;

	return 0;
}

void CdiCompositor::setRegister(int path, uint8 reg, uint32 value) {
	if (reg >= 0x80 && reg < 0xC0) {
		_clut[(_clutBank[path] * 0x40 + (reg - 0x80)) & 0xFF] = value & 0x00FCFCFC;
		return;
	}

	switch (reg) {
	case 0xC0:
		if (path == 0)
			_icm = value;
		break;
	case 0xC1:
		if (path == 0)
			_tcr = value;
		break;
	case 0xC2:
		if (path == 0)
			_planeOrder = value & 7;
		break;
	case 0xC3:
		_clutBank[path] = path ? (2 | (value & 1)) : (value & 3);
		break;
	case 0xC4:
		if (path == 0)
			_keyColor[0] = value & 0x00FCFCFC;
		break;
	case 0xC6:
		if (path == 1)
			_keyColor[1] = value & 0x00FCFCFC;
		break;
	case 0xC7:
		if (path == 0)
			_maskColor[0] = value & 0x00FCFCFC;
		break;
	case 0xC9:
		if (path == 1)
			_maskColor[1] = value & 0x00FCFCFC;
		break;
	case 0xCA:
		if (path == 0)
			_dyuvStart[0] = value;
		break;
	case 0xCB:
		if (path == 1)
			_dyuvStart[1] = value;
		break;
	case 0xD8:
		if (path == 0)
			_backdrop = value;
		break;
	case 0xD9:
	case 0xDA:
		break;
	case 0xDB:
		if (path == 0)
			_weight[0] = value & 0x3F;
		break;
	case 0xDC:
		if (path == 1)
			_weight[1] = value & 0x3F;
		break;
	default:
		break;
	}
}

void CdiCompositor::executeIca(int path, uint32 word) {
	switch (word >> 28) {
	case 1:
		break;
	case 7:
		if ((word >> 24) & 8)
			_displayParams[path] = word & 0x1F;
		else
			setRegister(path, (uint8)(word >> 24), word & 0x00FFFFFF);
		break;
	default:
		setRegister(path, (uint8)(word >> 24), word & 0x00FFFFFF);
		break;
	}
}

void CdiCompositor::executeFct(int path, FieldTable *fct) {
	uint32 i;

	for (i = 0; i < fct->words.size(); i++)
		executeIca(path, fct->words[i]);

	_dcpLct[path] = fct->linkLct;
	_dcpLine[path] = fct->linkLine;
	_vsr[path] = 0;
}

bool CdiCompositor::runDcaRow(int path) {
	LineTable *table = getLct(_dcpLct[path]);
	int32 line = _dcpLine[path];
	int32 col;
	uint32 word;
	bool linked = false;
	bool stop = false;

	if (table == nullptr || line >= table->lines)
		return false;

	_dcpLine[path] = line + 1;

	for (col = 0; col < kLctColumns && !stop; col++) {
		word = table->words[line * kLctColumns + col];

		switch (word >> 28) {
		case 3:
			_dcpLct[path] = (word >> 16) & 0xFF;
			_dcpLine[path] = word & 0xFFFF;
			linked = true;
			stop = true;
			break;
		case 4:
			_vsr[path] = word & 0x003FFFFF;
			break;
		case 6:
			_interruptPending = true;
			break;
		case 7:
			if ((word >> 24) & 8)
				_displayParams[path] = word & 0x1F;
			else
				setRegister(path, (uint8)(word >> 24), word & 0x00FFFFFF);
			break;
		case 1:
		case 2:
			break;
		default:
			setRegister(path, (uint8)(word >> 24), word & 0x00FFFFFF);
			break;
		}
	}

	return linked;
}

void CdiCompositor::setExternalVideo(const Graphics::Surface *picture, int32 displayX, int32 displayY, int32 windowX, int32 windowY, int32 windowWidth, int32 windowHeight) {
	_external.picture = picture;
	_external.displayX = displayX;
	_external.displayY = displayY;
	_external.windowX = windowX;
	_external.windowY = windowY;
	_external.windowWidth = windowWidth;
	_external.windowHeight = windowHeight;
}

bool CdiCompositor::externalPixel(int32 x, int32 y, uint32 *pixel) const {
	const Graphics::Surface *picture = _external.picture;
	int32 width;
	int32 height;
	int32 row;
	int32 column;
	uint32 value;
	byte red;
	byte green;
	byte blue;

	if (picture == nullptr)
		return false;

	width = picture->w - _external.windowX;
	if (_external.windowWidth > 0 && _external.windowWidth < width)
		width = _external.windowWidth;

	height = picture->h - _external.windowY;
	if (_external.windowHeight > 0 && _external.windowHeight < height)
		height = _external.windowHeight;

	row = _topRows + kVideoRowOffset + y - _external.displayY;
	column = x - _external.displayX;

	if (row < 0 || row >= height || column < 0 || column >= width)
		return false;

	row += _external.windowY;
	column += _external.windowX;

	if (row >= picture->h || column >= picture->w)
		return false;

	if (picture->format.bytesPerPixel == 4)
		value = *(const uint32 *)picture->getBasePtr(column, row);
	else
		value = *(const uint16 *)picture->getBasePtr(column, row);

	if (picture->format == _format) {
		*pixel = value;
	} else {
		picture->format.colorToRGB(value, red, green, blue);
		*pixel = _format.RGBToColor(red, green, blue);
	}

	return true;
}

int32 CdiCompositor::latchField() {
	FieldTable *fct;
	int32 path;
	int32 row;
	int32 imageStart = -1;
	bool linked[2];
	int32 signal = 0;
	int32 i;

	_interruptPending = false;
	_rowCount = 0;
	_topRows = 0;

	if (_executing) {
		for (path = 0; path < 2; path++) {
			_dcpLct[path] = -1;
			_dcpLine[path] = 0;
			_vsr[path] = 0;

			fct = getFct(_execFct[path]);
			if (fct != nullptr)
				executeFct(path, fct);
		}

		for (row = 0; row < kMaxDisplayRows && _rowCount < kScreenHeight; row++) {
			linked[1] = runDcaRow(1);
			linked[0] = runDcaRow(0);

			if (imageStart < 0 && linked[0]) {
				imageStart = row + 1;
				_topRows = row;
			}

			if (imageStart >= 0 && row >= imageStart) {
				RowState &state = _rows[_rowCount];

				state.icm = _icm;
				state.tcr = _tcr;

				for (path = 0; path < 2; path++) {
					uint32 icm = path ? ((_icm >> 8) & 0xF) : (_icm & 0xF);

					state.vsr[path] = _vsr[path];
					state.fileType[path] = _displayParams[path] & 3;

					if (_vsr[path] != 0) {
						if (icm == 3 && state.fileType[path] < 2)
							_vsr[path] += kScreenWidth;
						else if (icm == 3 && state.fileType[path] == 2)
							_vsr[path] += rl7RowLength(_vsr[path]);
						else if (icm == 5)
							_vsr[path] += kScreenWidth;
					}
				}

				_rowCount++;
			}
		}
	}

	for (i = 0; i < 256; i++)
		_latchedClut[i] = _clut[i];

	for (i = 0; i < 2; i++) {
		_latchedKey[i] = _keyColor[i];
		_latchedMask[i] = _maskColor[i];
		_latchedDyuvStart[i] = _dyuvStart[i];
		_latchedWeight[i] = _weight[i];
	}

	_latchedBackdrop = _backdrop;
	_latchedIcm = _icm;
	_latchedPlaneOrder = _planeOrder;

	_latchedCursor = _cursor;

	if (_interruptPending && _signalArmed) {
		_signalArmed = false;
		signal = _signalCode;
	}

	return signal;
}

int32 CdiCompositor::clampColor(int32 value) {
	if (value < 0)
		return 0;

	if (value > 255)
		return 255;

	return value;
}

int32 CdiCompositor::dyuvLimit(int32 value) {
	if (value < 0x100)
		return 0;

	if (value < 0x200)
		return value - 0x100;

	return 0xFF;
}

uint32 CdiCompositor::dyuvToRgb(byte y, byte u, byte v) {
	int32 base = (int32)y + 0x100;
	int32 red = dyuvLimit(base + ((351 * ((int32)v - 128)) >> 8));
	int32 green = dyuvLimit(base + (((-86 * ((int32)u - 128)) + (-179 * ((int32)v - 128))) >> 8));
	int32 blue = dyuvLimit(base + ((444 * ((int32)u - 128)) >> 8));

	return ((uint32)(red & 0xFE) << 16) | ((uint32)(green & 0xFE) << 8) | (uint32)(blue & 0xFE);
}

void CdiCompositor::decodePlane(int path, const RowState &row, uint32 *pixels, bool *transparent) {
	uint32 icm = path ? ((row.icm >> 8) & 0xF) : (row.icm & 0xF);
	uint32 tpCtrl = (row.tcr >> (path ? 8 : 0)) & 0xF;
	uint32 tpType = tpCtrl & 7;
	bool parity = !(tpCtrl & 8);
	bool always = (tpType == 0 && parity);
	bool useKey = (tpType == 1);
	uint32 maskBits = ~_latchedMask[path] & 0x00FCFCFC;
	uint32 match = _latchedKey[path] & maskBits;
	uint32 vsr = row.vsr[path];
	uint32 clutBase = path ? 0x80 : 0;
	const byte *data = nullptr;
	uint32 available = 0;
	uint32 position;
	uint32 length;
	uint32 start;
	uint32 color;
	byte value;
	byte luma;
	byte lumaFirst;
	byte u;
	byte v;
	byte uNext;
	byte vNext;
	byte uHalf;
	byte vHalf;
	byte first;
	byte second;
	int32 end;
	int32 x;

	if (icm != 0 && vsr != 0) {
		if ((icm == 3 && row.fileType[path] < 2) || icm == 5) {
			data = hostPointer(vsr, kScreenWidth);

			if (data == nullptr)
				warnUnregisteredAddress(vsr);
		} else if (icm == 3 && row.fileType[path] == 2) {
			data = hostSpan(vsr, &available);

			if (data == nullptr)
				warnUnregisteredAddress(vsr);
		}

		if (data == nullptr) {
			for (x = 0; x < kScreenWidth; x++) {
				pixels[x] = kTransparentBlack;
				transparent[x] = true;
			}

			return;
		}
	}

	if (data == nullptr) {
		for (x = 0; x < kScreenWidth; x++) {
			pixels[x] = kTransparentBlack;
			transparent[x] = (tpCtrl == 0);
		}

		return;
	}

	if (icm == 5) {
		start = _latchedDyuvStart[path];
		luma = (byte)(start >> 16);
		u = (byte)(start >> 8);
		v = (byte)start;

		first = data[0];
		second = data[1];
		position = 2;

		u = (byte)(u + kDyuvDeltas[first >> 4]);
		v = (byte)(v + kDyuvDeltas[second >> 4]);

		for (x = 0; x < kScreenWidth / 2; x++) {
			lumaFirst = (byte)(luma + kDyuvDeltas[first & 15]);
			luma = (byte)(lumaFirst + kDyuvDeltas[second & 15]);

			uNext = u;
			vNext = v;

			if (x + 1 < kScreenWidth / 2) {
				first = data[position++];
				second = data[position++];
				uNext = (byte)(uNext + kDyuvDeltas[first >> 4]);
				vNext = (byte)(vNext + kDyuvDeltas[second >> 4]);
			}

			uHalf = (byte)((u + uNext) >> 1);
			vHalf = (byte)((v + vNext) >> 1);

			pixels[x * 2] = dyuvToRgb(lumaFirst, u, v);
			pixels[x * 2 + 1] = dyuvToRgb(luma, uHalf, vHalf);
			transparent[x * 2] = always;
			transparent[x * 2 + 1] = always;

			u = uNext;
			v = vNext;
		}

		return;
	}

	if (row.fileType[path] == 2) {
		position = 0;
		x = 0;

		while (x < kScreenWidth) {
			if (position >= available)
				break;

			value = data[position++];
			length = 1;

			if (value & 0x80) {
				if (position >= available)
					break;

				length = data[position++];
			}

			if (length == 0)
				length = kScreenWidth - x;

			color = _latchedClut[clutBase | (value & 0x7F)];
			end = MIN<int32>(kScreenWidth, x + (int32)length);

			for (; x < end; x++) {
				pixels[x] = color;
				transparent[x] = always || (useKey && (((maskBits & color) == match) == parity));
			}
		}

		for (; x < kScreenWidth; x++) {
			pixels[x] = kTransparentBlack;
			transparent[x] = true;
		}

		return;
	}

	for (x = 0; x < kScreenWidth; x++) {
		color = _latchedClut[clutBase | (data[x] & 0x7F)];
		pixels[x] = color;
		transparent[x] = always || (useKey && (((maskBits & color) == match) == parity));
	}
}

void CdiCompositor::runField() {
	uint32 planeA[kScreenWidth];
	uint32 planeB[kScreenWidth];
	bool transparentA[kScreenWidth];
	bool transparentB[kScreenWidth];
	bool orderAB = !(_latchedPlaneOrder & 1);
	bool external = (_latchedIcm & 0x00040000) != 0;
	uint32 backdrop = kDisplayColors[external ? 0 : (_latchedBackdrop & 0xF)];
	uint32 externalColor;
	int32 y;
	int32 x;

	for (y = 0; y < kScreenHeight; y++) {
		uint32 *out = (uint32 *)_frame.getBasePtr(0, y);

		if (y >= _rowCount) {
			for (x = 0; x < kScreenWidth; x++)
				out[x] = _format.RGBToColor((backdrop >> 16) & 0xFF, (backdrop >> 8) & 0xFF, backdrop & 0xFF);

			continue;
		}

		const RowState &row = _rows[y];
		bool mixDisable = (row.tcr & 0x00800000) != 0;

		decodePlane(0, row, planeA, transparentA);
		decodePlane(1, row, planeB, transparentB);

		for (x = 0; x < kScreenWidth; x++) {
			uint32 colorA;
			uint32 colorB;
			int32 weightedA;
			int32 weightedB;
			int32 mixed[3];
			int32 result[3];
			int32 shift;
			int32 component;

			if (transparentA[x] && transparentB[x]) {
				if (external && externalPixel(x, y, &externalColor))
					out[x] = externalColor;
				else
					out[x] = _format.RGBToColor((backdrop >> 16) & 0xFF, (backdrop >> 8) & 0xFF, backdrop & 0xFF);

				continue;
			}

			colorA = planeA[x];
			colorB = planeB[x];

			if (transparentA[x])
				colorA = kTransparentBlack;
			else if (orderAB && mixDisable)
				colorB = kTransparentBlack;

			if (transparentB[x])
				colorB = kTransparentBlack;
			else if (!orderAB && mixDisable)
				colorA = kTransparentBlack;

			for (component = 0; component < 3; component++) {
				shift = 16 - component * 8;
				weightedA = ((((int32)(colorA >> shift) & 0xFF) - 16) * (int32)_latchedWeight[0]) >> 6;
				weightedB = ((((int32)(colorB >> shift) & 0xFF) - 16) * (int32)_latchedWeight[1]) >> 6;
				mixed[component] = clampColor(weightedA + weightedB + 16);
				result[component] = clampColor(((mixed[component] - 16) * 298 + 128) >> 8);
			}

			out[x] = _format.RGBToColor(result[0], result[1], result[2]);
		}
	}

	drawCursor();
}

void CdiCompositor::drawCursor() {
	const CursorState &cursor = _latchedCursor;
	uint32 color;
	int32 left;
	int32 top;
	int32 row;
	int32 col;
	int32 x;
	int32 y;

	if (!cursor.enabled)
		return;

	color = kDisplayColors[cursor.color & 0xF];
	left = (cursor.x + cursor.orgX - cursor.hitX) >> 1;
	top = ((cursor.y + cursor.orgY - cursor.hitY) >> 1) - _topRows;

	for (row = 0; row < 16; row++) {
		y = top + row;
		if (y < 0 || y >= kScreenHeight)
			continue;

		for (col = 0; col < 16; col++) {
			x = left + col;
			if (x < 0 || x >= kScreenWidth)
				continue;

			if (cursor.pattern[row] & (0x8000 >> col))
				*(uint32 *)_frame.getBasePtr(x, y) = _format.RGBToColor((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
		}
	}
}

void CdiCompositor::present() {
	g_system->copyRectToScreen(_frame.getPixels(), _frame.pitch, 0, 0, kScreenWidth, kScreenHeight);
	g_system->updateScreen();
}

} // End of namespace Bolt
