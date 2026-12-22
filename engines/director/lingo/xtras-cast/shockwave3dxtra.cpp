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

#include "director/director.h"
#include "director/cast.h"
#include "director/castmember/xtra.h"
#include "director/lingo/lingo-the.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"

namespace Director {

namespace Shockwave3DXtra {

// The payload is '3DPR', its size, and the saved properties, all BE32:
//   0: version               4: imageEnabled          8: pausedAtStart
//  12: loop                 16: animationEnabled
//  20: startAnimation, a value: type (3: string), length, and the string
// followed by
//   0: rootLock              4: refLock               8: broadcastProps
//  12: eventsEnabled        16: clickMode            20: directToStage
//  24: regPoint, y first    32: defaultRect: top, left, bottom, right
bool parseXtraData(const Common::Array<byte> &data, Common::Rect &rect) {
	const uint32 kValueOffset = 8 + 20;
	if (data.size() < kValueOffset + 8 || READ_BE_UINT32(&data[0]) != MKTAG('3', 'D', 'P', 'R') ||
			READ_BE_UINT32(&data[kValueOffset]) != 3)
		return false;

	uint32 length = READ_BE_UINT32(&data[kValueOffset + 4]);
	if (length > data.size() || data.size() - length < kValueOffset + 8 + 48)
		return false;

	const byte *r = &data[kValueOffset + 8 + length + 32];
	int32 top = READ_BE_INT32(r);
	int32 left = READ_BE_INT32(r + 4);
	int32 bottom = READ_BE_INT32(r + 8);
	int32 right = READ_BE_INT32(r + 12);
	if (top < 0 || left < 0 || bottom <= top || right <= left || bottom > 0x4000 || right > 0x4000)
		return false;

	rect = Common::Rect(left, top, right, bottom);
	return true;
}

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new Shockwave3DXtraCastMember(cast, castId, *xtra);
}

} // End of namespace Shockwave3DXtra

Shockwave3DXtraCastMember::Shockwave3DXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source)
		: CastMember(cast, castId), _world(new W3DWorld()) {
	_type = kCastXtra;

	if (!Shockwave3DXtra::parseXtraData(source.getXtraData(), _initialRect))
		warning("Shockwave3DXtraCastMember: failed to parse %d-byte payload for cast member %d",
				source.getXtraData().size(), castId);
}

Shockwave3DXtraCastMember::Shockwave3DXtraCastMember(Cast *cast, uint16 castId, Shockwave3DXtraCastMember &source)
		: CastMember(cast, castId) {
	_type = kCastXtra;
	_initialRect = source._initialRect;
	_boundingRect = source._boundingRect;
	_world = Common::SharedPtr<W3DWorld>(new W3DWorld(*source._world));
	_state = source._state;
	_loaded = source._loaded;
	if (cast == source._cast)
		_children = source._children;
}

// '3DEM', the size of the rest, unk (2), and the size of the W3D file which follows
bool Shockwave3DXtraCastMember::loadWorld(const Common::Array<byte> &data) {
	const uint32 kHeaderSize = 16;
	if (data.size() < kHeaderSize || READ_BE_UINT32(&data[0]) != MKTAG('3', 'D', 'E', 'M'))
		return false;

	uint32 size = READ_BE_UINT32(&data[12]);
	if (size > data.size() - kHeaderSize)
		return false;

	// A member without a world is empty, but valid
	return size == 0 || _world->load(&data[kHeaderSize], size);
}

void Shockwave3DXtraCastMember::load() {
	if (_loaded)
		return;

	_state = Shockwave3DXtra::kStateLoaded;

	for (auto &it : _children) {
		if (it.tag != MKTAG('X', 'M', 'E', 'D'))
			continue;

		if (!_cast->getArchive()->hasResource(it.tag, it.index)) {
			warning("Shockwave3DXtraCastMember::load(): XMED %d not found", it.index);
			_state = Shockwave3DXtra::kStateError;
			break;
		}

		Common::SeekableReadStreamEndian *r = _cast->getArchive()->getResource(it.tag, it.index);
		Common::Array<byte> data(r->size());
		r->read(data.data(), r->size());
		delete r;

		if (!loadWorld(data)) {
			warning("Shockwave3DXtraCastMember::load(): XMED %d not decoded", it.index);
			_state = Shockwave3DXtra::kStateError;
		}
		break;
	}

	_world->addDefaults();

	debugC(3, kDebugLoading, "Shockwave3DXtraCastMember::load(): member %d: %s", _castId, formatInfo().c_str());

	_loaded = true;
}

bool Shockwave3DXtraCastMember::hasProp(const Common::String &propName) {
	return propName.equalsIgnoreCase("state") || CastMember::hasProp(propName);
}

Datum Shockwave3DXtraCastMember::getProp(const Common::String &propName) {
	if (propName.equalsIgnoreCase("state")) {
		load();
		return Datum((int)_state);
	}

	return CastMember::getProp(propName);
}

Datum Shockwave3DXtraCastMember::getField(int field) {
	if (field == kTheCastType || field == kTheType) {
		Datum d(Common::String("shockwave3d"));
		d.type = SYMBOL;
		return d;
	}

	return CastMember::getField(field);
}

Common::String Shockwave3DXtraCastMember::formatInfo() {
	return Common::String::format(
		"shockwave3d Xtra: initialRect: %dx%d, state: %d, nodes: %d, models: %d, shaders: %d, textures: %d, lights: %d, motions: %d",
		_initialRect.width(), _initialRect.height(), _state, _world->_nodes.size(), _world->_modelResources.size(),
		_world->_shaders.size(), _world->_textures.size(), _world->_lights.size(), _world->_motions.size());
}

} // End of namespace Director
