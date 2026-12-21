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

#include "common/util.h"
#include "hollywood/runaway/runaway1/engine.h"
#include "hollywood/runaway/runaway1/ios.h"
#include "hollywood/runaway/runaway1/speech.h"

namespace Hollywood {

const Common::U32String &RunawaySpeech::subtitle() const {
	const RunawayIOSResources *ios = RunawayEngine::getIOSResources();
	return ios && _sample ? ios->speechText(_sample, _subtitle) : _subtitle;
}

void RunawaySpeech::start(const Common::U32String &text, uint16 sample, bool global, uint32 now, byte color, uint minimumDuration) {
	if (_backgroundChannel >= 0)
		stop();
	const uint32 duration = sample ? _audio.playSpeech(sample, global) : 0;
	setLine(text, sample, now, color, duration, minimumDuration);
}

void RunawaySpeech::startBackground(const Common::U32String &text, uint16 sample, uint32 now, byte color, byte channel, const Common::Point &position) {
	if (!_subtitle.empty())
		stop();
	_backgroundChannel = channel;
	const uint32 duration = sample ? _audio.playBackgroundSpeech(sample, channel, &position) : 0;
	setLine(text, sample, now, color, duration, 1000);
}

void RunawaySpeech::setLine(const Common::U32String &text, uint16 sample, uint32 now, byte color, uint32 duration, uint minimumDuration) {
	_subtitle = text;
	_sample = sample;
	_color = color;
	const Common::U32String &line = subtitle();
	_deadline = now + (duration ? MAX<uint>(minimumDuration, duration + 150) : MAX<uint>(3000, line.size() * 55));
	if (_mode != kNoLipSync)
		_lipSync.start(line, now, duration, _random, _mode == kRecordedLipSync ? sample : 0, _mode == kRandomLipSync);
}

void RunawaySpeech::stop() {
	if (_backgroundChannel < 0)
		_audio.stopSpeech();
	else
		_audio.stopEffect(_backgroundChannel);
	reset();
}

void RunawaySpeech::reset() {
	_backgroundChannel = -1;
	_sample = 0;
	_subtitle.clear();
	_lipSync.stop();
}

} // End of namespace Hollywood
