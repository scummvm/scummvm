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

#ifndef DIRECTOR_CASTMEMBER_TRANSITION_H
#define DIRECTOR_CASTMEMBER_TRANSITION_H

#include "director/castmember/castmember.h"
#include "director/window.h"

namespace Director {

enum TransitionFlags {
	kTransitionEntireStage = 1 << 0,
	kTransitionBuiltIn = 1 << 1
};

class TransitionCastMember : public CastMember {
public:
	TransitionCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version);
	TransitionCastMember(Cast *cast, uint16 castId, TransitionCastMember &source);
	TransitionCastMember(Cast *cast, uint16 castId);

	/** A new member of a transition Xtra, or nullptr when there is none with this symbol. */
	static CastMember *createFromXtra(Cast *cast, uint16 castId, const Common::String &symbol);

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new TransitionCastMember(cast, castId, *this)); }

	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;

	Common::String formatInfo() override;

	void writeCastData(Common::SeekableWriteStream *writeStream) override;
	bool canWriteCastData() override;

	uint8 _transTime;
	TransitionType _transType;
	uint16 _durationMillis;
	uint8 _flags;
	uint8 _chunkSize;
	bool _area;
	TransitionXtra _xtra;
};

} // End of namespace Director

#endif
