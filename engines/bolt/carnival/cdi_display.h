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

#ifndef BOLT_CARNIVAL_CDI_DISPLAY_H
#define BOLT_CARNIVAL_CDI_DISPLAY_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "graphics/pixelformat.h"
#include "graphics/surface.h"

namespace Bolt {

#define CDI_DC_NOP                       0x10000000
#define CDI_DC_LOAD_DISPLAY_START        0x40000000
#define CDI_DC_INTERRUPT                 0x60000000
#define CDI_DC_DISPLAY_PARAMS_RUN_LENGTH 0x78000402
#define CDI_DC_CLUT_COLOR                0x80000000
#define CDI_DC_IMAGE_CODING_OFF          0xC0041010
#define CDI_DC_IMAGE_CODING_CLUT7        0xC0041313
#define CDI_DC_IMAGE_CODING_CLUT7_DYUV   0xC0041513
#define CDI_DC_TRANSPARENCY_CONTROL      0xC1000000
#define CDI_DC_CLUT_BANK                 0xC3000000
#define CDI_DC_BACKDROP                  0xD8000000
#define CDI_DC_IMAGE_CONTRIBUTION_A      0xDB000000
#define CDI_DC_IMAGE_CONTRIBUTION_B      0xDC000000

class CdiPointer;

class CdiCompositor {
public:
	enum {
		kVideoPath = 3,
		kPointerPath = 5,
		kScreenWidth = 384,
		kScreenHeight = 240
	};

	CdiCompositor(const Graphics::PixelFormat &format);
	~CdiCompositor();

	void setPointer(CdiPointer *pointer) { _pointer = pointer; }

	int32 getErrno() const { return _errno; }
	void setErrno(int32 value) { _errno = value; }

	int32 openPath(const Common::String &name);
	int32 closePath(int32 path);

	uint32 registerBuffer(byte *buffer, uint32 size);
	void unregisterBuffer(byte *buffer);
	uint32 busAddress(const byte *pointer) const;

	int32 dcCrfct(int32 path, int32 planeno, int32 fctlen, int32 res);
	int32 dcCrlct(int32 path, int32 planeno, int32 lctlen, int32 res);
	int32 dcIntl(int32 path, int32 mode);
	int32 dcSetcmp(int32 path, int32 mode);
	int32 dcFlnk(int32 path, int32 fct, int32 lct, int32 line);
	int32 dcLlnk(int32 path, int32 lct1, int32 line1, int32 lct2, int32 line2);
	int32 dcWrli(int32 path, int32 lct, int32 line, int32 insnum, uint32 instruct);
	int32 dcWrfi(int32 path, int32 fct, int32 number, uint32 instruct);
	int32 dcSsig(int32 path, int32 signal, int32 count);
	int32 dcExec(int32 path, int32 fctA, int32 fctB);
	int32 dcPwrlct(int32 path, int32 lct, int32 line, int32 col, int32 numlines, int32 numcols, const byte *buff);
	int32 dcWrfct(int32 path, int32 fct, int32 startins, int32 count, const byte *buff);

	int32 ptCoord(int32 path, uint32 *buttons, int32 *x, int32 *y);
	int32 ptPos(int32 path, int32 x, int32 y);
	int32 ptOrg(int32 path, int32 x, int32 y);

	int32 gcOrg(int32 path, int32 x, int32 y);
	int32 gcPos(int32 path, int32 x, int32 y);
	int32 gcShow(int32 path);
	int32 gcHide(int32 path);
	int32 gcCol(int32 path, uint32 color);
	int32 gcPtn(int32 path, int32 hitx, int32 hity, int32 width, int32 height, int32 res, const byte *pattern);
	int32 gcBlnk(int32 path, uint32 blnkconst);

	void setExternalVideo(const Graphics::Surface *picture, int32 displayX, int32 displayY, int32 windowX, int32 windowY, int32 windowWidth, int32 windowHeight);

	int32 latchField();
	void runField();
	void present();

private:
	enum {
		kErrBadPath = 201,
		kErrParam = 203,
		kLctColumns = 8,
		kVideoRowOffset = 1,
		kMaxDisplayRows = 640,
		kNop = 0x10000000,
		kBusLimit = 0x400000
	};

	struct FieldTable {
		bool used;
		Common::Array<uint32> words;
		int32 linkLct;
		int32 linkLine;

