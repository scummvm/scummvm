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
#include "common/textconsole.h"

#include "bolt/bolt.h"
#include "bolt/carnival/cdi_display.h"
#include "bolt/carnival/cdi_stream.h"

namespace Bolt {

int32 BoltEngine::dsInit(int16 videoCount, int16 audioCount, int16 dataCount) {
	int16 i;
	int16 slot;
	int16 nextSlot;

	_dsPcb.video = _dsVideoCil;
	_dsPcb.audio = _dsAudioCil;
	_dsPcb.data = _dsDataCil;

	_dsInitialized = 1;
	_dsDiscError = dsDefaultDiscErrorCb;

	if (dsPreinit(videoCount, audioCount, dataCount) == -1) {
		dsTerm();
		return -1;
	}

	if (videoCount < 0 || videoCount > 3) {
		dsTerm();
		return -1;
	}

	for (i = 0; i < videoCount; i++) {
		_dsVideoSignal[i] = dsAllocSignal(dsVideoSignalHandlerCb, i);
		if (_dsVideoSignal[i] == 0) {
			dsTerm();
			return -1;
		}
	}

	if (audioCount < 0 || audioCount > 3) {
		dsTerm();
		return -1;
	}

	for (i = 0; i < audioCount; i++) {
		_dsAudioSignal[i] = dsAllocSignal(dsAudioSignalHandlerCb, i);
		if (_dsAudioSignal[i] == 0) {
			dsTerm();
			return -1;
		}
	}

	if (dataCount < 0 || dataCount > 3) {
		dsTerm();
		return -1;
	}

	for (i = 0; i < dataCount; i++) {
		_dsDataSignal[i] = dsAllocSignal(dsDataSignalHandlerCb, i);
		if (_dsDataSignal[i] == 0) {
			dsTerm();
			return -1;
		}
	}

	_dsPcbSignal = dsAllocSignal(dsPcbSignalHandlerCb, 0);
	if (_dsPcbSignal == 0) {
		dsTerm();
		return -1;
	}

	_dsSeekSignal = dsAllocSignal(dsSeekSignalHandlerCb, 0);
	if (_dsSeekSignal == 0) {
		dsTerm();
		return -1;
	}

	_dsReadDataSignal = dsAllocSignal(dsReadDataSignalHandlerCb, 0);
	if (_dsReadDataSignal == 0) {
		dsTerm();
		return -1;
	}

	for (i = 0; i <= 3; i++) {
		_dsChannel[i].tag = kDsChannelTag;

		for (slot = 0; slot <= 2; slot++) {
			nextSlot = (int16)((slot + 1) % 3);
			_dsChannel[i].pcl[0][slot].next = &_dsChannel[i].pcl[0][nextSlot];
			_dsChannel[i].pcl[1][slot].next = &_dsChannel[i].pcl[1][nextSlot];
			_dsChannel[i].pcl[2][slot].next = &_dsChannel[i].pcl[2][nextSlot];
		}
	}

	if (dsFmvInit() == -1) {
		dsTerm();
		return -1;
	}

	_dsPcb.status = 0x100;

	if (dsPostinit(videoCount, audioCount, dataCount) == -1) {
		dsTerm();
		return -1;
	}

	return 0;
}

int32 BoltEngine::dsTerm() {
	int16 i;

	dsPreterm();
	dsFmvTerm();

	for (i = 0; i <= 3; i++) {
		if (_dsVideoSignal[i] != 0) {
			dsFreeSignal(_dsVideoSignal[i]);
			_dsVideoSignal[i] = 0;
		}

		if (_dsAudioSignal[i] != 0) {
			dsFreeSignal(_dsAudioSignal[i]);
			_dsAudioSignal[i] = 0;
		}

		if (_dsDataSignal[i] != 0) {
			dsFreeSignal(_dsDataSignal[i]);
			_dsDataSignal[i] = 0;
		}
	}

	if (_dsPcbSignal != 0) {
		dsFreeSignal(_dsPcbSignal);
		_dsPcbSignal = 0;
	}

	if (_dsSeekSignal != 0) {
		dsFreeSignal(_dsSeekSignal);
		_dsSeekSignal = 0;
	}

	if (_dsReadDataSignal != 0) {
		dsFreeSignal(_dsReadDataSignal);
		_dsReadDataSignal = 0;
	}

	_dsEorFunction = nullptr;
	_dsTriggerFunction = nullptr;
	_dsErrorFunction = nullptr;
	_dsAbortFunction = nullptr;
	_dsSeekFunction = nullptr;
	_dsFlags = 0;

	dsPostterm();
	_dsInitialized = 0;

	return 0;
}

void BoltEngine::dsVideoSignalHandler(int32 channelIndex) {
	DsChannel *channel;
	DsPcl *pcl;
	DsBuffer *buffer;
	DsBuffer *nextBuffer;

	if (channelIndex < 0 || channelIndex >= (int32)ARRAYSIZE(_dsChannel)) {
		warning("BoltEngine::dsVideoSignalHandler(): The channel index %d is out of range", channelIndex);
		return;
	}

	channel = &_dsChannel[channelIndex];
	if (channel->tag != kDsChannelTag)
		return;

	pcl = channel->curPcl[0];
	buffer = channel->curBuffer[0];

	if (pcl == nullptr || buffer == nullptr) {
		warning("BoltEngine::dsVideoSignalHandler(): The channel %d has no video buffer in progress", channelIndex);
		return;
	}

	buffer->status = pcl->control;
	buffer->coding = pcl->coding;

	nextBuffer = channel->nextBuffer[0];

	if (nextBuffer == nullptr) {
		pcl->buffer = nullptr;
	} else {
		pcl->control = 0;
		pcl->count = 0;
		pcl->buffer = nextBuffer->address;

		if (_dsFlags & 0x400) {
			if (nextBuffer->size != 0)
				pcl->size = (uint32)((int32)nextBuffer->size / CDI_SECTOR_PAYLOAD_SIZE);
			else
				pcl->size = (uint8)dsDecodeSize(&channel->decoder[0]);

			if (pcl->size == 0)
				pcl->buffer = nullptr;
		} else {
			pcl->size = (uint8)dsDecodeSize(&channel->decoder[0]);

			if (pcl->size == 0 || (int32)(pcl->size * CDI_SECTOR_PAYLOAD_SIZE) > (int32)nextBuffer->size)
				pcl->buffer = nullptr;
		}

		channel->nextBuffer[0] = nextBuffer->next;
	}

	dsCallback(0xFB020000, channel->curBuffer[0]->callback, channel->curBuffer[0]);

	channel->curPcl[0] = channel->curPcl[0]->next;
	channel->curBuffer[0] = channel->curBuffer[0]->next;
}

void BoltEngine::dsAudioSignalHandler(int32 channelIndex) {
	DsChannel *channel;
	DsPcl *pcl;
	DsBuffer *buffer;
	DsBuffer *nextBuffer;

	if (channelIndex < 0 || channelIndex >= (int32)ARRAYSIZE(_dsChannel)) {
		warning("BoltEngine::dsAudioSignalHandler(): The channel index %d is out of range", channelIndex);
		return;
	}

	channel = &_dsChannel[channelIndex];
	if (channel->tag != kDsChannelTag)
		return;

	pcl = channel->curPcl[1];
	buffer = channel->curBuffer[1];

	if (pcl == nullptr || buffer == nullptr) {
		warning("BoltEngine::dsAudioSignalHandler(): The channel %d has no audio buffer in progress", channelIndex);
		return;
	}

	buffer->status = pcl->control;
	buffer->coding = pcl->coding;

	nextBuffer = channel->nextBuffer[1];

	if (nextBuffer == nullptr) {
		pcl->buffer = nullptr;
	} else {
		pcl->control = 0;
		pcl->count = 0;
		pcl->buffer = nextBuffer->address;

		if (_dsFlags & 0x400) {
			if (nextBuffer->size != 0)
				pcl->size = (uint32)((int32)nextBuffer->size / 0x900);
			else
				pcl->size = (uint8)dsDecodeSize(&channel->decoder[1]);

			if (pcl->size == 0)
				pcl->buffer = nullptr;
		} else {
			pcl->size = (uint8)dsDecodeSize(&channel->decoder[1]);

			if (pcl->size == 0 || (int32)(pcl->size * 0x900) > (int32)nextBuffer->size)
				pcl->buffer = nullptr;
		}

		channel->nextBuffer[1] = nextBuffer->next;
	}

	dsCallback(0xFB040000, channel->curBuffer[1]->callback, channel->curBuffer[1]);

	channel->curPcl[1] = channel->curPcl[1]->next;
	channel->curBuffer[1] = channel->curBuffer[1]->next;
}

void BoltEngine::dsDataSignalHandler(int32 channelIndex) {
	DsChannel *channel;
	DsPcl *pcl;
	DsBuffer *buffer;
	DsBuffer *nextBuffer;

	if (channelIndex < 0 || channelIndex >= (int32)ARRAYSIZE(_dsChannel)) {
		warning("BoltEngine::dsDataSignalHandler(): The channel index %d is out of range", channelIndex);
		return;
	}

	channel = &_dsChannel[channelIndex];
	if (channel->tag != kDsChannelTag)
		return;

	pcl = channel->curPcl[2];
	buffer = channel->curBuffer[2];

	if (pcl == nullptr || buffer == nullptr) {
		warning("BoltEngine::dsDataSignalHandler(): The channel %d has no data buffer in progress", channelIndex);
		return;
	}

	buffer->status = pcl->control;
	buffer->coding = pcl->coding;

	nextBuffer = channel->nextBuffer[2];

	if (nextBuffer == nullptr) {
		pcl->buffer = nullptr;
	} else {
		pcl->control = 0;
		pcl->count = 0;
		pcl->buffer = nextBuffer->address;

		if (_dsFlags & 0x400) {
			if (nextBuffer->size != 0)
				pcl->size = nextBuffer->size >> 11;
			else
				pcl->size = (uint8)dsDecodeSize(&channel->decoder[2]);

			if (pcl->size == 0)
				pcl->buffer = nullptr;
		} else {
			pcl->size = (uint8)dsDecodeSize(&channel->decoder[2]);

			if (pcl->size == 0 || (int32)(pcl->size << 11) > (int32)nextBuffer->size)
				pcl->buffer = nullptr;
		}

		channel->nextBuffer[2] = nextBuffer->next;
	}

	dsCallback(0xFB080000, channel->curBuffer[2]->callback, channel->curBuffer[2]);

	channel->curPcl[2] = channel->curPcl[2]->next;
	channel->curBuffer[2] = channel->curBuffer[2]->next;
}

void BoltEngine::dsPcbSignalHandler(int32 arg) {
	uint16 status = _dsPcb.status;

	if (!(status & 1) && _dsPlayNRecords != _dsPcb.records)
		status |= 1;

	if ((int16)status >= 0 && _dsPcb.signal == kDsErrAbort)
		status |= 0x8000;

	if ((status & 0x100) && (int16)status >= 0 && _dsPcb.records != 0) {
		_dsPcb.signal = kDsErrAbort;
		status |= 0x8000;
	}

	if ((status & 0x8191) == 0)
		status |= 0x10;

	if (status & 0x10)
		dsCallback(0xFB200000, _dsTriggerFunction, status);

	if (status & 1) {
		_dsPlayNRecords--;

		if (_dsPlayNRecords == 0 || !(_dsFlags & 1)) {
			dsCallback(0xFB100000, _dsEorFunction, status);

			if (_dsPlayNRecords == 0)
				_dsPlayback = 0;
		}
	}

	if ((int16)status < 0) {
		if (_dsPcb.signal == kDsErrAbort) {
			dsCallback(0xFB800000, _dsAbortFunction, status);
		} else {
			_dsDiscError();
			dsCallback(0xFB800000, _dsErrorFunction, status);
		}

		_dsPlayback = 0;
	}

	if (_dsPlayback == 0 && _dsFmvPlayback != 0)
		dsFmvAbort();
}

void BoltEngine::dsSeekSignalHandler(int32 arg) {
	dsCallback(0xFB400000, _dsSeekFunction, &_dsStatBlk);
}

void BoltEngine::dsDefaultDiscError() {
}

int32 BoltEngine::dsOpen(DsFile *file, const Common::String &name, int32 id, byte *buffer, int16 sectors) {
	int16 path = (int16)osOpen(name, 1);
	int32 i;

	if (path == -1) {
		_dsDiscError();

		if (_compositor->getErrno() != kDsErrAbort)
			return -1;
	}

	if (dsReadDataRecord(path, 0, buffer, sectors) == -1) {
		if (path != -1)
			osClose(path);

		return -1;
	}

	for (i = 0; i < (int32)ARRAYSIZE(file->rtrm); i++)
		file->rtrm[i] = nullptr;

	file->tag = kDsFileTag;
	file->path = path;
	file->header = buffer;

	return file->path;
}

int32 BoltEngine::dsReadDataRecord(int16 path, int32 sector, byte *buffer, int16 sectors) {
	int32 i;

	_dsReadDataPcl.control = 0;
	_dsReadDataPcl.reserved1 = 0;
	_dsReadDataPcl.submode = 0;
	_dsReadDataPcl.coding = 0;
	_dsReadDataPcl.signal = 0;
	_dsReadDataPcl.next = nullptr;
	_dsReadDataPcl.buffer = buffer;
	_dsReadDataPcl.size = sectors;
	_dsReadDataPcl.errorInfo = nullptr;
	_dsReadDataPcl.reserved2 = 0;
	_dsReadDataPcl.count = 0;

	for (i = 0; i < (int32)ARRAYSIZE(_dsReadDataCil); i++)
		_dsReadDataCil[i] = nullptr;

	_dsReadDataCil[0] = &_dsReadDataPcl;

	_dsReadDataStatus = 0;
	_dsReadDataPcb.status = 0;
	_dsReadDataPcb.signal = (uint16)_dsReadDataSignal;
	_dsReadDataPcb.records = 1;
	_dsReadDataPcb.channelMask = 1;
	_dsReadDataPcb.audioMask = 0;
	_dsReadDataPcb.video = nullptr;
	_dsReadDataPcb.audio = nullptr;
	_dsReadDataPcb.data = _dsReadDataCil;

	osLseek(path, sector << 11, 0);

	if (_stream->ssPlay(path, &_dsReadDataPcb) == -1) {
		_dsDiscError();

		if (_compositor->getErrno() != kDsErrAbort)
			return -1;
	}

	while (dsReadDataStatus() == 0) {
		pumpSignals();

		if (shouldQuit())
			return -1;
	}

	if (_dsReadDataStatus < 0) {
		_dsDiscError();
		return -1;
	}

	return 0;
}

int32 BoltEngine::dsReadDataStatus() {
	return _dsReadDataStatus;
}

void BoltEngine::dsReadDataSignalHandler(int32 arg) {
	_dsReadDataStatus = (int16)_dsReadDataPcb.status;
}

int32 BoltEngine::dsLoadRtrMap(DsFile *file, int32 record, byte *buffer, int16 sectors) {
	if (dsReadRtrMap(file, record, buffer, sectors, 0) == -1)
		return -1;

	return 0;
}

int32 BoltEngine::dsPreloadRtrMap(DsFile *file, int32 record, byte *buffer, int16 sectors) {
	if (dsReadRtrMap(file, record, buffer, sectors, 1) == -1)
		return -1;

	return 0;
}

int32 BoltEngine::dsReadRtrMap(DsFile *file, int32 record, byte *buffer, int16 sectors, int16 preload) {
	int16 index = (int16)record;
	const byte *entry;
	int32 sector;

	if (index < 0 || index >= (int16)ARRAYSIZE(file->rtrm)) {
		warning("BoltEngine::dsReadRtrMap(): The record index %d is out of range", index);
		return -1;
	}

	entry = file->header + READ_BE_UINT32(file->header + 0xC) + 20 * index;

	if (preload != 0)
		sector = (int32)READ_BE_UINT32(entry + 8);
	else
		sector = (int32)READ_BE_UINT32(entry + 4);

	if (dsReadDataRecord(file->path, sector, buffer, sectors) == -1)
		return -1;

	file->rtrm[index] = buffer;
	return 0;
}

int32 BoltEngine::dsDumpRtrMap(DsFile *file, int32 record) {
	int16 index = (int16)record;

	if (index < 0 || index >= (int16)ARRAYSIZE(file->rtrm) || file->rtrm[index] == nullptr) {
		warning("BoltEngine::dsDumpRtrMap(): The record %d is not loaded", index);
		return 0;
	}

	WRITE_BE_UINT32(file->rtrm[index], 0);
	file->rtrm[index] = nullptr;

	return 0;
}

int32 BoltEngine::dsClose(DsFile *file) {
	if (osClose(file->path) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	file->tag = 0;
	return 0;
}

int32 BoltEngine::dsAudioDisable(uint32 labelId) {
	const byte *label = dsFindLabel(_dsFile, labelId);
	uint16 mask;

	if (label == nullptr)
		return -1;

	mask = (uint16)(1u << (READ_BE_UINT16(label + 4) & 0x1F));
	_dsPcb.audioMask &= (uint16)~mask;

	return 0;
}

int32 BoltEngine::dsBufferInit(DsBuffer *buffer, DsBuffer *next, byte *address, uint32 size, DsBufferFunc callback, uintptr argument) {
	buffer->tag = kDsBufferTag;
	buffer->next = next;
	buffer->address = address;
	buffer->size = size;
	buffer->callback = callback;
	buffer->argument = argument;
	buffer->status = 0;
	buffer->coding = 0;

	return 0;
}

int32 BoltEngine::dsBufferSetInit(DsBufferSet *set, DsBuffer *video, DsBuffer *audio, DsBuffer *data) {
	set->tag = kDsBufferSetTag;
	set->video = video;
	set->audio = audio;
	set->data = data;

	return 0;
}

int32 BoltEngine::dsBufferSize(DsFile *file, uint32 labelId, int16 kind, int16 count, DsDecoder *copyOut) {
	const byte *label = dsFindLabel(file, labelId);
	const byte *rtrm;
	DsDecoder decoder;
	uint32 index;
	int32 size = 0;
	int16 i;

	if (label == nullptr)
		return -1;

	index = (labelId >> 16) - READ_BE_UINT16(file->header + 4);
	if (index >= ARRAYSIZE(file->rtrm)) {
		warning("BoltEngine::dsBufferSize(): The record index %u is out of range", index);
		return -1;
	}

	rtrm = file->rtrm[index];

	if (dsDecodeInit(rtrm, label, &decoder, kind) == -1)
		return -1;

	for (i = count; i >= 0; i--)
		size = dsNextBufferSize(&decoder);

	if (copyOut != nullptr)
		*copyOut = decoder;

	return size;
}

int32 BoltEngine::dsNextBufferSize(DsDecoder *decoder) {
	uint8 items = (uint8)dsDecodeSize(decoder);

	switch (decoder->type) {
	case 1:
		return items * CDI_SECTOR_PAYLOAD_SIZE;
	case 2:
		return items * 0x900;
	case 3:
		return items << 11;
	default:
		return -1;
	}
}

int32 BoltEngine::dsPlay(DsBufferSet *sets, int32 recordCount) {
	DsChannel *channel;
	DsPcl *pcl;
	DsBuffer *buffer;
	int16 channelIndex;
	int16 slot;
	int16 nextSlot;
	int16 videoIndex = 0;
	int16 audioIndex = 0;
	int16 dataIndex = 0;
	int32 i;

	for (channelIndex = 0; channelIndex <= 3; channelIndex++) {
		_dsChannel[channelIndex].tag = kDsChannelTag;

		for (slot = 0; slot <= 2; slot++) {
			nextSlot = (int16)((slot + 1) % 3);
			_dsChannel[channelIndex].pcl[0][slot].next = &_dsChannel[channelIndex].pcl[0][nextSlot];
			_dsChannel[channelIndex].pcl[1][slot].next = &_dsChannel[channelIndex].pcl[1][nextSlot];
			_dsChannel[channelIndex].pcl[2][slot].next = &_dsChannel[channelIndex].pcl[2][nextSlot];
		}
	}

	_dsPcb.records = recordCount;
	_dsPlayNRecords = recordCount;

	for (i = 0; i < (int32)ARRAYSIZE(_dsVideoCil); i++)
		_dsVideoCil[i] = nullptr;

	for (i = 0; i < (int32)ARRAYSIZE(_dsAudioCil); i++)
		_dsAudioCil[i] = nullptr;

	for (i = 0; i < (int32)ARRAYSIZE(_dsDataCil); i++)
		_dsDataCil[i] = nullptr;

	_dsFmvChannelIndex = -1;

	for (channelIndex = 0; channelIndex < _dsPlayNChannels; channelIndex++, sets++) {
		channel = &_dsChannel[channelIndex];

		for (slot = 0; slot <= 2; slot++) {
			channel->pcl[2][slot].signal = 0;
			channel->pcl[1][slot].signal = 0;
			channel->pcl[0][slot].signal = 0;
			channel->pcl[2][slot].errorInfo = nullptr;
			channel->pcl[1][slot].errorInfo = nullptr;
			channel->pcl[0][slot].errorInfo = nullptr;
			channel->pcl[2][slot].control = 0;
			channel->pcl[1][slot].control = 0;
			channel->pcl[0][slot].control = 0;
			channel->pcl[2][slot].count = 0;
			channel->pcl[1][slot].count = 0;
			channel->pcl[0][slot].count = 0;
			channel->pcl[2][slot].buffer = nullptr;
			channel->pcl[1][slot].buffer = nullptr;
			channel->pcl[0][slot].buffer = nullptr;
		}

		if (channel->label[5] & 0x40) {
			if (_dsMpegVideoPath == -1 || _dsMpegAudioPath == -1)
				return -1;

			if (_dsFmvChannelIndex != -1)
				return -1;

			_dsFmvChannelIndex = channelIndex;
		}

		if (sets->video != nullptr) {
			buffer = sets->video;
			channel->curBuffer[0] = buffer;
			pcl = &channel->pcl[0][0];
			channel->curPcl[0] = pcl;

			for (slot = 0; slot <= 2 && buffer != nullptr; slot++) {
				if (buffer->tag != kDsBufferTag)
					return -1;

				if (channelIndex != _dsFmvChannelIndex) {
					pcl->signal = (uint16)_dsVideoSignal[videoIndex];
					if (pcl->signal == 0)
						return -1;
				}

				pcl->buffer = buffer->address;

				if (_dsFlags & 0x400) {
					if (buffer->size != 0)
						pcl->size = (uint32)((int32)buffer->size / CDI_SECTOR_PAYLOAD_SIZE);
					else
						pcl->size = (uint8)dsDecodeSize(&channel->decoder[0]);

					if (pcl->size == 0)
						pcl->buffer = nullptr;
				} else {
					pcl->size = (uint8)dsDecodeSize(&channel->decoder[0]);

					if (pcl->size == 0 || (int32)(pcl->size * CDI_SECTOR_PAYLOAD_SIZE) > (int32)buffer->size)
						pcl->buffer = nullptr;
				}

				pcl = pcl->next;
				buffer = buffer->next;
			}

			videoIndex++;
			channel->nextBuffer[0] = buffer;

			if (channel->curPcl[0]->buffer != nullptr)
				_dsVideoCil[channel->number] = channel->curPcl[0];
			else
				_dsVideoCil[channel->number] = nullptr;
		}

		if (sets->audio != nullptr) {
			buffer = sets->audio;
			channel->curBuffer[1] = buffer;
			pcl = &channel->pcl[1][0];
			channel->curPcl[1] = pcl;

			for (slot = 0; slot <= 2 && buffer != nullptr; slot++) {
				if (buffer->tag != kDsBufferTag)
					return -1;

				if (channelIndex != _dsFmvChannelIndex) {
					pcl->signal = (uint16)_dsAudioSignal[audioIndex];
					if (pcl->signal == 0)
						return -1;
				}

				pcl->buffer = buffer->address;

				if (_dsFlags & 0x400) {
					_dsPcb.audioMask &= (uint16)~(uint16)(1u << channel->number);

					if (buffer->size != 0)
						pcl->size = (uint32)((int32)buffer->size / 0x900);
					else
						pcl->size = (uint8)dsDecodeSize(&channel->decoder[1]);

					if (pcl->size == 0)
						pcl->buffer = nullptr;
				} else {
					pcl->size = (uint8)dsDecodeSize(&channel->decoder[1]);

					if (pcl->size == 0 || (int32)(pcl->size * 0x900) > (int32)buffer->size)
						pcl->buffer = nullptr;
				}

				pcl = pcl->next;
				buffer = buffer->next;
			}

			audioIndex++;
			channel->nextBuffer[1] = buffer;

			if (channel->number >= (int16)ARRAYSIZE(_dsAudioCil)) {
				warning("BoltEngine::dsPlay(): The channel number %d has no audio list entry", channel->number);
			} else if (channel->curPcl[1]->buffer != nullptr) {
				_dsAudioCil[channel->number] = channel->curPcl[1];
			} else {
				_dsAudioCil[channel->number] = nullptr;
			}
		}

		if (sets->data != nullptr) {
			buffer = sets->data;
			channel->curBuffer[2] = buffer;
			pcl = &channel->pcl[2][0];
			channel->curPcl[2] = pcl;

			for (slot = 0; slot <= 2 && buffer != nullptr; slot++) {
				if (buffer->tag != kDsBufferTag)
					return -1;

				if (channelIndex != _dsFmvChannelIndex) {
					pcl->signal = (uint16)_dsDataSignal[dataIndex];
					if (pcl->signal == 0)
						return -1;
				}

				pcl->buffer = buffer->address;

				if (_dsFlags & 0x400) {
					if (buffer->size != 0)
						pcl->size = buffer->size >> 11;
					else
						pcl->size = (uint8)dsDecodeSize(&channel->decoder[2]);

					if (pcl->size == 0)
						pcl->buffer = nullptr;
				} else {
					pcl->size = (uint8)dsDecodeSize(&channel->decoder[2]);

					if (pcl->size == 0 || (int32)(pcl->size << 11) > (int32)buffer->size)
						pcl->buffer = nullptr;
				}

				pcl = pcl->next;
				buffer = buffer->next;
			}

			dataIndex++;
			channel->nextBuffer[2] = buffer;

			if (channel->curPcl[2]->buffer != nullptr)
				_dsDataCil[channel->number] = channel->curPcl[2];
			else
				_dsDataCil[channel->number] = nullptr;
		}
	}

	_dsPcb.status = 0;
	_dsPcb.signal = (uint16)_dsPcbSignal;

	if (_dsFmvChannelIndex != -1) {
		if (dsFmvPlay() == -1) {
			_dsDiscError();

			if (_compositor->getErrno() != kDsErrAbort)
				return -1;
		}
	}

	if (_stream->ssPlay(_dsFile->path, &_dsPcb) == -1) {
		_dsDiscError();

		if (_compositor->getErrno() != kDsErrAbort)
			return -1;
	}

	_dsPlayback = 1;
	return 0;
}

int32 BoltEngine::dsAbort() {
	if (_stream->ssAbort(_dsFile->path) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	return 0;
}

int32 BoltEngine::dsSeek(DsFile *file, int16 labelCount, const uint32 *labelIds) {
	const byte *label;
	int32 minStart = 0;
	int32 start;
	int32 result;
	int16 i;

	if (labelCount > (int16)ARRAYSIZE(_dsChannel)) {
		warning("BoltEngine::dsSeek(): %d labels are more than the channels available", labelCount);
		return -1;
	}

	_dsPcb.signal = (uint16)_dsPcbSignal;
	_dsPcb.status = 0;
	_dsPcb.channelMask = 0;
	_dsPcb.audioMask = 0;

	for (i = 0; i < labelCount; i++) {
		label = dsFindLabel(file, labelIds[i]);
		if (label == nullptr)
			return -1;

		start = (int32)READ_BE_UINT32(label);
		if (minStart == 0 || minStart > start)
			minStart = start;

		_dsPcb.channelMask |= 1u << (READ_BE_UINT16(label + 4) & 0x1F);

		if (label[5] & 0x80)
			_dsPcb.audioMask |= (uint16)(1u << (READ_BE_UINT16(label + 4) & 0x1F));

		if (dsSetupChannel(file, labelIds[i], &_dsChannel[i]) == -1)
			return -1;
	}

	if (_dsFlags & 0x100)
		_dsPcb.channelMask |= 1;

	if (_dsSeekFunction != nullptr) {
		_dsStatBlk.status = 0;
		_dsStatBlk.signal = (uint16)_dsSeekSignal;
		result = _stream->ssSeek(file->path, minStart << 11, &_dsStatBlk);
	} else {
		result = osLseek(file->path, minStart << 11, 0);
	}

	if (result == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	_dsFile = file;
	_dsPlayNChannels = labelCount;

	return 0;
}

int32 BoltEngine::dsSetupChannel(DsFile *file, uint32 labelId, DsChannel *channel) {
	const byte *label = dsFindLabel(file, labelId);
	const byte *rtrm;
	uint32 index;

	if (label == nullptr)
		return -1;

	index = (labelId >> 16) - READ_BE_UINT16(file->header + 4);
	if (index >= ARRAYSIZE(file->rtrm)) {
		warning("BoltEngine::dsSetupChannel(): The record index %u is out of range", index);
		return -1;
	}

	rtrm = file->rtrm[index];

	channel->number = (int16)(READ_BE_UINT16(label + 4) & 0x1F);
	channel->label = label;

	if (dsDecodeInit(rtrm, label, &channel->decoder[0], 1) == -1)
		return -1;

	if (dsDecodeInit(rtrm, label, &channel->decoder[1], 2) == -1)
		return -1;

	if (dsDecodeInit(rtrm, label, &channel->decoder[2], 3) == -1)
		return -1;

	return 0;
}

int32 BoltEngine::dsDecodeInit(const byte *rtrm, const byte *label, DsDecoder *decoder, int16 type) {
	decoder->tag = kDsDecoderTag;
	decoder->type = (byte)type;
	decoder->mpeg = label[5] & 0x40;

	if (decoder->mpeg != 0) {
		decoder->itemsLeft = 0;
		return 0;
	}

	switch (decoder->type) {
	case 1:
		decoder->itemsLeft = READ_BE_UINT16(rtrm + 6);
		dsDecodeNext(rtrm + READ_BE_UINT32(rtrm + 0x10), (int16)READ_BE_UINT16(label + 6), decoder);
		break;
	case 2:
		decoder->itemsLeft = READ_BE_UINT16(rtrm + 8);
		dsDecodeNext(rtrm + READ_BE_UINT32(rtrm + 0x14), (int16)READ_BE_UINT16(label + 8), decoder);
		break;
	case 3:
		decoder->itemsLeft = READ_BE_UINT16(rtrm + 0xA);
		dsDecodeNext(rtrm + READ_BE_UINT32(rtrm + 0x18), (int16)READ_BE_UINT16(label + 0xA), decoder);
		break;
	default:
		break;
	}

	return 0;
}

int32 BoltEngine::dsDecodeSize(DsDecoder *decoder) {
	if (decoder->mpeg != 0)
		return 1;

	if (decoder->itemsLeft == 0)
		return 0;

	if (decoder->runLeft == 0) {
		if (decoder->mode == 0)
			dsDecodeNext(decoder->stream + 1, 0, decoder);
		else
			dsDecodeNext(decoder->stream, 0, decoder);
	}

	decoder->runLeft--;
	decoder->itemsLeft--;

	if (decoder->mode == 0)
		return *decoder->stream;

	return *decoder->stream++;
}

int32 BoltEngine::dsDecodeNext(const byte *list, int16 skip, DsDecoder *decoder) {
	const byte *next;
	int8 header;

	if (skip == -1) {
		decoder->itemsLeft = 0;
		return 0;
	}

	for (;;) {
		if (decoder->itemsLeft == 0 && skip > 0) {
			warning("BoltEngine::dsDecodeNext(): The label skips more items than the list holds");
			return 0;
		}

		header = (int8)*list;

		if (header < 0) {
			decoder->mode = 0;
			decoder->runLeft = (uint16)(1 - header);
			next = list + 2;
		} else {
			decoder->mode = 1;
			decoder->runLeft = (uint16)(header + 1);
			next = list + 1 + decoder->runLeft;
		}

		list++;
		decoder->stream = list;

		if (skip < (int16)decoder->runLeft) {
			decoder->itemsLeft -= skip;
			decoder->runLeft -= skip;

			if (decoder->mode == 1)
				decoder->stream += skip;

			return 0;
		}

		decoder->itemsLeft -= decoder->runLeft;
		skip -= (int16)decoder->runLeft;
		list = next;
	}
}

const byte *BoltEngine::dsFindLabel(DsFile *file, uint32 labelId) {
	int16 index = (int16)((labelId >> 16) - READ_BE_UINT16(file->header + 4));
	const byte *rtrm;

	if (index < 0 || index >= (int16)ARRAYSIZE(file->rtrm) || file->rtrm[index] == nullptr) {
		warning("BoltEngine::dsFindLabel(): The record %d of the label 0x%08X is not loaded", index, labelId);
		return nullptr;
	}

	rtrm = file->rtrm[index];
	return rtrm + READ_BE_UINT32(rtrm + 0xC) + 12 * (int16)labelId;
}

int32 BoltEngine::dsPreinit(int32 videoCount, int32 audioCount, int32 dataCount) {
	_dsPalFlag = _palFlag;
	_dsFmvInterceptLink = &BoltEngine::dispatchSignal;

	return 0;
}

int32 BoltEngine::dsPostinit(int32 videoCount, int32 audioCount, int32 dataCount) {
	return 0;
}

void BoltEngine::dsPreterm() {
}

void BoltEngine::dsPostterm() {
	_dsFmvInterceptLink = nullptr;
}

int32 BoltEngine::dsAllocSignal(SignalHandler handler, int32 data) {
	return addSignal(handler, data);
}

void BoltEngine::dsFreeSignal(int32 code) {
	removeSignal(code);
}

void BoltEngine::dsCallback(uint32 code, DsEventFunc function, uint32 value) {
	if (function != nullptr)
		function(code | 0xFB010000, value);
}

void BoltEngine::dsCallback(uint32 code, DsBufferFunc function, DsBuffer *buffer) {
	if (function != nullptr)
		function(code | 0xFB010000, buffer);
}

void BoltEngine::dsCallback(uint32 code, DsStatFunc function, DsStatBlock *block) {
	if (function != nullptr)
		function(code | 0xFB010000, block);
}

int32 BoltEngine::dsFmvInit() {
	Common::String name = csdDevnameMem(0x5A, 1);
	Common::String videoName;
	Common::String audioName;

	if (name.empty())
		return 0;

	videoName = name;

	name = csdDevnameMem(0x5B, 1);
	if (name.empty())
		return 0;

	audioName = name;

	_dsMpegVideoPath = osOpen(videoName, 0);
	if (_dsMpegVideoPath == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	_dsMpegVideoMapDesc = mvCreate(_dsMpegVideoPath, 1);
	if (_dsMpegVideoMapDesc == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	if (dsFmvSetVideoTriggers(0) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	_dsMpegAudioPath = osOpen(audioName, 0);
	if (_dsMpegAudioPath == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	_dsMpegAudioMapDesc = maCreate(_dsMpegAudioPath, 1);
	if (_dsMpegAudioMapDesc == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	if (dsFmvSetAudioTriggers(0) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	mvBorcol(_dsMpegVideoPath, _dsMpegVideoMapDesc, 0x10, 0x10, 0x10);
	mvHide(_dsMpegVideoPath);

	return 0;
}

int32 BoltEngine::dsFmvTerm() {
	if (_dsMpegVideoPath != -1) {
		mvOff(_dsMpegVideoPath);

		if (_dsFmvFlags & 1)
			mvRelease(_dsMpegVideoPath);

		if (_dsMpegVideoMapDesc != -1) {
			mvClose(_dsMpegVideoPath, _dsMpegVideoMapDesc);
			_dsMpegVideoMapDesc = -1;
		}

		osClose(_dsMpegVideoPath);
		_dsMpegVideoPath = -1;
	}

	if (_dsMpegAudioPath != -1) {
		if (_dsMpegAudioMapDesc != -1)
			maCntrl(_dsMpegAudioPath, _dsMpegAudioMapDesc, 0x80808080, 0);

		if (_dsFmvFlags & 8)
			maRelease(_dsMpegAudioPath);

		if (_dsMpegAudioMapDesc != -1) {
			maClose(_dsMpegAudioPath, _dsMpegAudioMapDesc);
			_dsMpegAudioMapDesc = -1;
		}

		osClose(_dsMpegAudioPath);
		_dsMpegAudioPath = -1;
	}

	_dsMpegVideoFunction = nullptr;
	_dsMpegAudioFunction = nullptr;
	_dsMpegVideoTriggerMask = 0;
	_dsMpegAudioTriggerMask = 0;

	return 0;
}

int32 BoltEngine::dsFmvPlay() {
	DsChannel *channel;
	int32 channelIndex;
	int32 slot;
	int32 nextSlot;

	for (channelIndex = 0; channelIndex <= 3; channelIndex++) {
		_dsChannel[channelIndex].tag = kDsChannelTag;

		for (slot = 0; slot <= 1; slot++) {
			nextSlot = (slot + 1) % 2;
			_dsChannel[channelIndex].pcl[0][slot].next = &_dsChannel[channelIndex].pcl[0][nextSlot];
			_dsChannel[channelIndex].pcl[1][slot].next = &_dsChannel[channelIndex].pcl[1][nextSlot];
			_dsChannel[channelIndex].pcl[2][slot].next = &_dsChannel[channelIndex].pcl[2][nextSlot];
		}
	}

	channel = &_dsChannel[_dsFmvChannelIndex];

	if (mvSelstrm(_dsMpegVideoPath, _dsMpegVideoMapDesc, (int8)channel->label[0xA], 0, 0, 0) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	if (mvOrg(_dsMpegVideoPath, _dsMpegVideoMapDesc, 0, 0, 0) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	if (mvHide(_dsMpegVideoPath) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	if (mvImgsize(_dsMpegVideoPath, _dsMpegVideoMapDesc, 0x300, 0x230, 0x1E) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	if (mvPos(_dsMpegVideoPath, _dsMpegVideoMapDesc, 0, 0, 0) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	if (mvWindow(_dsMpegVideoPath, _dsMpegVideoMapDesc, 0, 0, 0x300, 0x230, 0) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	if (maCntrl(_dsMpegAudioPath, _dsMpegAudioMapDesc, 0x800080, (int8)channel->label[0xB]) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	if (dsFmvSetVideoTriggers(_dsMpegVideoTriggerMask) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	if (dsFmvSetAudioTriggers(_dsMpegAudioTriggerMask) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	_dsMpegVideoStatusBlock.status = 0;
	_dsMpegVideoStatusBlock.signal = 0;

	if (mvCdplay(_dsMpegVideoPath, _dsMpegVideoMapDesc, 0, (int16)READ_BE_UINT16(channel->label + 6), channel->curPcl[0], &_dsMpegVideoStatusBlock, -2, 0) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	_dsMpegAudioStatusBlock.status = 0;
	_dsMpegAudioStatusBlock.signal = 0;

	if (maCdplay(_dsMpegAudioPath, _dsMpegAudioMapDesc, (int16)READ_BE_UINT16(channel->label + 8), channel->curPcl[1], &_dsMpegAudioStatusBlock, _dsMpegVideoPath, 0) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	_dsMpegVideoDisplayed = 0;
	_dsFmvPlayback = 1;
	_dsFmvFlags |= 0x24;
	_dsFmvFlags &= ~0x1Bu;

	return 0;
}

int32 BoltEngine::dsFmvAbort() {
	if (_dsFmvPlayback != 0) {
		dsFmvVideoAbort();
		dsFmvAudioAbort();
	}

	return 0;
}

int32 BoltEngine::dsFmvVideoAbort() {
	if (_dsFmvFlags & 4) {
		mvAbort(_dsMpegVideoPath);
		_dsFmvFlags &= ~4u;
		_dsFmvFlags |= 1;
	}

	if (!(_dsFmvFlags & 0x20))
		_dsFmvPlayback = 0;

	return 0;
}

int32 BoltEngine::dsFmvAudioAbort() {
	if (_dsFmvFlags & 0x20) {
		maAbort(_dsMpegAudioPath);
		_dsFmvFlags &= ~0x20u;
		_dsFmvFlags |= 8;
	}

	if (!(_dsFmvFlags & 4))
		_dsFmvPlayback = 0;

	return 0;
}

int32 BoltEngine::dsFmvSetVideoTriggers(uint32 mask) {
	uint32 value;

	mask &= 0x3FF;
	_dsMpegVideoTriggerMask = mask;
	value = mask | 0x1141;

	if (_dsFmvPlayback == 0 || _dsMpegVideoDisplayed == 0)
		value |= 2;

	if (mvTrigger(_dsMpegVideoPath, value) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	return 0;
}

int32 BoltEngine::dsFmvSetAudioTriggers(uint32 mask) {
	uint32 value;

	mask &= 0x1F;
	_dsMpegAudioTriggerMask = mask;
	value = mask | 0x809;

	if (maTrigger(_dsMpegAudioPath, value) == -1 && _compositor->getErrno() != kDsErrAbort)
		return -1;

	return 0;
}

void BoltEngine::dsFmvIntercept(int32 code) {
	if ((code & 0xF800) == 0x1000)
		dsFmvVideoSignalHandler(code);
	else if ((code & 0xF800) == 0x0800)
		dsFmvAudioSignalHandler(code);
	else if (_dsFmvInterceptLink != nullptr)
		(this->*_dsFmvInterceptLink)(code);
}

void BoltEngine::dsFmvVideoSignalHandler(int32 code) {
	byte status[0x20];
	int32 width;
	int32 height;
	int32 x;
	int32 y;
	int32 yBase;
	uint32 bits;

	if ((code & 2) && _dsMpegVideoDisplayed == 0) {
		if (mvStatus(_dsMpegVideoPath, status) != -1) {
			width = READ_BE_UINT16(status + 0xA);
			height = READ_BE_UINT16(status + 0xC);

			x = 0x300 - width;
			if (x < 0)
				x++;

			x >>= 1;

			if (_dsPalFlag != 0)
				yBase = 0x230;
			else
				yBase = 0x1E0;

			y = yBase - height;
			if (y < 0)
				y++;

			y >>= 1;

			mvPos(_dsMpegVideoPath, _dsMpegVideoMapDesc, x, y, 0);
			mvWindow(_dsMpegVideoPath, _dsMpegVideoMapDesc, 0, 0, width, height, 0);
		}

		mvShow(_dsMpegVideoPath, 0);
		_dsMpegVideoDisplayed = 1;
		dsFmvSetVideoTriggers(_dsMpegVideoTriggerMask);
	}

	if (code & 0x40)
		_dsFmvFlags |= 1;

	if (code & 0x100) {
		_dsFmvFlags |= 2;
		dsFmvVideoAbort();
	}

	if (code & 1)
		dsFmvVideoAbort();

	bits = (_dsMpegVideoTriggerMask & 0x3FF) & code;
	if (bits != 0)
		dsCallback(0xFB020000, _dsMpegVideoFunction, bits);
}

void BoltEngine::dsFmvAudioSignalHandler(int32 code) {
	uint32 bits;

	if (code & 1)
		_dsFmvFlags |= 8;

	if (code & 8) {
		_dsFmvFlags |= 0x10;
		dsFmvAudioAbort();
	}

	bits = (0x1F & _dsMpegAudioTriggerMask) & code;
	if (bits != 0)
		dsCallback(0xFB040000, _dsMpegAudioFunction, bits);
}

void BoltEngine::dsVideoSignalHandlerCb(int32 arg) {
	((BoltEngine *)g_engine)->dsVideoSignalHandler(arg);
}

void BoltEngine::dsAudioSignalHandlerCb(int32 arg) {
	((BoltEngine *)g_engine)->dsAudioSignalHandler(arg);
}

void BoltEngine::dsDataSignalHandlerCb(int32 arg) {
	((BoltEngine *)g_engine)->dsDataSignalHandler(arg);
}

void BoltEngine::dsPcbSignalHandlerCb(int32 arg) {
	((BoltEngine *)g_engine)->dsPcbSignalHandler(arg);
}

void BoltEngine::dsSeekSignalHandlerCb(int32 arg) {
	((BoltEngine *)g_engine)->dsSeekSignalHandler(arg);
}

void BoltEngine::dsReadDataSignalHandlerCb(int32 arg) {
	((BoltEngine *)g_engine)->dsReadDataSignalHandler(arg);
}

void BoltEngine::dsDefaultDiscErrorCb() {
	((BoltEngine *)g_engine)->dsDefaultDiscError();
}

void BoltEngine::dispatchSignalCb(int32 code) {
	((BoltEngine *)g_engine)->dispatchSignal(code);
}

void BoltEngine::dsFmvInterceptCb(int32 code) {
	((BoltEngine *)g_engine)->dsFmvIntercept(code);
}

} // End of namespace Bolt
