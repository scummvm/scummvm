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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_IOS_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_IOS_H

#include "common/array.h"
#include "common/language.h"
#include "common/ustr.h"
#include "graphics/managed_surface.h"

namespace Common {
class FSDirectory;
class FSNode;
class Path;
}

namespace Audio {
class SeekableAudioStream;
}

namespace Hollywood {

class RunawayIOSCredits {
public:
	bool load(bool inMenu);
	void draw(Graphics::ManagedSurface &screen, uint32 elapsed);
	bool finished(uint32 elapsed) const;

private:
	enum { kWidth = 800, kHeight = 576, kStripHeight = 16, kStripCount = 622 };
	enum { kTick = 21, kDuration = (kHeight + kStripCount * kStripHeight) / 2 * kTick };
	bool loadStrip(uint index, int height, Graphics::ManagedSurface &image) const;

	Common::Array<byte> _strips;
	Graphics::ManagedSurface _background, _top, _bottom;
	struct Strip {
		int index = -1;
		Graphics::ManagedSurface image;
	};
	Strip _visible[kHeight / kStripHeight + 1];
};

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
