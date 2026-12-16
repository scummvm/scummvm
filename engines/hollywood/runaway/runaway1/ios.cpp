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

#include "audio/audiostream.h"
#include "audio/decoders/mp3.h"
#include "audio/decoders/wave.h"
#include "common/algorithm.h"
#include "common/archive.h"
#include "common/debug.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/memstream.h"
#include "common/stream.h"
#include "image/png.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/runaway1/detection.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway1/ios.h"
#include "hollywood/runaway/runaway1/strings.h"
#include "hollywood/scene_text_store.h"

namespace Hollywood {

static bool readCreditsImage(Common::SeekableReadStream &file, uint count, uint index,
		int width, int height, Graphics::ManagedSurface &image) {
	Common::Array<byte> data;
	if (!readRunawayIndexedChunk(file, 4, count, index, data))
		return false;
	Common::MemoryReadStream stream(data.data(), data.size());
	Image::PNGDecoder png;
	if (!png.loadStream(stream) || png.getSurface()->w != width || png.getSurface()->h != height)
		return false;
	image.copyFrom(*png.getSurface());
	return true;
}

bool RunawayIOSCredits::loadStrip(uint index, int height, Graphics::ManagedSurface &image) const {
	Common::MemoryReadStream stream(_strips.data(), _strips.size());
	return readCreditsImage(stream, kStripCount + 4, index, kWidth, height, image);
}

bool RunawayIOSCredits::load(bool inMenu) {
	const uint menuChunks = 16;
	Common::File file;
	if (!file.open("RESOURCE.MNU") || file.readUint32LE() != menuChunks * 4 ||
			!readRunawayIndexedChunk(file, 4, menuChunks, 10, _strips) || _strips.size() < 4 ||
			READ_LE_UINT32(_strips.data()) != (kStripCount + 4) * 4)
		return false;
	if (inMenu) {
		if (!readCreditsImage(file, menuChunks, 0, kRunawayScreenWidth, kHeight, _background))
			return false;
		_background.convertToInPlace(Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0));
	}
	// Each backdrop has its own pair of overlays that fade the scrolling text at the edges.
	const uint edge = kStripCount + (inMenu ? 0 : 2);
	return loadStrip(edge, 32, _bottom) && loadStrip(edge + 1, 32, _top);
}

bool RunawayIOSCredits::finished(uint32 elapsed) const {
	return elapsed >= kDuration;
}

void RunawayIOSCredits::draw(Graphics::ManagedSurface &screen, uint32 elapsed) {
	const int top = (screen.h - kHeight) / 2;
	Graphics::ManagedSurface viewport(screen, Common::Rect(0, top, screen.w, top + kHeight));
	const int x = (viewport.w - kWidth) / 2;
	if (!_background.empty())
		viewport.copyRectToSurface(_background, 0, 0, Common::Rect(_background.w, _background.h));

	// The iOS timer moves the strips up two pixels per tick, starting below the viewport.
	const int scroll = MIN<uint32>(elapsed, kDuration) / kTick * 2;
	for (int i = MAX(0, (scroll - kHeight) / kStripHeight); i < kStripCount && i * kStripHeight < scroll; ++i) {
		Strip &strip = _visible[i % ARRAYSIZE(_visible)];
		if (strip.index != i) {
			strip.index = i;
			strip.image.free();
			loadStrip(i, kStripHeight, strip.image);
		}
		if (!strip.image.empty())
			viewport.blitFrom(strip.image, Common::Point(x, kHeight + i * kStripHeight - scroll));
	}
	viewport.blitFrom(_top, Common::Point(x, 0));
	viewport.blitFrom(_bottom, Common::Point(x, kHeight - _bottom.h));
}

void RunawayIOSResources::initializePath(const Common::FSNode &root) {
	_resources = Common::FSDirectory(root).getSubDirectory("Resource", 2);
	if (_resources)
		SearchMan.add("runaway-ios-resources", _resources);
}

