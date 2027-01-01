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
 */

#include "graphics/macgui/macwindowmanager.h"
#include "image/image_decoder.h"

#include "graphics/wincursor.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/cursor.h"
#include "director/movie.h"
#include "director/castmember/bitmap.h"
#include "director/picture.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/xtras-cast/cursorxtra.h"

namespace Director {

Cursor::Cursor() {
	_keyColor = 0xff;

	_cursorResId = Datum(0);
	_cursorType = Graphics::kMacCursorArrow;

	_usePalette = false;
	_size = 16;
	_interval = -1;
	_frameTime = 0;
	_frame = 0;
}

CursorRef Cursor::getRef() {
	CursorRef res;
	res._cursorType = _cursorType;
	res._cursorResId = _cursorResId;
	return res;
}

bool Cursor::operator==(const Cursor &c) {
	return _cursorType == c._cursorType &&
		(LC::eqData(c._cursorResId, _cursorResId).asInt());
}

bool Cursor::operator==(const CursorRef &c) {
	return _cursorType == c._cursorType &&
			(LC::eqData(c._cursorResId, _cursorResId).asInt());
}

void Cursor::readFromCast(Datum cursorCasts) {
	if (cursorCasts.type != ARRAY || cursorCasts.u.farr->arr.size() < 1) {
		// D6+: a cast member of the Cursor Asset Xtra, e.g. `sprite.cursor = member "myCursor"`
		if (g_director->getVersion() >= 600 && cursorCasts.type != ARRAY) {
			CursorXtraCastMember *cursorXtra = dynamic_cast<CursorXtraCastMember *>(g_director->getCurrentMovie()->getCastMember(cursorCasts.asMemberID()));
			if (cursorXtra) {
				readFromXtra(cursorXtra);
				return;
			}
		}
		warning("Cursor::readFromCast: Needs array of at least 1");
		return;
	}
	if (_cursorResId.type == ARRAY && LC::eqData(_cursorResId, cursorCasts).asInt())
		return;

	CastMemberID cursorId = cursorCasts.u.farr->arr[0].asMemberID();
	CastMember *cursorCast = g_director->getCurrentMovie()->getCastMember(cursorId);

	if (!cursorCast || cursorCast->_type != kCastBitmap) {
		warning("Cursor::readFromCast: No bitmap cast for cursor");
		return;
	}

	CastMember *maskCast = nullptr;
	CastMemberID maskId;
	if (cursorCasts.u.farr->arr.size() > 1) {
		maskId = cursorCasts.u.farr->arr[1].asMemberID();
		maskCast = g_director->getCurrentMovie()->getCastMember(maskId);
		if (!maskCast || maskCast->_type != kCastBitmap) {
			warning("Cursor::readFromCast: Invalid bitmap mask for cursor, ignoring");
			maskCast = nullptr;
		}
	}

	debugC(2, kDebugImages, "Cursor::readFromCast: setting cursor: %s, mask: %s", cursorId.asString().c_str(), maskId.asString().c_str());

	_usePalette = false;
	_keyColor = 3;

	Datum cursorRes;
	if (g_director->getVersion() < 500) {
		cursorRes = Datum(cursorId.member);
	} else {
		cursorRes = Datum((cursorId.castLib << 16) + cursorId.member);
	}
	resetCursor(Graphics::kMacCursorCustom, true, cursorRes);

	Graphics::Surface *cursorSurface = &((BitmapCastMember *)cursorCast)->_picture->_surface;
	Graphics::Surface *maskSurface = nullptr;
	if (maskCast) {
		maskSurface = &((BitmapCastMember *)maskCast)->_picture->_surface;
	}

	_surface = new byte[getWidth() * getHeight()];
	byte *dst = _surface;

	for (int y = 0; y < 16; y++) {
		const byte *cursor = nullptr, *mask = nullptr;

		if (y < cursorSurface->h &&
				(!maskSurface || y < maskSurface->h)) {
			cursor = (const byte *)cursorSurface->getBasePtr(0, y);
			if (maskSurface)
				mask = (const byte *)maskSurface->getBasePtr(0, y);
		}

		for (int x = 0; x < 16; x++) {
			if (x >= cursorSurface->w ||
					(!maskSurface || x >= maskSurface->w)) {
				cursor = mask = nullptr;
			}

			if (!cursor) {
				*dst = 3;
			} else {
				*dst = (!mask || *mask) ? (*cursor ? 0 : 1) : 3;
				cursor++;
				if (mask)
					mask++;
			}
			dst++;
		}
	}

	BitmapCastMember *bc = (BitmapCastMember *)(cursorCast);
	int offX = bc->_regX - bc->_initialRect.left;
	int offY = bc->_regY - bc->_initialRect.top;
	if ((offX < 0) || (offX >= 16) || (offY < 0) || (offY >= 16) ||
		(g_director->getVersion() < 500 && g_director->getPlatform() == Common::kPlatformWindows)) {
		// Hotspots that are outside the 16x16 crop will be recentered in the middle.
		// Pre-5 versions of Windows Director do not respect hotspots at all?
		offX = 8;
		offY = 8;
	}
	_cursorType = Graphics::kMacCursorCustom;
	_hotspotX = (uint16)offX;
	_hotspotY = (uint16)offY;
	// Returned value will be a list of two multiplexed cast member IDs
	_cursorResId = Datum();
	_cursorResId.type = ARRAY;
	_cursorResId.u.farr = new FArray();
	_cursorResId.u.farr->arr.push_back(Datum(cursorId.toMultiplex()));
	_cursorResId.u.farr->arr.push_back(Datum(maskId.toMultiplex()));

}

// Each bitmap is a frame
void Cursor::readFromXtra(CursorXtraCastMember *member) {
	// The cursors of the Mac always have the same size
	const int size = g_director->getPlatform() == Common::kPlatformWindows ? CLIP(member->_size, 1, 256) : 16;
	const byte keyColor = 255;

	Common::Array<Frame> frames;
	for (auto &it : member->getMembers()) {
		BitmapCastMember *bitmap = dynamic_cast<BitmapCastMember *>(g_director->getCurrentMovie()->getCastMember(it));
		Graphics::Surface *image = bitmap ? bitmap->getRGBImage() : nullptr;
		if (!image) {
			warning("Cursor::readFromXtra: No bitmap for the cursor");
			continue;
		}

		// Large pictures are made smaller, all are in the center
		int w = image->w, h = image->h;
		if (w > size || h > size) {
			w = image->w >= image->h ? size : MAX(size * image->w / image->h, 1);
			h = image->w >= image->h ? MAX(size * image->h / image->w, 1) : size;
		}

		const int left = (size - w) / 2, top = (size - h) / 2;

		Frame frame;
		frame.pixels.resize(size * size);
		memset(frame.palette, 0xff, sizeof(frame.palette));

		uint colors = 1;	// White
		for (int y = 0; y < size; y++) {
			for (int x = 0; x < size; x++) {
				byte rgb[3] = { 0xff, 0xff, 0xff }, a;
				if (x >= left && x < left + w && y >= top && y < top + h)
					image->format.colorToARGB(image->getPixel((x - left) * image->w / w, (y - top) * image->h / h), a, rgb[0], rgb[1], rgb[2]);

				uint color = 0;
				if (member->_autoMask && (rgb[0] & rgb[1] & rgb[2]) == 0xff) {
					color = keyColor;
				} else {
					while (color < colors && memcmp(&frame.palette[color * 3], rgb, 3))
						color++;
					if (color == colors && colors < keyColor)
						memcpy(&frame.palette[colors++ * 3], rgb, 3);
					color = MIN<uint>(color, keyColor - 1);
				}

				frame.pixels[y * size + x] = color;
			}
		}

		image->free();
		delete image;
		frames.push_back(frame);
	}

	if (frames.empty())
		return;

	Datum id;
	id.type = ARRAY;
	id.u.farr = new FArray();
	id.u.farr->arr.push_back(Datum(CastMemberID(member->getID(), member->getCast()->_castLibID).toMultiplex()));

	// An animation goes on if a script sets the same cursor again
	const bool isSame = _frames.size() == frames.size() && _interval == member->_interval && LC::eqData(_cursorResId, id).asInt();
	const uint32 frameTime = _frameTime;

	resetCursor(Graphics::kMacCursorCustom, true, id);
	_usePalette = true;
	_keyColor = keyColor;
	_hotspotX = member->_hotspot.x;
	_hotspotY = member->_hotspot.y;
	_size = size;
	_surface = new byte[size * size];
	_frames = frames;
	_interval = member->_interval;

	showFrame(isSame ? _frame : 0);
	if (isSame)
		_frameTime = frameTime;
}

void Cursor::showFrame(uint frame) {
	_frame = frame;
	_frameTime = g_system->getMillis();
	memcpy(_surface, _frames[frame].pixels.data(), _frames[frame].pixels.size());
	memcpy(_palette, _frames[frame].palette, sizeof(_palette));
}

bool Cursor::animate() {
	if (_frames.size() < 2 || _interval < 0 || g_system->getMillis() - _frameTime < (uint32)_interval)
		return false;
	showFrame((_frame + 1) % _frames.size());
	return true;
}

// Of a library: with its own size and colors
void Cursor::readFromCursor(const Graphics::Cursor &source, const Datum &resourceId) {
	resetCursor(Graphics::kMacCursorCustom, true, resourceId);
	_size = MAX(source.getWidth(), source.getHeight());
	_usePalette = true;
	_keyColor = source.getKeyColor();
	_hotspotX = source.getHotspotX();
	_hotspotY = source.getHotspotY();
	_surface = new byte[_size * _size];
	memset(_surface, _keyColor, _size * _size);

	if (source.getMask()) {
		_mask.resize(_size * _size);
		Common::fill(_mask.begin(), _mask.end(), (byte)kCursorMaskTransparent);
	}

	for (int y = 0; y < source.getHeight(); y++) {
		memcpy(_surface + y * _size, source.getSurface() + y * source.getWidth(), source.getWidth());
		if (source.getMask())
			memcpy(&_mask[y * _size], source.getMask() + y * source.getWidth(), source.getWidth());
	}

	if (source.getPalette())
		memcpy(_palette + source.getPaletteStartIndex() * 3, source.getPalette(), MIN<uint>(source.getPaletteCount(), 256 - source.getPaletteStartIndex()) * 3);
}

void Cursor::readBuiltinType(Datum resourceId) {
	if (resourceId.type == _cursorResId.type && resourceId.equalTo(_cursorResId))
		return;

	if (resourceId.type != INT) {
		warning("readBuiltinType: failed to read cursor. It's not type int");
	}


	switch(resourceId.asInt()) {
	case -1:
	case 0:
		resetCursor(Graphics::kMacCursorArrow, true, resourceId);
		break;
	case 1:
		resetCursor(Graphics::kMacCursorBeam, true, resourceId);
		break;
	case 2:
		resetCursor(Graphics::kMacCursorCrossHair, true, resourceId);
		break;
	case 3:
		resetCursor(Graphics::kMacCursorCrossBar, true, resourceId);
		break;
	case 4:
		resetCursor(Graphics::kMacCursorWatch, true, resourceId);
		break;
	case 200:
		resetCursor(Graphics::kMacCursorOff, true, resourceId);
		break;
	default:
		warning("Cursor::readBuiltinType failed to read cursor %d", resourceId.asInt());
		break;
	}
}

void Cursor::readFromResource(Datum resourceId) {
	if (resourceId.type == _cursorResId.type && resourceId.equalTo(_cursorResId))
		return;

	if (resourceId.type != INT) {
		warning("Cursor:readFromResource is not of type INT");
		return;
	}
	switch(resourceId.asInt()) {
	case -1:
	case 0:
	case 1:
	case 2:
	case 3:
	case 4:
	case 200:
		readBuiltinType(resourceId);
		break;
	default:
		bool readSuccessful = false;

		Cast *cast = g_director->getCurrentMovie()->getCast();
		if (cast && cast->getArchive()) {
			readSuccessful = readFromArchive(cast->getArchive().get(), resourceId.asInt());
			if (readSuccessful)
				break;
		}

		for (auto &it : g_director->_allOpenResFiles) {
			readSuccessful = readFromArchive(g_director->_allSeenResFiles[it].get(), resourceId.asInt()) || readFromResFork(it, resourceId.asInt());
			if (readSuccessful)
				break;
		}

		// Cursors can be located in the main archive, which may not
		// be in _allOpenResFiles
		if (!readSuccessful && g_director->getPlatform() == Common::kPlatformMacintosh) {
			Archive *projector = g_director->getMainArchive().get();
			readSuccessful = readFromArchive(projector, resourceId.asInt()) || readFromResFork(projector->getPathName(), resourceId.asInt());
		}

		// TODO: figure out where to read custom cursor in windows platform
		// currently, let's just set arrow for default one.
		if (g_director->getPlatform() == Common::kPlatformWindows) {
			resetCursor(Graphics::kMacCursorArrow, true, resourceId);
			break;
		}

		// for win platform, try the cursor from exe
		if (!readSuccessful && g_director->getPlatform() == Common::kPlatformWindows) {
			// i'm not sure, in jman we have cursor id 2, 3, 4. and custom cursor id 128 129 130
			uint id = (resourceId.asInt() & 0x7f) + 2;
			for (uint i = 0; i < g_director->_winCursor.size(); i++) {
				for (uint j = 0; j < g_director->_winCursor[i]->cursors.size(); j++) {
					if (id == g_director->_winCursor[i]->cursors[j].id.getID()) {
						resetCursor(Graphics::kMacCursorCustom, false, Datum((int)id));
						readSuccessful = true;
					}
				}
			}
		}

		// fallback method. try to use builtin cursor by regarding resourceId as a single byte.
		if (!readSuccessful)
			readBuiltinType(resourceId.asInt() & 0x7f);
	}
}

// Since Director 4 the movie is in the data fork, the file can still have resources
bool Cursor::readFromResFork(const Common::Path &path, uint16 resourceId) {
	if (g_director->getVersion() < 400 || g_director->getPlatform() != Common::kPlatformMacintosh)
		return false;
	MacArchive resFork;
	return resFork.openFile(path) && readFromArchive(&resFork, resourceId);
}

bool Cursor::readFromArchive(Archive *archive, uint16 resourceId, uint32 type) {
	bool readSuccessful = false;
	Common::SeekableReadStreamEndian *cursorStream = nullptr;
	if (archive->hasResource(type, resourceId))
		cursorStream = archive->getResource(type, resourceId);

	if (cursorStream && readFromStream(*((Common::SeekableReadStream *)cursorStream), false, 0)) {
		_size = 16;
		_mask.clear();
		_frames.clear();

		_usePalette = true;
		_keyColor = 0xff;
		_cursorType = Graphics::kMacCursorCustom;
		_cursorResId = resourceId;
		readSuccessful = true;
	}
	delete cursorStream;
	return readSuccessful;
}

void Cursor::resetCursor(Graphics::MacCursorType type, bool shouldClear, Datum resId) {
	if (shouldClear)
		clear();

	_size = 16;
	_mask.clear();
	_frames.clear();
	_cursorType = type;
	if (_cursorType != Graphics::kMacCursorCustom)
		_usePalette = false;

	_cursorResId = resId;

	_hotspotX = 0;
	_hotspotY = 0;
}

CursorRef::CursorRef() {
	_cursorType = Graphics::kMacCursorArrow;
	_cursorResId = Datum(0);
}

bool CursorRef::operator==(const Cursor &c) {
	return _cursorType == c._cursorType &&
		(LC::eqData(c._cursorResId, _cursorResId).asInt());
}

bool CursorRef::operator==(const CursorRef &c) {
	return _cursorType == c._cursorType &&
		(LC::eqData(c._cursorResId, _cursorResId).asInt());
}

} // End of namespace Director
