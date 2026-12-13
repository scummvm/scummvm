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

#ifndef HOLLYWOOD_RUNAWAY_IOS_H
#define HOLLYWOOD_RUNAWAY_IOS_H

#include "common/array.h"
#include "common/language.h"
#include "common/ustr.h"

namespace Common {
class FSDirectory;
class FSNode;
class Path;
}

namespace Audio {
class SeekableAudioStream;
}

namespace Hollywood {

class RunawayIOSResources {
public:
	void initializePath(const Common::FSNode &root);
	bool setLanguage(Common::Language language);
	const Common::U32String &speechText(uint16 sample, const Common::U32String &fallback) const;
	bool readArtwork(const Common::Path &archive, uint chunk, Common::Array<byte> &data) const;
	Audio::SeekableAudioStream *openSound(const char *archive, uint16 cue, bool speech) const;

private:
	Common::FSDirectory *_resources = nullptr; // Owned by SearchMan.
	uint _artLanguage = 1;
	Common::Array<uint32> _speechFiles;
	Common::Array<Common::U32String> _subtitles;
};

} // End of namespace Hollywood

#endif