		FieldTable() {
			used = false;
			linkLct = 0;
			linkLine = 0;
		}
	};

	struct LineTable {
		bool used;
		int32 lines;
		Common::Array<uint32> words;

		LineTable() {
			used = false;
			lines = 0;
		}
	};

	struct BusBuffer {
		byte *host;
		uint32 size;
		uint32 base;

		BusBuffer() {
			host = nullptr;
			size = 0;
			base = 0;
		}
	};

	struct RowState {
		uint32 vsr[2];
		uint32 fileType[2];
		uint32 icm;
		uint32 tcr;

		RowState() {
			vsr[0] = 0;
			vsr[1] = 0;
			fileType[0] = 0;
			fileType[1] = 0;
			icm = 0;
			tcr = 0;
		}
	};

	struct CursorState {
		bool enabled;
		uint32 color;
		uint16 pattern[16];
		int32 hitX;
		int32 hitY;
		int32 x;
		int32 y;
		int32 orgX;
		int32 orgY;

		CursorState() {
			enabled = false;
			color = 0;
			memset(pattern, 0, sizeof(pattern));
			hitX = 0;
			hitY = 0;
			x = 0;
			y = 0;
			orgX = 0;
			orgY = 0;
		}
	};

	struct ExternalVideo {
		const Graphics::Surface *picture;
		int32 displayX;
		int32 displayY;
		int32 windowX;
		int32 windowY;
		int32 windowWidth;
		int32 windowHeight;

		ExternalVideo() {
			picture = nullptr;
			displayX = 0;
			displayY = 0;
			windowX = 0;
			windowY = 0;
			windowWidth = 0;
			windowHeight = 0;
		}
	};

	bool checkVideoPath(int32 path);
	bool checkPointerPath(int32 path);
	bool externalPixel(int32 x, int32 y, uint32 *pixel) const;
	FieldTable *getFct(int32 id);
	LineTable *getLct(int32 id);
	void warnUnregisteredAddress(uint32 address);

	void setRegister(int path, uint8 reg, uint32 value);
	void executeIca(int path, uint32 word);
	void executeFct(int path, FieldTable *fct);
	bool runDcaRow(int path);
	const byte *hostPointer(uint32 address, uint32 size) const;
	const byte *hostSpan(uint32 address, uint32 *size) const;
	uint32 rl7RowLength(uint32 address);

	void decodePlane(int path, const RowState &row, uint32 *pixels, bool *transparent);
	void drawCursor();
	static int32 clampColor(int32 value);
	static int32 dyuvLimit(int32 value);
	static uint32 dyuvToRgb(byte y, byte u, byte v);

	Graphics::PixelFormat _format;
	Graphics::Surface _frame;
	int32 _errno;

	bool _videoPathOpen;
	bool _pointerPathOpen;

	Common::Array<FieldTable> _fcts;
	Common::Array<LineTable> _lcts;
	Common::Array<BusBuffer> _busBuffers;

	int32 _execFct[2];
	bool _executing;

	int32 _signalCode;
	bool _signalArmed;
	bool _interruptPending;

	uint32 _icm;
	uint32 _tcr;
	uint32 _planeOrder;
	uint32 _clut[256];
	uint32 _clutBank[2];
	uint32 _keyColor[2];
	uint32 _maskColor[2];
	uint32 _dyuvStart[2];
	uint32 _backdrop;
	uint32 _weight[2];
	uint32 _displayParams[2];
	uint32 _vsr[2];
	int32 _dcpLct[2];
	int32 _dcpLine[2];

	RowState _rows[kScreenHeight];
	int32 _rowCount;
	int32 _topRows;

	bool _addressWarned;

	uint32 _latchedClut[256];
	uint32 _latchedKey[2];
	uint32 _latchedMask[2];
	uint32 _latchedBackdrop;
	uint32 _latchedIcm;
	uint32 _latchedPlaneOrder;
	uint32 _latchedDyuvStart[2];
	uint32 _latchedWeight[2];
	CursorState _latchedCursor;

	CursorState _cursor;

	ExternalVideo _external;

	CdiPointer *_pointer;
	int32 _pointerX;
	int32 _pointerY;
	int32 _pointerOrgX;
	int32 _pointerOrgY;
};

} // End of namespace Bolt

#endif // BOLT_CARNIVAL_CDI_DISPLAY_H
