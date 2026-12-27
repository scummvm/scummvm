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

#ifndef DIRECTOR_ACCELERATOR_H
#define DIRECTOR_ACCELERATOR_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/path.h"

#include "director/castmember/bitmap.h"

namespace Director {

class Archive;

// A movie compiled by the accelerator: only pictures, stored as the differences from one to the next
class Accelerator {
public:
	static bool isAccelerator(const Common::Path &path);

	bool load(Archive *archive, Common::SeekableReadStream &stream);
	void setTempo(int tempo);	// for all frames
	uint getFrameCount() const { return _frames.size(); }
	CastMemberID getPalette(uint frame) const;
	// The surface is valid until the next call
	const Graphics::Surface *getFrame(uint frame);

	// The scripts which tell how to play it, as a score with a picture in each frame
	Common::SeekableReadStreamEndian *getScore() const;

	~Accelerator() { _surface.free(); }

	int _width = 0;
	int _height = 0;
	Common::Point _position;	// On the stage
	bool _isBlack = false;		// before the first picture

private:
	struct FrameInfo {
		uint32 offset;
		uint32 size;
		uint32 unpackedSize;
		uint16 sound[2];		// menu and number in it
	};
	struct Transition {
		byte type;
		byte time;
		byte chunkSize;
		int16 palette;
	};
	struct Script {
		int repeats;
		Common::HashMap<uint, int> tempos;	// by frame
	};

	void loadScripts(Archive *archive);
	void loadTransitions(Archive *archive);
	void loadPalettes(Archive *archive);
	void decodeFrame(const FrameInfo &frame);

	Common::Array<byte> _data;
	Common::Array<FrameInfo> _frames;
	Common::Array<Script> _scripts;
	Common::HashMap<uint, Transition> _transitions;	// by frame

	Graphics::Surface _surface;
	uint _current = 0;			// The frame in the surface, 0: none
	int _depth = 0;
	int _tempo = 0;				// 0 waits for a click, seconds if it is negative
	bool _isLooped = false;		// The last frame leads back to the first one
	bool _isPacked = false;
};

// Options of the Lingo command playAccel
struct AcceleratorOptions {
	int repeats = 1;
	int tempo = 0;				// 0 keeps the one of the file
	bool isEndless = false;
	bool stopsOnClick = false;	// or key
	bool dropsEvents = false;	// They are not for the movie which plays it
	bool hasSound = true;
	bool updatesStage = true;
	bool hasRect = false;		// Stops when the mouse is outside
	Common::Rect rect;
};

class AcceleratorCastMember : public BitmapCastMember {
public:
	AcceleratorCastMember(Cast *cast, uint16 castId, Accelerator *accelerator);

	void load() override;

private:
	Accelerator *_accelerator;
};

} // End of namespace Director

#endif
