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
#ifndef DIRECTOR_LINGO_XTRAS_CAST_SHOCKWAVE3DXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_SHOCKWAVE3DXTRA_H

#include "common/array.h"
#include "common/rect.h"

#include "director/w3d/w3d.h"
#include "director/castmember/castmember.h"

namespace Director {

class XtraCastMember;

namespace Shockwave3DXtra {

// The values of the "state" property
enum State {
	kStateError = -1,
	kStateUnloaded = 0,
	kStateLoaded = 4
};

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);
bool parseXtraData(const Common::Array<byte> &data, Common::Rect &rect);

} // End of namespace Shockwave3DXtra

// "Shockwave 3D" Asset Xtra cast member (D8.5+)
class Shockwave3DXtraCastMember : public CastMember {
public:
	Shockwave3DXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	Shockwave3DXtraCastMember(Cast *cast, uint16 castId, Shockwave3DXtraCastMember &source);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new Shockwave3DXtraCastMember(cast, castId, *this)); }

	void load() override;

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	Datum getField(int field) override;
	Symbol getMethod(const Common::String &methodName) override;
	bool hasSpriteProp(const Common::String &propName) override;
	Datum getSpriteProp(int spriteId, const Common::String &propName) override;

	Common::String formatInfo() override;

	// Shared with the Lingo objects which refer to its contents
	Common::SharedPtr<W3DWorld> _world;
	Shockwave3DXtra::State _state = Shockwave3DXtra::kStateUnloaded;

private:
	bool loadWorld(const Common::Array<byte> &data);
};

} // End of namespace Director

#endif
