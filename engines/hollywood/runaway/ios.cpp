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
#include "common/stream.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/ios.h"
#include "hollywood/scene_text_store.h"

namespace Hollywood {

bool RunawayIOSResources::loadSpeechMap() {
	Common::ArchiveMemberList members;
	SearchMan.listMatchingMembers(members, "Dataa/########");
	Common::Array<uint32> files;
	for (const auto &member : members)
		files.push_back((uint32)member->getFileName().asUint64());
	Common::sort(files.begin(), files.end());

	// The filenames encode the stage, dialogue row, variation and continuation.
	// RESOURCE.003 gives the corresponding sample used by scripts and lip sync.
	SceneTextStore text;
	_speechFiles.clear();
	_speechFiles.resize(6000);
	int lastStage = -1;
	uint mapped = 0;
	for (uint32 id : files) {
		const int stage = id / 100000;
		if (stage != lastStage) {
			lastStage = stage;
			if (stage ? !text.loadStage("RESOURCE.003", "Runaway iOS speech", stage) :
					!text.loadStaticSpeech("RESOURCE.003", "Runaway iOS speech", 0, 0x1135))
				return false;
		}

		const uint entry = (id % 100000) / 10;
		const uint line = id % 10;
		uint16 record, sample;
		byte count;
		const bool valid = stage ? text.getStageCue(entry / 100, entry % 100, record, count, sample) :
			text.getStaticSpeechCue(entry / 10, entry % 10, record, count, sample);
		if (valid && sample && line < count && sample + line < _speechFiles.size()) {
			_speechFiles[sample + line] = id;
			++mapped;
		}
	}
	debugC(1, kDebugResources, "Runaway iOS: indexed %u speech clips", mapped);
	return mapped != 0;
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
