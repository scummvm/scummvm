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
 */

#include "cblood/native_save.h"
#include "cblood/screen_controller.h"
#include "common/crc.h"
#include "common/memstream.h"
#include "common/serializer.h"

namespace CBlood {

// The native block starts at offset 0x18. Older ScummVM saves leave this prefix zeroed.
static const uint32 kUpcomSave = MKTAG('U', 'P', 'C', '1');
static const uint32 kPlanetSave = MKTAG('P', 'L', 'N', '1');
static const uint32 kMapSave = MKTAG('M', 'A', 'P', '1');

struct SaveHeader {
	enum {
		kSize = 3 * sizeof(uint32)
	};

	uint32 tag;
	uint32 length;
	uint32 checksum;

	bool knownTag() const {
		return !tag || tag == kUpcomSave || tag == kPlanetSave || tag == kMapSave;
	}

	static uint32 payloadCRC(const byte *bytes, uint32 size) {
		return Common::CRC32().crcFast(bytes + kSize, size - kSize);
	}

	static SaveHeader read(const byte *bytes) {
		return {READ_BE_UINT32(bytes), READ_BE_UINT32(bytes + 4), READ_BE_UINT32(bytes + 8)};
	}

	static void write(byte *bytes, uint32 size, uint32 tag) {
		WRITE_BE_UINT32(bytes, tag);
		WRITE_BE_UINT32(bytes + 4, size);
		WRITE_BE_UINT32(bytes + 8, payloadCRC(bytes, size));
	}
};

static_assert(SaveHeader::kSize <= (int)NativeSave::kSelectedOffset, "Save header overlaps planet data");

bool ScreenController::canSave() const {
	if (!canLoad() || _nextScreen || _ending)
		return false;

	if (_active == &_cockpit || _active == &_map)
		return true;

	if (_active != &_planet)
		return false;

	if (_planet.canSaveView())
		return true;

	return _planet.canSaveUpcom() && (_pending == kNoJob || _pending == kUpcomMouth);
}

void ScreenController::syncScreen(Common::Serializer &s, uint32 tag) {
	_state.synchronize(s);

	if (tag == kUpcomSave) {
		if (s.isLoading())
			_panel.hand.maxY = kUpcomLimit;

		_planet.syncUpcom(s);
	} else {
		_planet.syncView(s, tag == kMapSave);

		if (tag == kMapSave)
			_map.syncMap(s);

		bool pending = _pending == (tag == kMapSave ? kMap : kPlanet);
		s.syncAsByte(pending);

		if (s.isLoading() && pending)
			_pending = tag == kMapSave ? kMap : kPlanet;
	}

	_panel.syncPanel(s);
}

bool ScreenController::writeSave(Common::WriteStream &stream) {
	if (_active == &_cockpit)
		return _planet.writeSave(stream);

	const uint32 tag = _active == &_map ? kMapSave : _planet.canSaveView() ? kPlanetSave : kUpcomSave;
	Common::MemoryWriteStreamDynamic data(DisposeAfterUse::YES);

	if (!_planet.writeSave(data))
		return false;

	Common::Serializer serializer(nullptr, &data);
	syncScreen(serializer, tag);
	SaveHeader::write(data.getData(), data.size(), tag);

	return stream.write(data.getData(), data.size()) == data.size() && !stream.err();
}

class SizeStream : public Common::WriteStream {
public:
	uint32 write(const void *, uint32 length) override {
		_size += length;

		return length;
	}

	int64 pos() const override {
		return _size;
	}

private:
	uint32 _size = 0;
};

bool ScreenController::readSave(Common::SeekableReadStream &stream) {
	Common::Array<byte> bytes;
	bytes.resize(NativeSave::kFileSize);

	if (stream.read(bytes.data(), bytes.size()) != bytes.size() || stream.err())
		return false;

	const SaveHeader header = SaveHeader::read(bytes.data());
	const uint32 tag = header.tag;
	if (!header.knownTag())
		return false;

	if (tag) {
		SizeStream counter;
		Common::Serializer size(nullptr, &counter);
		syncScreen(size, tag);

		if (header.length != bytes.size() + size.bytesSynced())
			return false;

		bytes.resize(bytes.size() + size.bytesSynced());

		if (stream.read(bytes.data() + NativeSave::kFileSize, size.bytesSynced()) != size.bytesSynced() ||
				stream.err() ||
				header.checksum != SaveHeader::payloadCRC(bytes.data(), bytes.size()))
			return false;
	}

	_loading = true;
	const bool valid = _planet.checkSave(bytes.data(), tag == kUpcomSave) && (tag != kMapSave || _map.loadMap());
	_loading = false;

	// The menu can run inside a draw wait. Unwind that screen before replacing its state.
	if (valid)
		_loadData.swap(bytes);

	return valid;
}

bool ScreenController::finishLoad() {
	if (_loadData.empty())
		return true;

	_loading = true;
	Common::Array<byte> bytes;
	bytes.swap(_loadData);

	Common::MemoryReadStream data(bytes.data(), bytes.size());

	if (_active)
		_active->close();

	_active = _nextScreen = nullptr;
	_ending = false;
	_pending = kNoJob;
	clearKey();
	_panel.resetForLoad();
	_planet.resetForLoad();
	resyncFrame();
	bool ok = _planet.readSavedState(data);

	if (ok && bytes.size() > NativeSave::kFileSize) {
		Common::Serializer serializer(&data, nullptr);
		const uint32 tag = SaveHeader::read(bytes.data()).tag;
		syncScreen(serializer, tag);

		if (tag == kUpcomSave)
			_planet.resumeUpcom();

		if (tag == kMapSave)
			_map.resumeMap();

		_active = &_planet;

		if (tag == kMapSave)
			_active = &_map;
	} else if (ok) {
		_active = &_cockpit;
		ok = _planet.finishLoadedGame();
		waitForDraw();
	}

	_panel.hand.active = true;
	_panel.hand.update();
	_panel.hand.draw();
	_renderer.present();
	_loading = false;

	return ok;
}

} // namespace CBlood
