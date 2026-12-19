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

#include "common/array.h"
#include "common/debug.h"
#include "common/endian.h"
#include "common/ptr.h"
#include "common/savefile.h"
#include "common/str.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/ngi32vrt.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {
namespace DT {

namespace {

// The cases file holds pictures, contexts, fade tables and the surface the original left;
// every case is drawn here and compared.
const uint32 kMagic = MKTAG('N', 'B', 'G', 'X');

enum Kind {
	kRotate = 1,
	kShaded = 2,
	kShadow = 3,
	kPlain = 4
};

class Reader {
public:
	Reader(const Common::Array<byte> &data) : _data(data) {}

	bool ok() const { return !_failed; }
	uint32 u32() {
		if (_pos + 4 > _data.size()) {
			_failed = true;

			return 0;
		}

		const uint32 value = READ_LE_UINT32(&_data[_pos]);

		_pos += 4;

		return value;
	}

	int32 s32() { return static_cast<int32>(u32()); }

	float f32() {
		union {
			uint32 _bits;
			float _value;
		} convert;

		convert._bits = u32();

		return convert._value;
	}

	const byte *bytes(uint count) {
		if (_pos + count > _data.size()) {
			_failed = true;

			return nullptr;
		}

		const byte *at = &_data[_pos];

		_pos += count;

		return at;
	}

private:
	const Common::Array<byte> &_data;
	uint _pos = 0;
	bool _failed = false;
};

bool readFile(const Common::String &name, Common::Array<byte> &data) {
	Common::ScopedPtr<Common::InSaveFile> file(g_system->getSavefileManager()->openRawFile(name));

	if (!file)
		return false;

	data.resize(file->size());

	return file->read(data.data(), data.size()) == data.size();
}

struct Totals {
	uint _cases = 0;
	uint _pixels = 0;
	uint _different = 0;
	uint _casesDifferent = 0;
	uint _drawnWrong = 0;
	int _maxDifference = 0;
};

void runCases(const Common::String &label) {
	Common::Array<byte> file;

	if (!readFile(label + "_cases.bin", file)) {
		debug("DT %s FAILED: no cases file in the save path", label.c_str());

		return;
	}

	Reader in(file);

	const uint32 magic = in.u32();

	if (magic != kMagic) {
		debug("DT %s FAILED: not a cases file (%08x, %u bytes)", label.c_str(), magic, file.size());

		return;
	}

	const uint fadeCount = in.u32();
	Common::Array<FadeTable> fades(fadeCount);

	for (uint i = 0; i < fadeCount; i++) {
		const uint size = in.u32();
		const byte *data = in.bytes(size);

		if (!data || !fades[i].load(data, size)) {
			debug("DT %s FAILED: the fade table %u", label.c_str(), i);

			return;
		}
	}

	const uint count = in.u32();
	Totals totals;

	for (uint caseIndex = 0; caseIndex < count && in.ok(); caseIndex++) {
		const char *name = reinterpret_cast<const char *>(in.bytes(40));
		const int kind = in.s32();
		const int areaX = in.s32();
		const int areaY = in.s32();
		const int width = in.s32();
		const int height = in.s32();
		const uint32 contextFlags = in.u32();
		const int hasClip = in.s32();
		int clip[4];

		for (int i = 0; i < 4; i++)
			clip[i] = in.s32();

		const int fadeIndex = in.s32();
		const float ratio = in.f32();
		const uint32 seed = in.u32();
		Dib16 dib;

		dib._x = in.s32();
		dib._y = in.s32();
		dib._width = in.s32();
		dib._height = in.s32();
		dib._type = in.u32();
		dib._flags = in.u32();
		dib._size = in.u32();
		dib._data = dib._size ? in.bytes(dib._size) : nullptr;

		const int angle = in.s32();
		const int argX = in.s32();
		const int argY = in.s32();
		const int scrollX = in.s32();
		const int scrollY = in.s32();
		const int viewLeft = in.s32();
		const int viewTop = in.s32();
		const uint32 expectedDrawn = in.u32();
		const byte *expected = in.bytes(width * height);

		if (!in.ok() || !expected) {
			debug("DT %s FAILED: the file ends in case %u", label.c_str(), caseIndex);

			return;
		}

		Vrt vrt(areaX, areaY, width, height, contextFlags);
		Graphics::ManagedSurface &surface = vrt.surface();

		for (int y = 0; y < height; y++) {
			byte *row = static_cast<byte *>(surface.getBasePtr(0, y));

			for (int x = 0; x < width; x++)
				row[x] = static_cast<byte>((y * width + x) * 5 + 3 + seed * 7);
		}

		if (fadeIndex >= 0 && static_cast<uint>(fadeIndex) < fadeCount) {
			vrt.setFadeTable(&fades[fadeIndex]);
			vrt.setFadeRatio(ratio);
		}

		if (hasClip)
			vrt.setClipRect(clip[0], clip[1], clip[2], clip[3]);

		switch (kind) {
		case kRotate:
			dib._x = scrollX + argX - viewLeft;
			dib._y = scrollY + argY - viewTop;
			Newbarmalei::putRotated(vrt, dib, angle);
			break;
		case kShaded:
			vrt.putShadedDib(dib);
			break;
		case kShadow:
			vrt.putDibWithShadow(dib);
			break;
		default:
			vrt.putDib(dib);
			break;
		}

		uint different = 0;
		int maxDifference = 0;
		int firstX = -1;
		int firstY = -1;
		int firstExpected = 0;
		int firstGot = 0;

		for (int y = 0; y < height; y++) {
			const byte *row = static_cast<const byte *>(surface.getBasePtr(0, y));

			for (int x = 0; x < width; x++) {
				const int want = expected[y * width + x];

				if (row[x] == want)
					continue;

				if (!different) {
					firstX = x;
					firstY = y;
					firstExpected = want;
					firstGot = row[x];
				}

				different++;
				maxDifference = MAX(maxDifference, ABS(static_cast<int>(row[x]) - want));
			}
		}

		const uint32 drawn = static_cast<uint32>(vrt.drawCount()) - 0x80000000u;

		totals._cases++;
		totals._pixels += width * height;
		totals._different += different;
		totals._maxDifference = MAX(totals._maxDifference, maxDifference);

		if (different)
			totals._casesDifferent++;

		if (drawn != expectedDrawn)
			totals._drawnWrong++;

		debug("DT %s case %s pixels %d different %u max %d drawn %u/%u first %d,%d want %d got %d", label.c_str(), name, width * height, different,
			maxDifference, expectedDrawn, drawn, firstX, firstY, firstExpected, firstGot);
	}

	debug("DT %s total cases %u pixels %u different %u in %u cases max %d drawn wrong %u", label.c_str(), totals._cases, totals._pixels, totals._different,
		totals._casesDifferent, totals._maxDifference, totals._drawnWrong);
}

} // End of anonymous namespace

bool selfTestNbVrt(const Common::String &tool) {
	if (tool != "nbrotate" && tool != "nbshade")
		return false;

	runCases(tool);

	return true;
}

} // namespace DT
} // namespace NGI