bool RunawayIOSResources::setLanguage(Common::Language language) {
	const int index = runawayIOSLanguageIndex(language);
	if (!_resources || index < 0)
		return false;
	const char *directory = language == Common::EN_ANY ? "uk" : Common::getLanguageCode(language);
	Common::ScopedPtr<Common::FSDirectory> bank(_resources->getSubDirectory(directory));
	if (!bank || !bank->hasFile("RESOURCE.003"))
		return false;
	const Common::String textFile = Common::String::format("%s/RESOURCE.003", directory);
	Common::ArchiveMemberList members;
	SearchMan.listMatchingMembers(members, "Dataa/########");
	Common::Array<uint32> files;
	for (const auto &member : members)
		files.push_back((uint32)member->getFileName().asUint64());
	Common::sort(files.begin(), files.end());

	// The filenames encode the stage, dialogue row, variation and continuation.
	// RESOURCE.003 gives the corresponding sample used by scripts and lip sync.
	SceneTextStore text;
	Common::Array<uint32> speechFiles(6000);
	Common::Array<Common::U32String> subtitles(speechFiles.size());
	int lastStage = -1;
	uint mapped = 0;
	for (uint32 id : files) {
		const int stage = id / 100000;
		if (stage != lastStage) {
			lastStage = stage;
			if (stage ? !text.loadStage(textFile.c_str(), "Runaway iOS speech", stage) :
					!text.loadStaticSpeech(textFile.c_str(), "Runaway iOS speech", 0, 0x1135))
				return false;
		}

		const uint entry = (id % 100000) / 10;
		const uint line = id % 10;
		uint16 record, sample;
		byte count;
		const bool valid = stage ? text.getStageCue(entry / 100, entry % 100, record, count, sample) :
			text.getStaticSpeechCue(entry / 10, entry % 10, record, count, sample);
		if (valid && sample && line < count && sample + count <= speechFiles.size()) {
			speechFiles[sample + line] = id;
			// A single recording can cover several separately subtitled lines.
			if (!line) {
				for (uint i = 0; i < count; ++i)
					subtitles[sample + i] = Common::U32String(text.largeTextRecord(record + i), RunawayStrings::codePage(language));
			}
			++mapped;
		}
	}
	debugC(1, kDebugResources, "Runaway iOS: indexed %u speech clips", mapped);
	if (!mapped)
		return false;
	_speechFiles.swap(speechFiles);
	_subtitles.swap(subtitles);
	_artLanguage = index;
	SearchMan.remove("runaway-ios-language");
	SearchMan.add("runaway-ios-language", bank.release(), 1);
	return true;
}

const Common::U32String &RunawayIOSResources::speechText(uint16 sample, const Common::U32String &fallback) const {
	return sample < _subtitles.size() && !_subtitles[sample].empty() ? _subtitles[sample] : fallback;
}

bool RunawayIOSResources::readArtwork(const Common::Path &archive, uint chunk, Common::Array<byte> &data) const {
	uint index;
	if (archive.equalsIgnoreCase("RESOURCE.000") && chunk == 159)
		index = _artLanguage;
	else if (archive.equalsIgnoreCase("RESOURCE.A00") && chunk >= 7 && chunk <= 12)
		index = 5 + _artLanguage * 6 + chunk - 7;
	else if (archive.equalsIgnoreCase("RESOURCE.E01") && (!chunk || (chunk >= 3 && chunk <= 6)))
		index = 35 + _artLanguage * 5 + (chunk ? chunk - 2 : 0);
	else if (archive.equalsIgnoreCase("RESOURCE.F35") && (!chunk || (chunk >= 3 && chunk <= 7)))
		index = 60 + _artLanguage * 6 + (chunk ? chunk - 2 : 0);
	else if (archive.equalsIgnoreCase("RESOURCE.H35") && (!chunk || chunk == 3 || chunk == 4))
		index = 90 + _artLanguage * 3 + (chunk ? chunk - 2 : 0);
	else
		return false;

	// The iOS archive prefixes the offset and size tables with their byte length.
	const uint count = 105;
	Common::File file;
	return file.open("RESOURCE.CHT") && file.readUint32LE() == count * 4 &&
		readRunawayIndexedChunk(file, 4, count, index, data);
}

Audio::SeekableAudioStream *RunawayIOSResources::openSound(const char *archive, uint16 cue, bool speech) const {
#ifdef USE_MAD
	// The English dub combines these two lines in sample 248.
	const uint16 readyCue = 248;
	const bool combined = speech && (cue == readyCue || cue == readyCue + 1);
	Common::Path path;
	if (speech) {
		const uint16 sample = combined ? readyCue : cue;
		if (sample >= _speechFiles.size() || !_speechFiles[sample])
			return nullptr;
		path = Common::Path(Common::String::format("Dataa/%08u", _speechFiles[sample]));
	} else {
		const char *bank = !strcmp(archive, "RESOURCE.002") ? "RESOURCE.S00" : archive;
		path = Common::Path(Common::String::format("%s/%05u.PCM.mp3", bank, cue));
	}
	Common::SeekableReadStream *file = SearchMan.createReadStreamForMember(path);
	if (!file)
		return nullptr;
	const uint32 tag = file->readUint32BE();
	file->seek(0);
	Audio::SeekableAudioStream *stream = tag == MKTAG('R', 'I', 'F', 'F') ?
		Audio::makeWAVStream(file, DisposeAfterUse::YES) : Audio::makeMP3Stream(file, DisposeAfterUse::YES);
	if (stream)
		debugC(1, kDebugResources, "Runaway iOS audio: %s, %d ms", path.toString('/').c_str(), stream->getLength().msecs());
	if (stream && combined) {
		const Audio::Timestamp split(800, 1000);
		if (stream->getLength() > split)
			return new Audio::SubSeekableAudioStream(stream, cue == readyCue ? Audio::Timestamp() : split,
				cue == readyCue ? split : stream->getLength());
	}
	return stream;
#else
	return nullptr;
#endif
}

} // End of namespace Hollywood
