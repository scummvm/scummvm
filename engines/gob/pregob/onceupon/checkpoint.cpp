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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#include "common/md5.h"
#include "common/memstream.h"

#include "gob/pregob/onceupon/checkpoint.h"

namespace Gob {

namespace OnceUpon {

// The Intro ends at the section byte. Chapter and room entries add the
// committed profile and up to fourteen name bytes.
static const uint kIntroPayloadSize = 7;
static const uint kCheckpointPrefix = 25;
static const uint kCheckpointNameLimit = 14;

bool Checkpoint::isValid() const {
	if (intro())
		return true;
	const Progress &p = progress;
	if (!valid || p.section < 1 || p.section >= Progress::kSectionCount ||
		p.maximumSection < p.section || p.maximumSection >= Progress::kSectionCount ||
		p.difficulty < 0 || p.difficulty >= Progress::kDifficultyCount || p.house > 3 ||
		p.head > 3 || p.hair > 15 || p.jacket > 15 || p.trousers > 15 ||
		p.score < 0 || p.name.size() > kCheckpointNameLimit)
		return false;
	if (forest())
		return room < (p.section == 12 ? 12 : 6) &&
			energy > 0 && energy <= 180 && energy % 5 == 0;
	return (p.section & 1) && room == 0 && energy == 0;
}

Common::ErrorCode Checkpoint::write(Common::WriteStream &stream, byte title, uint32 platform,
		byte language, int16 maximumSection) const {
	const Progress &p = progress;
	byte payload[kCheckpointPrefix + kCheckpointNameLimit];
	Common::MemoryWriteStream bytes(payload, sizeof(payload));
	bytes.writeByte(title);
	bytes.writeUint32LE(platform);
	bytes.writeByte(language);
	bytes.writeByte(p.section);
	if (!intro()) {
		bytes.writeByte(p.difficulty);
		// Unlocks are durable; the score and room energy deliberately roll back.
		bytes.writeByte(MAX(p.maximumSection, maximumSection));
		bytes.writeSint32LE(p.score);
		bytes.writeUint32LE(randomSeed);
		bytes.writeByte(p.house);
		bytes.writeByte(p.head);
		bytes.writeByte(p.hair);
		bytes.writeByte(p.jacket);
		bytes.writeByte(p.trousers);
		bytes.writeByte(room);
		bytes.writeByte(energy / 5);
		bytes.writeByte(p.name.size());
		bytes.write(p.name.c_str(), p.name.size());
	}
	if (bytes.err())
		return Common::kWritingFailed;
	const uint32 size = bytes.pos();
	Common::MemoryReadStream input(payload, size);
	byte digest[16];
	if (!Common::computeStreamMD5(input, digest))
		return Common::kWritingFailed;
	stream.writeUint32BE(MKTAG('O', 'U', 'S', 'V'));
	stream.writeUint16LE(1);
	stream.writeUint32LE(size);
	stream.write(digest, sizeof(digest));
	stream.write(payload, size);
	return stream.err() ? Common::kWritingFailed : Common::kNoError;
}

Common::ErrorCode Checkpoint::read(Common::SeekableReadStream &stream, byte title, uint32 platform, byte language) {
	if (stream.readUint32BE() != MKTAG('O', 'U', 'S', 'V') || stream.readUint16LE() != 1)
		return Common::kReadingFailed;
	const uint32 size = stream.readUint32LE();
	byte expected[16], actual[16], payload[kCheckpointPrefix + kCheckpointNameLimit];
	if ((size != kIntroPayloadSize && size < kCheckpointPrefix) || size > sizeof(payload) ||
		stream.read(expected, sizeof(expected)) != sizeof(expected) ||
		stream.read(payload, size) != size || stream.err())
		return Common::kReadingFailed;
	Common::MemoryReadStream bytes(payload, size);
	if (!Common::computeStreamMD5(bytes, actual) || memcmp(expected, actual, sizeof(expected)) || !bytes.seek(0))
		return Common::kReadingFailed;
	const byte savedTitle = bytes.readByte();
	const uint32 savedPlatform = bytes.readUint32LE();
	const byte savedLanguage = bytes.readByte();
	if (savedTitle != title || savedPlatform != platform || savedLanguage != language)
		return Common::kReadingFailed;
	Checkpoint checkpoint;
	Progress &p = checkpoint.progress;
	p.section = bytes.readByte();
	if ((p.section == 0) != (size == kIntroPayloadSize))
		return Common::kReadingFailed;
	if (p.section != 0) {
		p.difficulty = bytes.readByte();
		p.maximumSection = bytes.readByte();
		p.score = bytes.readSint32LE();
		checkpoint.randomSeed = bytes.readUint32LE();
		p.house = bytes.readByte();
		p.head = bytes.readByte();
		p.hair = bytes.readByte();
		p.jacket = bytes.readByte();
		p.trousers = bytes.readByte();
		checkpoint.room = bytes.readByte();
		const uint energyUnits = bytes.readByte();
		if (energyUnits > 36)
			return Common::kReadingFailed;
		checkpoint.energy = energyUnits * 5;
		const uint length = bytes.readByte();
		if (length > kCheckpointNameLimit || length != bytes.size() - bytes.pos())
			return Common::kReadingFailed;
		char name[kCheckpointNameLimit];
		if (bytes.read(name, length) != length || memchr(name, 0, length))
			return Common::kReadingFailed;
		p.name = Common::String(name, length);
	}
	checkpoint.valid = true;
	if (!checkpoint.isValid() || bytes.pos() != bytes.size() || bytes.eos() || bytes.err())
		return Common::kReadingFailed;
	*this = checkpoint;
	return Common::kNoError;
}

} // End of namespace OnceUpon

} // End of namespace Gob
