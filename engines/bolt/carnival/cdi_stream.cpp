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
#include "common/system.h"
#include "common/textconsole.h"

#include "bolt/carnival/cdi_audio.h"
#include "bolt/carnival/cdi_display.h"
#include "bolt/carnival/cdi_stream.h"

namespace Bolt {

CdiStreamPlayer::CdiStreamPlayer(CdiCompositor *compositor, CdiAudio *audio, SignalHandler dispatch) {
	int32 i;

	_compositor = compositor;
	_audio = audio;
	_mpegSink = nullptr;
	_dispatch = dispatch;

	_pcb = nullptr;
	_active = false;
	_activeSlot = 0;
	_position = 0;
	_playMs = 0;
	_lastNow = 0;
	_sectorClock = 0;
	_aheadScan = 0;
	_aheadDone = false;

	for (i = 0; i < kMaxPending; i++)
		_pending[i] = 0;

	_pendingCount = 0;
}

CdiStreamPlayer::~CdiStreamPlayer() {
	int32 i;

	for (i = 0; i < kMaxFiles; i++)
		delete _files[i].file;
}

bool CdiStreamPlayer::checkRtfFile(Common::File &file, int32 id, byte *fileNumber) {
	byte sector[CDI_SECTOR_SIZE];

	if (file.size() % CDI_SECTOR_SIZE != 0)
		return false;

	if (!file.seek(0) || file.read(sector, sizeof(sector)) != sizeof(sector))
		return false;

	if (sector[0] != 0x00 || sector[11] != 0x00 || memcmp(sector + 1, "\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF", 10) != 0)
		return false;

	if (sector[15] != 2 || memcmp(sector + 16, sector + 20, 4) != 0 || sector[16] != 1 || sector[18] != 0x09)
		return false;

	if (memcmp(sector + CDI_SECTOR_HEADER_SIZE, "RTFH", 4) != 0)
		return false;

	if (id >= 0 && READ_BE_UINT16(sector + CDI_SECTOR_HEADER_SIZE + 4) != id)
		return false;

	if (fileNumber != nullptr)
		*fileNumber = sector[16];

	return true;
}

int32 CdiStreamPlayer::findFile(int32 path) const {
	int32 slot = path - kFirstPath;

	if (slot < 0 || slot >= kMaxFiles || _files[slot].file == nullptr)
		return -1;

	return slot;
}

int32 CdiStreamPlayer::openPath(const Common::String &name) {
	Common::File *file;
	byte fileNumber = 0;
	int32 slot;

	for (slot = 0; slot < kMaxFiles; slot++) {
		if (_files[slot].file == nullptr)
			break;
	}

	if (slot == kMaxFiles) {
		warning("CdiStreamPlayer::openPath(): Too many files are open");
		_compositor->setErrno(kErrPathFull);
		return -1;
	}

	file = new Common::File;

	if (!file->open(Common::Path(name))) {
		delete file;
		_compositor->setErrno(kErrNotFound);
		return -1;
	}

	if (!checkRtfFile(*file, -1, &fileNumber)) {
		warning("CdiStreamPlayer::openPath(): The file %s is not a raw CD-i stream file", name.c_str());
		delete file;
		_compositor->setErrno(kErrNotFound);
		return -1;
	}

	_files[slot].file = file;
	_files[slot].sectors = (uint32)(file->size() / CDI_SECTOR_SIZE);
	_files[slot].position = 0;
	_files[slot].fileNumber = fileNumber;

	return kFirstPath + slot;
}

int32 CdiStreamPlayer::closePath(int32 path) {
	int32 slot = findFile(path);

	if (slot < 0) {
		_compositor->setErrno(kErrBadPath);
		return -1;
	}

	if (_active && _activeSlot == slot)
		stopPlay();

	delete _files[slot].file;
	_files[slot] = StreamFile();

	return 0;
}

int32 CdiStreamPlayer::seekPath(int32 path, int32 position, int32 whence) {
	int32 slot = findFile(path);

	if (slot < 0) {
		_compositor->setErrno(kErrBadPath);
		return -1;
	}

	if (whence != 0) {
		_compositor->setErrno(kErrBadParam);
		return -1;
	}

	_files[slot].position = (uint32)position >> 11;
	return position;
}

int32 CdiStreamPlayer::ssPlay(int32 path, DsPcb *pcb) {
	int32 slot = findFile(path);

	if (slot < 0) {
		_compositor->setErrno(kErrBadPath);
		return -1;
	}

	if (_active) {
		_compositor->setErrno(kErrDeviceBusy);
		return -1;
	}

	_pcb = pcb;
	_activeSlot = slot;
	_position = _files[slot].position;
	_playMs = g_system->getMillis();
	_sectorClock = 0;
	_aheadScan = _position;
	_aheadDone = false;
	_active = true;

	if (pcb->audioMask != 0)
		_audio->resetDecoder();

	return 0;
}

int32 CdiStreamPlayer::ssSeek(int32 path, int32 position, DsStatBlock *block) {
	int32 slot = findFile(path);

	if (slot < 0) {
		_compositor->setErrno(kErrBadPath);
		return -1;
	}

	_files[slot].position = (uint32)position >> 11;
	block->status |= 1;

	if (block->signal != 0)
		queuePending(block->signal);

	return 0;
}

int32 CdiStreamPlayer::ssAbort(int32 path) {
	int32 slot = findFile(path);
	int32 code;

	if (slot < 0) {
		_compositor->setErrno(kErrBadPath);
		return -1;
	}

	if (_active && _activeSlot == slot) {
		code = _pcb->signal;
		_pcb->status |= 0x8100;
		_pcb->signal = 0x60A;
		stopPlay();
		_audio->stopDisc();

		if (code != 0)
			queuePending(code);
	}

	return 0;
}

bool CdiStreamPlayer::readSector(const StreamFile &stream, uint32 sector, byte *raw) {
	if (sector >= stream.sectors)
		return false;

	if (!stream.file->seek((int64)sector * CDI_SECTOR_SIZE))
		return false;

	return stream.file->read(raw, CDI_SECTOR_SIZE) == CDI_SECTOR_SIZE;
}

void CdiStreamPlayer::queuePending(int32 code) {
	if (_pendingCount >= kMaxPending) {
		warning("CdiStreamPlayer::queuePending(): The signal queue is full");
		return;
	}

	_pending[_pendingCount] = code;
	_pendingCount++;
}

void CdiStreamPlayer::deliverPending() {
	int32 code;
	int32 i;

	while (_pendingCount > 0) {
		code = _pending[0];

		for (i = 1; i < _pendingCount; i++)
			_pending[i - 1] = _pending[i];

		_pendingCount--;
		_dispatch(code);
	}
}

void CdiStreamPlayer::stopPlay() {
	_files[_activeSlot].position = _position;
	_active = false;
}

void CdiStreamPlayer::failPlay(uint16 error, int32 *signals, int32 *count) {
	if (_pcb->signal != 0) {
		signals[*count] = _pcb->signal;
		(*count)++;
	}

	_pcb->status |= 0x8100;
	_pcb->signal = error;
	stopPlay();
}

bool CdiStreamPlayer::transferSector(byte channel, byte submode, byte coding, const byte *payload, int32 *signals, int32 *count) {
	DsPcl **list;
	DsPcl *pcl;
	uint32 listSize;
	uint32 payloadSize;

	if (submode & 0x02) {
		list = _pcb->video;
		listSize = 32;
		payloadSize = kVideoPayloadSize;
	} else if (submode & 0x04) {
		if (channel <= 15 && ((_pcb->audioMask >> channel) & 1)) {
			_audio->playDiscSector(coding, payload);
			return true;
		}

		list = _pcb->audio;
		listSize = 16;
		payloadSize = kAudioPayloadSize;
	} else {
		list = _pcb->data;
		listSize = 32;
		payloadSize = kDataPayloadSize;
	}

	if (channel >= listSize || list == nullptr) {
		warning("CdiStreamPlayer::transferSector(): No channel list for channel %d", channel);
		return true;
	}

	pcl = list[channel];
	if (pcl == nullptr || pcl->buffer == nullptr)
		return true;

	if (_mpegSink != nullptr && _mpegSink->ownsPcl(pcl)) {
		if (_position - 1 >= _aheadScan) {
			_mpegSink->playSector(payload, payloadSize);
			_aheadScan = _position;
		}

		_mpegSink->driveSector();
		return true;
	}

	if (pcl->control & 1) {
		warning("CdiStreamPlayer::transferSector(): The buffer of channel %d is full", channel);
		failPlay(kErrOverrun, signals, count);
		return false;
	}

	memcpy(pcl->buffer + pcl->count, payload, payloadSize);
	pcl->count += payloadSize;
	pcl->submode = submode;
	pcl->coding = coding;

	if (pcl->count >= pcl->size * payloadSize) {
		pcl->control |= 1;
		list[channel] = pcl->next;

		if (pcl->signal != 0) {
			signals[*count] = pcl->signal;
			(*count)++;
		}
	}

	return true;
}

void CdiStreamPlayer::processSector(int32 *signals, int32 *count) {
	StreamFile &stream = _files[_activeSlot];
	byte raw[CDI_SECTOR_SIZE];
	byte channel;
	byte submode;
	byte coding;
	bool channelSelected;
	bool endOfFile;
	bool trigger;
	bool endOfRecord;
	bool typed;
	bool finished = false;

	*count = 0;

	if (!readSector(stream, _position, raw)) {
		warning("CdiStreamPlayer::processSector(): The sector %u cannot be read", _position);
		failPlay(kErrRead, signals, count);
		return;
	}

	_position++;

	if (raw[15] != 2 || memcmp(raw + 16, raw + 20, 4) != 0) {
		warning("CdiStreamPlayer::processSector(): The sector %u has an invalid subheader", _position - 1);
		return;
	}

	if (raw[16] != stream.fileNumber)
		return;

	channel = raw[17];
	submode = raw[18];
	coding = raw[19];

	endOfFile = (submode & 0x80) != 0;
	trigger = (submode & 0x10) != 0;
	endOfRecord = (submode & 1) != 0;
	typed = (submode & 0x0E) != 0;
	channelSelected = channel < 32 && ((_pcb->channelMask >> channel) & 1) != 0;

	if (!endOfFile && !trigger && !endOfRecord && !typed)
		return;

	if (endOfRecord && !channelSelected) {
		endOfRecord = false;
		submode &= 0xFE;
	}

	if (!endOfFile && !trigger && !endOfRecord && !channelSelected)
		return;

	_pcb->status = (uint16)((_pcb->status & 0xFF00) | submode);

	if (typed && channelSelected) {
		if (!transferSector(channel, submode, coding, raw + CDI_SECTOR_HEADER_SIZE, signals, count))
			return;
	}

	if (endOfRecord) {
		_pcb->records--;

		if (_pcb->records == 0)
			finished = true;
	}

	if (endOfFile)
		finished = true;

	if (finished) {
		_pcb->status |= 0x100;
		stopPlay();

		if (_mpegSink != nullptr)
			_mpegSink->endOfSectors();
	}

	if ((endOfRecord || trigger || endOfFile || finished) && _pcb->signal != 0) {
		signals[*count] = _pcb->signal;
		(*count)++;
	}
}

bool CdiStreamPlayer::mpegSectorSize(const byte *raw, uint32 *size) const {
	DsPcl **list;
	DsPcl *pcl;
	uint32 listSize;
	byte channel = raw[17];
	byte submode = raw[18];

	if (raw[15] != 2 || memcmp(raw + 16, raw + 20, 4) != 0 || raw[16] != _files[_activeSlot].fileNumber)
		return false;

	if ((submode & 0x0E) == 0 || channel >= 32 || ((_pcb->channelMask >> channel) & 1) == 0)
		return false;

	if (submode & 0x02) {
		list = _pcb->video;
		listSize = 32;
		*size = kVideoPayloadSize;
	} else if (submode & 0x04) {
		if (channel <= 15 && ((_pcb->audioMask >> channel) & 1))
			return false;

		list = _pcb->audio;
		listSize = 16;
		*size = kAudioPayloadSize;
	} else {
		return false;
	}

	if (list == nullptr || channel >= listSize)
		return false;

	pcl = list[channel];

	return pcl != nullptr && pcl->buffer != nullptr && _mpegSink->ownsPcl(pcl);
}

void CdiStreamPlayer::feedMpegAhead() {
	StreamFile &stream = _files[_activeSlot];
	byte raw[CDI_SECTOR_SIZE];
	uint32 size;
	uint32 limit;
	int32 count = 0;
	bool selected;

	if (_mpegSink == nullptr || !_active || _aheadDone || !_mpegSink->wantsSectors())
		return;

	if (_aheadScan < _position)
		_aheadScan = _position;

	limit = _position + kMpegAheadSectors;

	while (_aheadScan < limit && count < kMpegAheadPerPump) {
		if (!readSector(stream, _aheadScan, raw)) {
			_aheadDone = true;
			return;
		}

		_aheadScan++;
		count++;

		if (mpegSectorSize(raw, &size))
			_mpegSink->playSector(raw + CDI_SECTOR_HEADER_SIZE, size);

		if (raw[15] != 2 || raw[16] != stream.fileNumber)
			continue;

		selected = raw[17] < 32 && ((_pcb->channelMask >> raw[17]) & 1) != 0;

		if ((raw[18] & 0x80) != 0 || ((raw[18] & 1) != 0 && selected)) {
			_aheadDone = true;

			if ((raw[18] & 0x80) != 0 || _pcb->records <= 1)
				_mpegSink->endOfSectors();

			return;
		}
	}
}

void CdiStreamPlayer::advance(uint32 now) {
	int32 signals[kMaxSectorSignals];
	int32 count;
	int32 elapsedMs;
	int32 elapsed;
	int32 due;
	int32 j;

	if ((int32)(now - _lastNow) > 0)
		_lastNow = now;

	deliverPending();
	feedMpegAhead();

	while (_active) {
		elapsedMs = (int32)(_lastNow - _playMs);
		if (elapsedMs < 0)
			elapsedMs = 0;

		elapsed = (int32)(((int64)elapsedMs * kSectorsPerSecond) / 1000);
		due = elapsed - _sectorClock;

		if (due <= 0)
			break;

		if (due > kMaxCatchUpSectors)
			_sectorClock += due - kMaxCatchUpSectors;

		_sectorClock++;
		processSector(signals, &count);

		for (j = 0; j < count; j++)
			_dispatch(signals[j]);
	}
}

} // End of namespace Bolt
