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

#ifndef BOLT_CARNIVAL_CDI_STREAM_H
#define BOLT_CARNIVAL_CDI_STREAM_H

#include "common/file.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "bolt/bolt.h"

namespace Bolt {

class CdiCompositor;

class DsMpegSink {
public:
	virtual ~DsMpegSink() {}

	virtual bool ownsPcl(const DsPcl *pcl) const = 0;
	virtual bool wantsSectors() const = 0;
	virtual void playSector(const byte *payload, uint32 size) = 0;
	virtual void driveSector() = 0;
	virtual void endOfSectors() = 0;
};

class CdiStreamPlayer {
public:
	enum {
		kFirstPath = 8
	};

	CdiStreamPlayer(CdiCompositor *compositor, CdiAudio *audio, SignalHandler dispatch);
	~CdiStreamPlayer();

	static bool checkRtfFile(Common::File &file, int32 id, byte *fileNumber);

	int32 openPath(const Common::String &name);
	int32 closePath(int32 path);
	int32 seekPath(int32 path, int32 position, int32 whence);

	int32 ssPlay(int32 path, DsPcb *pcb);
	int32 ssSeek(int32 path, int32 position, DsStatBlock *block);
	int32 ssAbort(int32 path);

	void setMpegSink(DsMpegSink *sink) { _mpegSink = sink; }

	void advance(uint32 now);

private:
	enum {
		kMaxFiles = 16,
		kMaxPending = 8,
		kMaxSectorSignals = 4,
		kSectorsPerSecond = 75,
		kMaxCatchUpSectors = 20,
		kMpegAheadSectors = 112,
		kMpegAheadPerPump = 16,
		kErrPathFull = 200,
		kErrBadPath = 201,
		kErrBadParam = 203,
		kErrNotFound = 216,
		kErrDeviceBusy = 214,
		kErrRead = 0x6FE,
		kErrOverrun = 0x6FF,
		kVideoPayloadSize = 2324,
		kAudioPayloadSize = 2304,
		kDataPayloadSize = 2048
	};

	struct StreamFile {
		Common::File *file;
		uint32 sectors;
		uint32 position;
		byte fileNumber;

		StreamFile() {
			file = nullptr;
			sectors = 0;
			position = 0;
			fileNumber = 0;
		}
	};

	int32 findFile(int32 path) const;
	bool readSector(const StreamFile &stream, uint32 sector, byte *raw);
	void queuePending(int32 code);
	void deliverPending();
	void stopPlay();
	void failPlay(uint16 error, int32 *signals, int32 *count);
	bool transferSector(byte channel, byte submode, byte coding, const byte *payload, int32 *signals, int32 *count);
	void processSector(int32 *signals, int32 *count);
	bool mpegSectorSize(const byte *raw, uint32 *size) const;
	void feedMpegAhead();

	CdiCompositor *_compositor;
	CdiAudio *_audio;
	DsMpegSink *_mpegSink;
	SignalHandler _dispatch;

	StreamFile _files[kMaxFiles];

	DsPcb *_pcb;
	bool _active;
	int32 _activeSlot;
	uint32 _position;
	uint32 _playMs;
	uint32 _lastNow;
	int32 _sectorClock;
	uint32 _aheadScan;
	bool _aheadDone;

	int32 _pending[kMaxPending];
	int32 _pendingCount;
};

} // End of namespace Bolt

#endif // BOLT_CARNIVAL_CDI_STREAM_H
