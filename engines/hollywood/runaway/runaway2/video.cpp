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

#include "common/concatstream.h"
#include "common/config-manager.h"
#include "common/endian.h"
#include "common/events.h"
#include "common/memstream.h"
#include "common/substream.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "hollywood/runaway/runaway1/presentation.h"
#include "hollywood/runaway/runaway1/video.h"
#include "hollywood/runaway/runaway2/cutscene.h"
#include "hollywood/runaway/video.h"

namespace Hollywood {
namespace Runaway2 {

#ifdef USE_BINK
namespace {

// The Windows demos use one-based frame numbers for the opening and its sound cues.
struct DemoMovieTiming {
	uint16 introFrames;
	uint16 introLogoFrames;
	uint16 cueFrames[12];
};

const DemoMovieTiming &movieTiming(Common::Language language) {
	static const DemoMovieTiming english = {1539, 170, {19, 145, 235, 393, 540, 623, 783, 961, 1076, 1204, 1301, 1464}};
	static const DemoMovieTiming french = {1458, 170, {19, 145, 240, 384, 548, 630, 785, 932, 1075, 1214, 1276, 1392}};
	static const DemoMovieTiming german = {1600, 264, {4, 120, 248, 443, 589, 677, 823, 987, 1123, 1284, 1392, 1534}};
	switch (language) {
	case Common::FR_FRA: return french;
	case Common::DE_DEU: return german;
	default: return english;
	}
}

// Four French GOG movies have headers for different encodes in DATAVC00.000.
// They have no audio tracks, so the first 1024 bytes contain the 44-byte
// Bink header and 245 frame offsets. The rest of the index is intact.
bool restoreFrenchMovieIndex(const Common::String &name, Common::SeekableReadStream &file, byte *header) {
	static const struct {
		const char *name;
		uint32 size;
		uint16 frames;
		byte keyInterval;
		// Packet lengths in 32-bit words, measured by decoding the video planes.
		uint16 frameWords[245];
	} movies[] = {
		{"DATAVI14.001", 64124144, 1925, 24, {
			23669,   821,  1207,  1199,  1834,  5950,  8040,  7514,  7823, 10192,  9488,  9722,  9678,  8200,
			 6755,  4889,  3670,  1854,  1973,  2538,  5682,  7260, 10663, 12114, 25518, 13418, 11707, 10723,
			 9455,  8269,  7654,  7953,  8103,  8303,  8994,  9371,  9294,  9244,  9010,  9029,  9010,  5192,
			 5549,  5840,  6193,  6565,  6605,  6541, 26139,  9064,  8714,  8531,  8547,  8566,  8741,  8737,
			 8648,  8418,  8491,  8426,  8444,  8545,  8569,  8436,  8429,  4351,  4637,  4140,  3767,  3585,
			 3338,  3285, 27612,  3777, 14062, 16479, 17191, 17944, 16425,  6072,  6319,  6367,  6334,  6900,
			 7188,  7304,  7357,  7506,  7770,  4096,  4368,  4557,  4671,  4738,  4777,  4821, 27462,  6554,
			 6851,  7088,  7449,  8038,  8543,  9068,  9355,  9717,  9888,  9897,  9683,  9542,  9223,  8790,
			 8526,  4380,  4477,  4426,  4449,  4429,  4337,  4443, 27722,  6716,  7766,  8325,  9069,  9736,
			10334, 10766, 10349,  9171,  7634,  6187,  5513,  6661,  7882,  8857,  9638,  6628,  7241,  7213,
			 6856,  6091,  4852,  5079, 27369,  7005,  7924,  8744,  9197,  9305,  9092,  8828,  8384,  8046,
			 7877,  8421,  9212,  9289,  9028,  8414,  7649,  3811,  3472,  3833,  4417,  5300,  6048,  6458,
			27564,  8157,  8564,  8610,  8944,  9174,  9359,  9709,  9914, 10027, 10168,  9860,  9103,  8233,
			 6916,  6579,  6397,  3176,  3717,  4248,  4890,  5261,  5678,  5894, 27906,  8996,  8820,  8448,
			 8085,  7512,  6863,  6672,  6547,  7188,  7876,  8459,  8804,  9009,  9065,  9204,  9131,  5262,
			 5552,  5719,  5788,  5870,  5959,  5938, 28018,  7393,  7624,  8272,  8336,  8404,  8628,  8672,
			 8368,  8028,  7669,  7402,  7517,  7571,  7579,  7951,  8307,  5814,  6553,  6963,  7092,  7477,
			 7470,  7477, 27474,  7861,  7819,  7838,  7825
		}},
		{"DATAVC30.001", 11169600, 335, 24, {
			26575,  7694,  7513,  7571,  7411,  7266,  7352,  7500,  7775,  8160,  8174,  8187,  8182,  7844,
			 7324,  5810,  6315,  4662,  5508,  5946,  6167,  6358,  6435,  6488, 26537,  8455,  8373,  9047,
			 9219,  9195,  8949,  8662,  8096,  7255,  6613,  7067,  7771,  8272,  8366,  8206,  7778,  3842,
			 3700,  4849,  5837,  6392,  6784,  6721, 26330,  9234,  9477,  9442,  9322,  9065,  8818,  8703,
			 7989,  7650,  7801,  7889,  7498,  7708,  8189,  8305,  7813,  4449,  5009,  5519,  5722,  5696,
			 5974,  6356, 26485,  8171,  7903,  8434,  8830,  9035,  9130,  8997,  8860,  8502,  8165,  8071,
			 8339,  8266,  7948,  7636,  7750,  4806,  5119,  5613,  6103,  6661,  7457,  7891, 26439, 10307,
			 9287,  8454,  7743,  6908,  6462,  6701,  7224,  7493,  7926,  8505,  9031,  9220,  9307,  9247,
			 9275,  5375,  5701,  5869,  5956,  6021,  5918,  5987, 26845,  7669,  7748,  7961,  8089,  8174,
			 8115,  8182,  8105,  8096,  8038,  8105,  8427,  8610,  8888,  8886,  9121,  5018,  5299,  5652,
			 5869,  5885,  5747,  5568, 26806,  7572,  7360,  7619,  7958,  8137,  8304,  8335,  8421,  8557,
			 8562,  8723,  8730,  8545,  8633,  8505,  8584,  4583,  5052,  5468,  5840,  6042,  6021,  5853,
			26678,  7310,  6255,  7606,  8321,  8662,  8754,  8814,  8831,  8840,  8753,  8781,  8991,  9044,
			 9094,  9152,  9179,  4572,  4939,  4998,  5103,  5078,  5310,  5735, 26757,  8641,  8456,  8046,
			 7846,  7864,  8031,  8333,  8624,  8972,  9062,  9070,  9103,  9116,  9000,  8928,  8738,  4428,
			 4674,  4781,  4877,  5328,  5556,  5789, 26877,  8051,  8148,  8311,  8462,  8607,  8755,  8488,
			 8376,  8268,  8365,  8427,  8388,  8122,  8055,  8132,  8215,  5011,  5391,  5790,  6143,  6392,
			 6564,  6572, 26698,  8105,  8190,  8139,  8057
		}},
		{"DATAVG41.001", 20227564, 608, 24, {
			24922,  2647,  4434,  5060, 10250,  5617,  5567,  9803,  6166,  6300,  9993,  6303,  9775,  6322,
			 9304,  9218,  8947,  1656,  1562,  1403,  1247,  1123,  1037,  1004, 23875,  6539,  3618,  2091,
			 1420,  1350,  1214,  3051,  7649,  9967, 10706, 10924, 10683, 10468, 10253, 10015,  9697,  6138,
			 7132,  7863,  8486,  8939,  9369,  9673, 24324, 13946, 13285, 12279, 11345, 10321,  9734,  9328,
			 9188,  9073,  9137,  9123,  9223,  8590,  7095,  7732,  9415,  6807,  6931,  6934,  6657,  6385,
			 6648,  7275, 27236,  6950,  7144,  7139,  7310,  7501,  7869,  8060,  8364,  8847,  9109,  9334,
			 9396,  9470,  9427,  9335,  9290,  7441,  7646,  7811,  7766,  7873,  8171,  7994, 27977,  7254,
			 7113,  6759,  7018,  7659,  7620,  7570,  8730,  9427,  9654,  9503,  8669,  9263, 10556, 12043,
			13245,  4381,  4625,  4803,  1664,  1536,  1387,  1197, 28027, 11067,  6927,  6231,  4654,  9594,
			 9554,  9074,  9180,  8906,  8490,  8358,  8348,  7729,  7514,  7128,  7914,  1267,  1129,  1013,
			  856,   913,   932,   914, 28536, 12274, 11680, 10430, 10786,  9653, 10441, 10844,  9799,  9272,
			 7884,  7490,  8411,  9288,  9998,  9405, 10518,  1322,  1147,  1004,   835,   856,   879,   886,
			28088, 10279,  9714, 24846, 10463, 10668,  8302,  8409,  8239,  7903,  8176,  7823,  8159, 24121,
			 8000,  7925,  7302,  1453,  1067,   926,   832,   898,   871,   900, 27429, 12479, 12114, 11419,
			11047, 10676, 10091, 10025,  9996,  9762,  9671,  9351,  9030,  9388,  8849,  9029,  9225,  1245,
			 1135,   974,   843,   872,   869,   891, 27240, 25468,  7967,  7966,  7867,  8373,  8393,  8947,
			 9816,  9557,  9764,  9920,  9633, 10110,  9754,  9685,  9439,  1324,  1155,  1029,   870,   880,
			  911,   898, 28435, 13024, 12504, 11761, 10947
		}},
		{"DATAVE68.000", 12245612, 528, 1, {
			 4830,  5393,  5244,  5370,  5241,  5443,  5386,  5485,  5458,  5623,  5609,  5580,  5608,  5476,
			 5730,  5679,  5579,  5711,  5775,  5704,  5795,  5647,  5630,  5741,  5592,  5725,  5674,  5723,
			 5751,  5696,  5731,  5628,  5786,  5841,  5701,  5685,  5770,  5792,  5797,  5802,  5882,  5785,
			 5675,  5771,  5764,  5771,  5671,  5840,  5714,  5735,  5804,  5812,  5872,  5811,  5880,  5842,
			 5821,  5825,  5766,  5957,  6142,  6310,  6368,  6620,  6558,  6678,  5048,  5077,  5227,  5473,
			 5415,  5446,  5457,  5464,  5546,  5622,  5660,  5590,  5610,  5634,  5660,  5749,  5657,  5673,
			 5710,  5772,  5792,  5732,  5708,  5805,  5810,  5723,  5779,  5793,  5754,  5850,  5788,  5817,
			 5798,  5764,  5749,  5771,  5810,  5815,  5822,  5810,  5877,  5716,  5734,  5778,  5772,  5728,
			 5753,  5803,  5802,  5789,  5798,  5780,  5871,  5832,  5895,  5808,  5793,  5828,  5786,  6029,
			 6451,  6756,  7049,  7342,  7646,  7988,  4679,  4488,  4689,  4844,  4962,  5010,  5113,  5089,
			 5242,  5332,  5490,  5465,  5489,  5429,  5588,  5546,  5627,  5527,  5764,  5698,  5762,  5688,
			 5711,  5734,  5649,  5787,  5635,  5771,  5672,  5880,  5659,  5747,  5717,  5832,  5794,  5805,
			 5720,  5845,  5822,  5787,  5819,  5789,  5834,  5768,  5785,  5726,  5769,  5746,  5810,  5761,
			 5781,  5838,  5758,  5894,  5807,  5861,  5707,  5899,  5870,  5176,  4773,  4543,  4264,  4152,
			 3822,  3685,  7558,  7180,  7180,  7002,  6763,  6642,  6594,  6437,  6568,  6364,  6473,  6344,
			 6246,  6154,  6053,  6173,  6095,  6008,  6074,  6004,  5969,  6020,  5856,  5935,  5917,  5835,
			 5994,  5909,  5907,  5942,  5889,  5930,  5745,  5901,  5826,  5855,  5776,  5876,  5847,  5819,
			 5813,  5813,  5858,  5798,  5903,  5742,  5730
		}}
	};

	const uint32 size = file.size();
	for (const auto &movie : movies) {
		if (name != movie.name || size != movie.size || READ_LE_UINT32(header + 8) != movie.frames)
			continue;

		WRITE_LE_UINT32(header + 4, size - 8);
		WRITE_LE_UINT32(header + 40, 0);
		// The frame index includes the end offset. Bit zero marks key frames.
		uint32 offset = 44 + 4 * (movie.frames + 1);
		for (uint i = 0; i < ARRAYSIZE(movie.frameWords); ++i) {
			WRITE_LE_UINT32(header + 44 + i * 4, offset | (i % movie.keyInterval == 0));
			offset += movie.frameWords[i] * 4;
		}
		return offset == (file.readUint32LE() & ~1U);
	}
	return false;
}

} // End of anonymous namespace

bool RunawayEngine::openMovie(Video::BinkDecoder &decoder, const Common::String &name) {
	Common::ScopedPtr<Common::File> file(new Common::File);
	Common::File book;
	// The French GOG and Hungarian DVD replacement bytes do not identify
	// the movie. Match the catalog entry by name and check the file size.
	const Common::Language language = _strings.language();
	const bool matchBySize = !_demo && (language == Common::FR_FRA || language == Common::HU_HUN);
	Common::SharedPtr<byte> header(new byte[1024], Common::ArrayDeleter<byte>());
	if (!file->open(Common::Path(name)) || file->size() < 1024 || file->size() > INT32_MAX ||
			file->read(header.get(), 1024) != 1024 || !book.open("DATAVC00.000") ||
			!restoreRunawayBinkHeader(book, name.c_str(), header.get(), !matchBySize))
		return false;
	if (matchBySize && READ_LE_UINT32(header.get() + 4) != file->size() - 8 &&
			(language != Common::FR_FRA || !restoreFrenchMovieIndex(name, *file, header.get())))
		return false;
	Common::Array<Common::SharedPtr<Common::SeekableReadStream> > parts;
	parts.push_back(Common::SharedPtr<Common::SeekableReadStream>(new Common::MemoryReadStream(header, 1024)));
	const uint32 size = file->size();
	parts.push_back(Common::SharedPtr<Common::SeekableReadStream>(new Common::SeekableSubReadStream(file.release(), 1024, size, DisposeAfterUse::YES)));
	if (!decoder.loadStream(new Common::ConcatReadStream(parts)) || !decoder.setOutputPixelFormat(_screen.format))
		return false;
	// The sound tracks are separate channels of a single surround mix.
	for (uint i = 1; i < decoder.getAudioTrackCount(); ++i)
		decoder.setAudioTrackMute(i, false);
	return true;
}
#endif

bool RunawayEngine::playTitle(const RoomGraphic &title, bool ending) {
	// Each frame adds one character. The original pauses before the first
	// letter of each new word, including in the closing title.
	static const struct {
		byte english[7];
		byte french[7];
		byte spanish[7];
		byte hungarian[8];
	} breaks[] = {
		{{2, 9, 11, 14},        {2, 7, 11, 13},         {2, 10, 12, 14},       {2, 3, 14}},
		{{2, 9},                {2, 6, 9, 12},          {2, 9},                {2, 7, 8}},
		{{2, 9, 13, 15},        {2, 4, 8, 13},          {2, 5, 11, 14, 17},    {2, 5, 8, 16, 18}},
		{{2, 4, 7, 12, 16, 19}, {2, 7, 10, 14, 16, 21}, {2, 4, 10, 13, 17, 19}, {2, 3, 6, 9, 15, 17, 20}},
		{{2, 9, 11, 14},        {2, 5, 8, 10},          {2, 7, 9},             {2, 15, 16}},
		{{2, 5, 12, 17, 19},    {2, 4, 12},             {2, 4, 10, 16, 19},    {2, 9, 16}},
		{{2, 4},                {1},                    {},                    {3}}
	};
	const auto &words = breaks[(ending ? kEpilogue : chapterNumber()) - 1];
	const byte *nextBreak = words.english;
	if (_strings.language() == Common::FR_FRA)
		nextBreak = words.french;
	else if (_strings.language() == Common::ES_ESP)
		nextBreak = words.spanish;
	else if (_strings.language() == Common::HU_HUN)
		nextBreak = words.hungarian;
	_screen.clear(0);
	const Common::Point origin(0, kRunawayViewportTop);
	for (uint i = 0; i < title.frameCount(); ++i) {
		const bool wordBreak = *nextBreak && i == *nextBreak;
		if (wordBreak)
			++nextBreak;
		const uint32 start = _system->getMillis();
		const uint32 delay = (wordBreak ? 2 : 1) * (100 + randomVariant(15) * 20);
		while (_system->getMillis() - start < delay) {
			if (skipPresentation())
				return false;
			_system->delayMillis(5);
		}
		_audio.playInventorySound(120 + randomVariant(4));
		title.draw(_screen, origin, i);
		present(_screen);
	}
	_audio.playInventorySound(126);
	const uint32 start = _system->getMillis();
	while (_system->getMillis() - start < 4000) {
		if (skipPresentation())
			return false;
		_system->delayMillis(5);
	}
	return true;
}

bool RunawayEngine::playMovie(uint index) {
#ifdef USE_BINK
	if (index == 9 && !chapterFour()) {
		Cutscene scene(*this);
		return scene.bridgeSign() || scene.skipped();
	}
	CursorMan.showMouse(false);
	if (!_demo && index == 10) {
		_audio.updateChapterOneMovie(index, 0);
		if (!playTitle(_graphics[28], false)) {
			skipChapterOneIntro();
			return true;
		}
		_audio.playMusic(5);
	}
	const Common::String name = _demo && index == 2 ? "DATAVI02.001" :
		Common::String::format("DATAV%c%02u.001", chapterFour() ? 'B' : 'A', index);
	Video::BinkDecoder decoder;
	if (!openMovie(decoder, name))
		return false;
	const DemoMovieTiming &timing = movieTiming(_strings.language());
	if (chapterFour()) {
		switch (index) {
		case 0: decoder.setEndFrame(timing.introFrames - 1); break;
		case 1: decoder.setEndFrame(911); break;
		case 2: decoder.setEndFrame(timing.introLogoFrames - 1); break;
		case 14: decoder.setEndFrame(1172); break;
		case 19: decoder.setEndFrame(385); break;
		case 24: decoder.setEndFrame(382); break;
		}
	} else if (index == 1) {
		decoder.setEndFrame(540);
	}
	_screen.clear(0);
	_system->copyRectToScreen(_screen.getPixels(), _screen.pitch, 0, 0, _screen.w, _screen.h);
	if (_demo && index == 0)
		_audio.playMusic(3);
	decoder.start();
	bool skipped = false;
	while (!shouldQuit() && !skipped && !decoder.endOfVideo()) {
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			if ((event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && (event.customType == kSkip || event.customType == kCancelAction)) ||
					event.type == Common::EVENT_RBUTTONDOWN) {
				skipped = true;
				break;
			}
		}
		if (!skipped && decoder.needsUpdate()) {
			const Graphics::Surface *frame = decoder.decodeNextFrame();
			const int number = decoder.getCurFrame() + 1;
			if (_demo && index == 0) {
				for (uint i = 0; i < ARRAYSIZE(timing.cueFrames); ++i) {
					if (number == timing.cueFrames[i])
						_audio.playEffect(150 + i);
				}
			}
			if (_demo && index == 1 && number == 695)
				_audio.playEffect(162);
			uint32 line = 0;
			if (!chapterFour()) {
				_audio.updateChapterOneMovie(index, number);
				line = chapterOneMovieLine(index, number);
			} else if (_demo && index == 14) {
				static const uint16 narration[] = {101, 531, 921};
				for (uint i = 0; i < ARRAYSIZE(narration); ++i) {
					if (number == narration[i])
						line = kShelter * 10000U + 71000 + (5 + i) * 10;
				}
			}
			if (line) {
				_speechIndex = _audio.findLine(line);
				startLine();
			}
			if (_speechIndex >= 0 && !_audio.speaking() && (int32)(_system->getMillis() - _speechEnd) >= 0)
				advanceSpeech();
			if (frame && frame->w <= _screen.w && frame->h <= _screen.h) {
				_screen.copyRectToSurface(*frame, (_screen.w - frame->w) / 2, (_screen.h - frame->h) / 2, Common::Rect(frame->w, frame->h));
				if (!chapterFour() && index == 8 && number > 2260)
					dimRunawayViewport(_screen, MAX(0, 2310 - number), 50);
				if ((!_demo || index == 14) && ConfMan.getBool("subtitles")) {
					_screen.fillRect(Common::Rect(0, kRunawayViewportTop + kRunawayViewportHeight, _screen.w, _screen.h), 0);
					if (!_subtitle.empty())
						drawSubtitle(0);
				}
				present(_screen);
			}
		} else {
			_system->delayMillis(5);
		}
	}
	if (skipped && !_demo && index == 10)
		skipChapterOneIntro();
	_audio.stopEffects();
	if (!skipped && !shouldQuit() && chapterFour() && !_demo && index == 19)
		_audio.playEffect(55);
	_audio.stopSpeech();
	_speechIndex = -1;
	_subtitle.clear();
	return true;
#else
	return false;
#endif
}

bool RunawayEngine::skipPresentation(bool allowSkipLine) {
	Common::Event event;
	while (_eventMan->pollEvent(event)) {
		if (allowSkipLine && _speechIndex >= 0 && event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kSkip) {
			advanceSpeech();
			continue;
		}
		if (event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_RBUTTONDOWN ||
				(event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START &&
				(event.customType == kCancelAction || event.customType == kSkip || event.customType == kPauseMenu)))
			return true;
	}
	return shouldQuit();
}

bool RunawayEngine::playCredits() {
	Common::File file;
	Common::Array<byte> data;
	Graphics::ManagedSurface roll;
	RoomGraphic portraits;
	if (!file.open("RESOURCE.000") || !readRunawayIndexedChunk(file, 24, 312, 149, data))
		return false;
	const uint rollWidth = 400;
	const uint rollHeight = data.size() / (rollWidth * 2);
	if (rollHeight < kRunawayViewportHeight || rollHeight > INT16_MAX || !decodeRunawaySurface(data, rollWidth, rollHeight, roll) ||
			!readRunawayIndexedChunk(file, 24, 312, 150, data) ||
			!portraits.loadPackedAnimation(Common::move(data)) || portraits.frameCount() != 66)
		return false;
	// The pictures alternate at these musical cues, measured in milliseconds
	// since the preceding cue in the first credits track.
	static const uint16 beats[] = {
		10299, 386, 791, 897, 404, 791, 404, 521, 393, 783, 910, 779, 393, 386, 141, 123,
		129, 129, 398, 1693, 393, 1699, 386, 785, 2994, 393, 392, 1312, 387, 785, 914, 1037,
		2214, 270, 392, 129, 129, 393, 1037, 656, 392, 1693, 3398, 65, 66, 127, 131, 131,
		74, 170, 402, 785, 914, 393, 1171, 522, 386, 2748, 129, 264, 650, 386, 1049, 650,
		387, 393, 1312, 387, 1037, 1183, 1944, 399, 1299, 399, 382, 1316, 390, 1036, 1172, 1180,
		2470, 391, 1698, 399, 1701, 379, 781, 2996, 399, 399, 1291, 1180, 917, 1036, 2215, 272,
		645, 391, 1044, 654, 2088, 391, 765, 1008, 1031, 198, 74, 59, 133, 130, 130, 131,
		130, 393, 781, 914, 391, 778, 396, 521, 393, 388, 1333, 1018, 1039, 396, 1042, 653,
		388, 396, 1302, 393, 1042, 1171, 1565, 396, 1693, 390, 391, 1307, 396, 1039, 1174, 1172,
		260, 136, 419, 1599, 469, 1690, 441, 1642, 407, 1033, 255, 130, 124, 133, 391, 1701,
		393, 728, 396, 519, 396, 765, 906, 317, 1795, 2094, 2138, 2068, 2050, 378, 792, 906,
		405, 1161, 528, 405, 765, 915, 520, 642, 528, 141, 140, 115, 378, 405, 651, 651,
		378, 1716, 396, 1716, 1281, 110, 139, 123, 145, 134, 131, 1174, 907, 1566, 528, 378,
		792, 2991, 405, 1672, 405, 387, 1311, 404, 775, 2991, 405, 1029, 660, 396, 1681, 387,
		2987, 45, 51, 67, 60, 70, 65, 65, 131, 130, 136, 384, 1019, 683, 411, 370,
		1307, 395, 1028, 1159, 1209, 247, 131, 395, 386, 362, 921, 806, 378, 921, 387, 731,
		2130, 403, 131, 124, 131, 140,
	};
	SoundChannel music;
	const uint32 trackLength = _audio.playMenuSample(100, Audio::Mixer::kMusicSoundType, music, 128);
	bool firstTrack = true;
	uint32 nextBeat = beats[0];
	byte order[66];
	for (uint i = 0; i < ARRAYSIZE(order); ++i)
		order[i] = i;
	Common::Point positions[2];
	uint frames[2] = {};
	uint shown = 0;
	const uint32 start = _system->getMillis();
	while (!skipPresentation()) {
		const uint elapsed = _system->getMillis() - start;
		const uint scroll = MIN<uint>(roll.h - 600, elapsed / 40);
		if (elapsed >= (uint)(roll.h - 600) * 40 + 4000)
			break;
		if (firstTrack && elapsed >= trackLength) {
			_audio.playMenuSample(111, Audio::Mixer::kMusicSoundType, music, 128, true);
			firstTrack = false;
		}
		while (firstTrack && elapsed >= nextBeat) {
			const uint index = shown % ARRAYSIZE(order), side = shown % 2;
			SWAP(order[index], order[index + randomVariant(ARRAYSIZE(order) - index)]);
			frames[side] = order[index];
			const Common::Rect bounds = portraits.bounds(frames[side]);
			positions[side] = Common::Point(side ? 712 : 312 - bounds.right,
				kRunawayViewportTop + 32 + randomVariant(MAX(1, 536 - bounds.bottom)));
			++shown;
			nextBeat += shown < ARRAYSIZE(beats) ? beats[shown] : 1000;
		}
		_screen.clear();
		RunawayCredits::drawRoll(_screen, roll, scroll);
		for (uint i = 0; firstTrack && i < MIN(2U, shown); ++i)
			portraits.draw(_screen, positions[i], frames[i]);
		present(_screen);
		_system->delayMillis(10);
	}
	return true;
}

bool RunawayEngine::playPreviously() {
	// Each speech sample spans several panels. The last panel of a page
	// can already be turning while Brian starts the next part of his story.
	struct Page { uint16 last[10]; byte divisor; };
	static const Page pages[] = {
		{{11, 24, 37, 50}, 4}, {{63, 74, 88}, 3},
		{{100, 115, 145, 181}, 3}, {{192, 204, 217, 233, 241}, 5},
		{{256, 269, 285, 326}, 3}, {{337, 351, 362}, 3}, {{376, 387, 400}, 3},
		{{415, 430, 482}, 2}, {{491, 504, 518, 531, 542, 555, 569, 584, 596, 609}, 15}
	};
	RunawayVideo video;
	if (!video.load("DATAVT00.000") || video.frameCount() < 609)
		return false;
	const Common::Rect view(0, kRunawayViewportTop, kRunawayScreenWidth, kRunawayViewportTop + kRunawayViewportHeight);
	SoundChannel music, voice, effect;
	_audio.playMenuSample(95, Audio::Mixer::kMusicSoundType, music, 128);
	_screen.clear();
	video.draw(_screen, view);
	present(_screen);
	uint first = 0, page = 0, panel = 0, hold = 0;
	uint32 next = _system->getMillis() + 2000;
	while (!skipPresentation()) {
		const uint32 now = _system->getMillis();
		if ((int32)(now - next) < 0) {
			_system->delayMillis(10);
			continue;
		}
		if (page == ARRAYSIZE(pages))
			return true;
		const Page &p = pages[page];
		if (!panel) {
			const uint duration = _audio.playMenuSample(80 + page, Audio::Mixer::kSpeechSoundType, voice, 255);
			hold = duration / p.divisor;
		}
		const uint last = p.last[panel] - 1;
		_audio.playMenuSample(first == 145 || first == 285 || first == 430 ? 94 : 89 + randomVariant(5),
			Audio::Mixer::kSFXSoundType, effect, 160);
		const uint32 start = now;
		uint frame = first;
		do {
			frame = MIN(last, first + video.frameAtTime(_system->getMillis() - start));
			if (!video.decodeToFrame(frame))
				return false;
			video.draw(_screen, view);
			present(_screen);
			if (skipPresentation())
				return true;
			_system->delayMillis(10);
		} while (frame < last);
		next = _system->getMillis() + hold;
		first = last + 1;
		if (++panel == ARRAYSIZE(p.last) || !p.last[panel]) {
			// The longer page turns fill the pause after the last spoken panel.
			if (page == 2 || page == 4 || page == 7)
				next -= hold;
			panel = 0;
			if (++page == ARRAYSIZE(pages))
				next += 5000;
		}
	}
	return true;
}

bool RunawayEngine::playMenuPresentation(RunawayMenu::Command command) {
	_inMovie = true;
	const bool visible = CursorMan.showMouse(false);
	const bool ok = command == RunawayMenu::kPreviously ? playPreviously() : playCredits();
	CursorMan.showMouse(visible);
	_inMovie = false;
	return ok;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
