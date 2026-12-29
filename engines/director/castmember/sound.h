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

#ifndef DIRECTOR_CASTMEMBER_SOUND_H
#define DIRECTOR_CASTMEMBER_SOUND_H

#include "director/sound.h"
#include "director/castmember/castmember.h"

namespace Director {

class SoundCastMember : public CastMember {
public:
	SoundCastMember(Cast *cast, uint16 castId);
	SoundCastMember(Cast *cast, uint16 castId, Common::SeekableReadStreamEndian &stream, uint16 version);
	SoundCastMember(Cast *cast, uint16 castId, SoundCastMember &source);
	~SoundCastMember();

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new SoundCastMember(cast, castId, *this)); }

	void load() override;
	void unload() override;
	Common::String formatInfo() override;

	bool hasField(int field) override;
	Datum getField(int field) override;
	void setField(int field, const Datum &value) override;

	void writeCastData(Common::SeekableWriteStream *writeStream) override;
	bool canWriteCastData() override;

	// The content of a sound file, for sounds which are neither in the movie nor in a file
	void setFileData(const Common::Array<byte> &data);

	// Damaged loop bounds can switch the loop off, the property does not show it
	bool isLooping() const { return _looping && !_playsOnce; }

	bool _looping;
	bool _playsOnce = false;
	bool _goesOn = false;	// Below Director 3: not cut off by an empty cell in the score
	AudioDecoder *_audio;

	Common::Array<CuePoint> _cuePoints;

private:
	void cleanLoop();

	Common::Array<byte> _fileData;
};

} // End of namespace Director

#endif
