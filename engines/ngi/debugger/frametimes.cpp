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

// The microsecond clock needs clock_gettime, which common/forbidden.h hides
#define FORBIDDEN_SYMBOL_ALLOW_ALL

#include "common/algorithm.h"
#include "common/array.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/debug-channels.h"
#include "common/system.h"
#include "common/tokenizer.h"

#include "ngi/ngi.h"
#include "ngi/scene.h"
#include "ngi/debugger/frametimes.h"

#include <time.h>

namespace NGI {

bool g_frameTimesOn = false;

namespace {

const uint kWindow = 60;
const uint kMinWindow = 30;

struct FrameRecord {
	uint32 start; // microseconds since the loop started
	uint32 wall;
	uint32 part[kFrameParts];
	bool updated;
	int sceneId;
};

const char *const kPartNames[kFrameParts] = { "events", "update", "draw", "present", "sleep" };

struct FrameState {
	bool running = false;
	uint64 base = 0;
	uint64 frameStart = 0;
	uint64 lastMark = 0;
	uint32 quitMs = 0;
	FrameRecord current;
	Common::Array<FrameRecord> records;
	Common::Array<uint32> window;
	uint windowPos = 0;
	Common::Array<uint> hitches; // indexes into records
};

FrameState &state() {
	static FrameState s;
	return s;
}

uint64 nowUs() {
#if !(defined(__APPLE__) || defined(__linux__)) || !defined(CLOCK_MONOTONIC)
	// clock_gettime does not link into plugins on RISC OS and PS3: the ms clock without the recorder
	return static_cast<uint64>(g_system->getMillis(true)) * 1000;
#else
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return static_cast<uint64>(ts.tv_sec) * 1000000 + static_cast<uint64>(ts.tv_nsec) / 1000;
#endif
}

uint32 median(const Common::Array<uint32> &values) {
	Common::Array<uint32> sorted(values);
	Common::sort(sorted.begin(), sorted.end());
	return sorted[sorted.size() / 2];
}

uint32 percentile(const Common::Array<uint32> &sorted, uint percent) {
	if (sorted.empty())
		return 0;
	uint index = (sorted.size() * percent) / 100;
	if (index >= sorted.size())
		index = sorted.size() - 1;
	return sorted[index];
}

double ms(uint32 us) {
	return us / 1000.0;
}

void finishFrame(FrameState &s) {
	FrameRecord &rec = s.current;
	rec.wall = static_cast<uint32>(s.lastMark - s.frameStart);
	if (s.window.size() >= kMinWindow) {
		const uint32 med = median(s.window);
		if (rec.wall > 2 * med) {
			s.hitches.push_back(s.records.size());
			debug("HITCH f %u t %.1f wall %.2f ms (median %.2f): events %.2f update %.2f draw %.2f present %.2f sleep %.2f, scene %d%s",
				(uint)s.records.size(), ms(rec.start), ms(rec.wall), ms(med), ms(rec.part[kFramePartEvents]),
				ms(rec.part[kFramePartUpdate]), ms(rec.part[kFramePartDraw]), ms(rec.part[kFramePartPresent]),
				ms(rec.part[kFramePartSleep]), rec.sceneId, rec.updated ? "" : " (no update)");
		}
	}
	if (s.window.size() < kWindow) {
		s.window.push_back(rec.wall);
	} else {
		s.window[s.windowPos] = rec.wall;
		s.windowPos = (s.windowPos + 1) % kWindow;
	}
	s.records.push_back(rec);
}

void summarize(Common::Array<uint32> walls, const char *label, uint32 totalUs) {
	if (walls.empty()) {
		debug("FRAMETIMES %s: none", label);
		return;
	}
	uint64 sum = 0;
	for (uint i = 0; i < walls.size(); i++)
		sum += walls[i];
	Common::sort(walls.begin(), walls.end());
	debug("FRAMETIMES %s: %u frames, mean %.2f median %.2f p95 %.2f p99 %.2f max %.2f ms (run %.1f s)", label, (uint)walls.size(),
		sum / 1000.0 / walls.size(), ms(walls[walls.size() / 2]), ms(percentile(walls, 95)), ms(percentile(walls, 99)),
		ms(walls[walls.size() - 1]), totalUs / 1000000.0);
}

} // End of anonymous namespace

void frameTimesStart() {
	FrameState &s = state();
	s = FrameState();
	g_frameTimesOn = DebugMan.isDebugChannelEnabled(kDebugFrameTimes);
	if (!g_frameTimesOn)
		return;
	if (ConfMan.hasKey("start_movie")) {
		Common::StringTokenizer actions(ConfMan.get("start_movie"), ";");
		while (!actions.empty()) {
			const Common::String action = actions.nextToken();
			if (action.hasPrefix("quitms="))
				s.quitMs = atoi(action.c_str() + 7);
		}
	}
	s.base = nowUs();
	debug("FRAMETIMES start (quit after %u ms)", (uint)s.quitMs);
}

void frameTimesBeginImpl() {
	FrameState &s = state();
	const uint64 now = nowUs();
	if (s.running) {
		s.lastMark = now;
		finishFrame(s);
	}
	s.running = true;
	s.frameStart = s.lastMark = now;
	s.current = FrameRecord();
	s.current.start = static_cast<uint32>(now - s.base);
	for (uint i = 0; i < kFrameParts; i++)
		s.current.part[i] = 0;
	s.current.updated = false;
	s.current.sceneId = g_ngi->_currentScene ? g_ngi->_currentScene->_sceneId : -1;
	if (s.quitMs && now - s.base >= static_cast<uint64>(s.quitMs) * 1000)
		g_ngi->quitGame();
}

void frameTimesMarkImpl(FramePart part) {
	FrameState &s = state();
	if (!s.running)
		return;
	const uint64 now = nowUs();
	s.current.part[part] += static_cast<uint32>(now - s.lastMark);
	s.lastMark = now;
}

void frameTimesUpdatedImpl() {
	state().current.updated = true;
}

void frameTimesEndImpl() {
	FrameState &s = state();
	if (!s.running)
		return;
	s.lastMark = nowUs();
	finishFrame(s);
	s.running = false;

	for (uint i = 0; i < s.records.size(); i++) {
		const FrameRecord &r = s.records[i];
		debug("FT f %u t %u wall %u ev %u up %u dr %u pr %u sl %u u %d sc %d", i, (uint)r.start, (uint)r.wall, (uint)r.part[kFramePartEvents],
			(uint)r.part[kFramePartUpdate], (uint)r.part[kFramePartDraw], (uint)r.part[kFramePartPresent], (uint)r.part[kFramePartSleep],
			r.updated ? 1 : 0, r.sceneId);
	}

	Common::Array<uint32> all;
	Common::Array<uint32> updating;
	uint64 partSum[kFrameParts] = { 0, 0, 0, 0, 0 };
	for (uint i = 0; i < s.records.size(); i++) {
		all.push_back(s.records[i].wall);
		if (s.records[i].updated)
			updating.push_back(s.records[i].wall);
		for (uint p = 0; p < kFrameParts; p++)
			partSum[p] += s.records[i].part[p];
	}
	const uint32 total = s.records.empty() ? 0 : s.records[s.records.size() - 1].start + s.records[s.records.size() - 1].wall;
	summarize(all, "all passes", total);
	summarize(updating, "passes with an update", total);
	if (!all.empty()) {
		debug("FRAMETIMES mean per pass (ms): events %.3f update %.3f draw %.3f present %.3f sleep %.3f", partSum[kFramePartEvents] / 1000.0 / all.size(),
			partSum[kFramePartUpdate] / 1000.0 / all.size(), partSum[kFramePartDraw] / 1000.0 / all.size(),
			partSum[kFramePartPresent] / 1000.0 / all.size(), partSum[kFramePartSleep] / 1000.0 / all.size());
	}

	// the part that took most of each hitch
	uint slow[kFrameParts] = { 0, 0, 0, 0, 0 };
	Common::String intervals;
	uint32 previous = 0;
	for (uint i = 0; i < s.hitches.size(); i++) {
		const FrameRecord &r = s.records[s.hitches[i]];
		uint best = 0;
		for (uint p = 1; p < kFrameParts; p++) {
			if (r.part[p] > r.part[best])
				best = p;
		}
		slow[best]++;
		if (i > 0 && i <= 30)
			intervals += Common::String::format(" %.2f", (r.start - previous) / 1000000.0);
		previous = r.start;
	}
	const double minutes = total / 60000000.0;
	debug("FRAMETIMES hitches (wall above 2x the median of the last %u): %u, %.1f per minute", (uint)kWindow, (uint)s.hitches.size(),
		minutes > 0 ? s.hitches.size() / minutes : 0.0);
	Common::String names;
	for (uint p = 0; p < kFrameParts; p++)
		names += Common::String::format(" %s %u", kPartNames[p], slow[p]);
	debug("FRAMETIMES slowest part of the hitches:%s", names.c_str());
	debug("FRAMETIMES intervals between hitches (s), the first 30:%s", intervals.c_str());
}

} // End of namespace NGI
