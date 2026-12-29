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

#include "common/system.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const char *RunawayEngine::soundBank() const {
	switch (_bank) {
	case 1: return "RESOURCE.S01";
	case 3: return "RESOURCE.S03";
	case 5: return "RESOURCE.S05";
	case 6: return "RESOURCE.S06";
	case 7: return "RESOURCE.S07";
	default: return "RESOURCE.S02";
	}
}

void RunawayEngine::playFootstep() {
	_audio.play("RESOURCE.S00", 20 + _random.getRandomNumber(3), Audio::Mixer::kSFXSoundType, _footstep, 155);
}

void RunawayEngine::playEffect(uint sample) {
	_audio.play(soundBank(), sample, Audio::Mixer::kSFXSoundType, _effect, 190);
}

void RunawayEngine::playMusicCue(uint sample) {
	_audio.play(soundBank(), sample, Audio::Mixer::kMusicSoundType, _musicCue, 190);
}

void RunawayEngine::stopRoomAudio() {
	_music.stop();
	for (SoundChannel &channel : _ambience)
		channel.stop();
	_footstep.stop();
	_effect.stop();
	_musicCue.stop();
	_ambientVoice.stop();
}

void RunawayEngine::updateAmbience() {
	if (isCemeteryExterior(_state.room) || isChapter3(_state.room)) {
		const byte volume = isChapter3(_state.room) && !isCabinExterior(_state.room) ? 35 : kCemeteryVolume;
		for (uint i = 0; i < ARRAYSIZE(_ambience); ++i) {
			if (!_ambience[i].isPlaying()) {
				const Common::Point pan(i ? 1 : -1, 0);
				_audio.play(soundBank(), i, Audio::Mixer::kSFXSoundType, _ambience[i], volume, true, 0, &pan);
			}
		}
		if (_state.room == kCryptExterior)
			_audio.play(soundBank(), 70, Audio::Mixer::kSFXSoundType, _ambientVoice, 75, true);
		if (_state.room == kGallery || _state.room == kCrack || _state.room == kCemeteryEntrance)
			_audio.play(soundBank(), 40, Audio::Mixer::kSFXSoundType, _ambientVoice, _state.room == kCrack ? 40 : 75, true);
		if (_state.room == kCemeteryEntrance && !_state.flags[kLuanneLeft]) {
			_audio.play(soundBank(), 19, Audio::Mixer::kMusicSoundType, _music, 90, true);
			_audio.play(soundBank(), 20, Audio::Mixer::kMusicSoundType, _musicCue, 75, true);
		}
		return;
	}
	if (_state.room == kChapel || _state.room == kWorkshop) {
		const uint sample = _state.room == kChapel ? 13 : _state.flags[kLuanneLeft] ? 21 : 18;
		_audio.play(soundBank(), 1, Audio::Mixer::kSFXSoundType, _ambience[1], 40, true);
		_audio.play(soundBank(), sample, Audio::Mixer::kMusicSoundType, _music, 90, true);
		return;
	}
	if (isChapter1(_state.room)) {
		// The vault and crypt share the same two looping instrumental tracks.
		const bool chamber = _state.room == kUrnChamber;
		const uint sample = chamber ? 8 : _state.room == kBasement ? 10 : 6;
		_audio.play(soundBank(), 4, Audio::Mixer::kMusicSoundType, _ambience[0], chamber ? 45 : 85, true);
		_audio.play(soundBank(), 5, Audio::Mixer::kMusicSoundType, _ambience[1], chamber ? 40 : 70, true);
		_audio.play(soundBank(), sample, Audio::Mixer::kMusicSoundType, _music, 90, chamber);
		_audio.play(soundBank(), sample + 1, Audio::Mixer::kMusicSoundType, _musicCue, 75);
		return;
	}
	if (!_demo && _state.room == kBedroom) {
		_audio.play(soundBank(), 1, Audio::Mixer::kSFXSoundType, _ambience[0], 95, true);
		_audio.play(soundBank(), 0, Audio::Mixer::kSFXSoundType, _ambience[1], 70, true);
	} else if (_state.room == kTreatment || _state.room == kGrille) {
		_audio.play(soundBank(), _state.room == kTreatment ? 4 : 18, Audio::Mixer::kSFXSoundType, _ambience[0], kTreatmentVolume, true);
	} else if (_state.room == kKurgan || _state.room == kIncinerator || _state.room == kBars) {
		_audio.play(soundBank(), 2, Audio::Mixer::kSFXSoundType, _ambience[0], 95, true);
		if (_state.room != kIncinerator)
			_audio.play(soundBank(), 3, Audio::Mixer::kSFXSoundType, _ambience[1], 110, true);
	} else if (_state.room == kCorridor && _state.flags[kChuckState] == 1) {
		_audio.play(soundBank(), 49, Audio::Mixer::kSFXSoundType, _ambience[0], 85, true);
	} else if (_state.room == kRecreation && _state.flags[kGaveMint] && _state.flags[kHospitalPhase] != kMedicated) {
		_audio.play(soundBank(), 129, Audio::Mixer::kSFXSoundType, _ambience[0], 80, true);
	}
	// The same two loops continue on either side of the tent entrance.
	if (_state.room == kCamp || _state.room == kTent) {
		const byte volume = _state.room == kCamp ? 128 : 89;
		for (uint i = 0; i < ARRAYSIZE(_ambience); ++i) {
			if (_ambience[i].isPlaying()) {
				_ambience[i].setVolume(volume);
			} else {
				const Common::Point pan(i ? 1 : -1, 0);
				_audio.play(soundBank(), i, Audio::Mixer::kSFXSoundType, _ambience[i], volume, true, UINT32_MAX, &pan);
			}
		}
	} else if (_state.room == kRooftop) {
		_audio.play(soundBank(), 0, Audio::Mixer::kSFXSoundType, _ambience[0], 128, true);
		_audio.play(soundBank(), 1, Audio::Mixer::kSFXSoundType, _ambience[1], 128, true);
	} else if (isAlleyExterior(_state.room) && !_ambience[0].isPlaying()) {
		_audio.play(soundBank(), 0, Audio::Mixer::kSFXSoundType, _ambience[0], 128, true);
	} else if (_state.room == kIroningRoom && _state.flags[kWindowOpen]) {
		_audio.play(soundBank(), 0, Audio::Mixer::kSFXSoundType, _ambience[0], 51, true);
	}
}

void RunawayEngine::updateMusic() {
	if (_musicCue.isPlaying() || _music.isPlaying() || (_state.room == kBedroom && _animation == 16))
		return;
	uint sample;
	if (isCemeteryExterior(_state.room)) {
		const bool exterior = _state.room == kCryptExterior;
		if (_bank != 1 || (exterior && !_state.flags[kMetAgatha]))
			return;
		static const byte tracks[] = {2, 14, 15, 16};
		static const byte atlasTracks[] = {2, 14, 15, 17, 17};
		sample = exterior ? atlasTracks[_random.getRandomNumber(4)] : tracks[_random.getRandomNumber(3)];
		// The first theme is stored as a pair of mono streams.
		if (sample == 2) {
			const Common::Point left(-1, 0), right(1, 0);
			_audio.play(soundBank(), 2, Audio::Mixer::kMusicSoundType, _music, 100, false, 0, &left);
			_audio.play(soundBank(), 3, Audio::Mixer::kMusicSoundType, _musicCue, 100, false, 0, &right);
		} else {
			_audio.play(soundBank(), sample, Audio::Mixer::kMusicSoundType, _music, 100);
		}
		return;
	}
	if (isChapter3(_state.room)) {
		if (_state.room == kPhoneCall || _state.room == kBennett)
			return;
		if (_state.room == kSheriff)
			sample = 15 + _random.getRandomBit();
		else
			sample = (isCabinExterior(_state.room) ? 8 : 5) + _random.getRandomNumber(2);
		_audio.play(soundBank(), sample, Audio::Mixer::kMusicSoundType, _music, 100);
		return;
	}
	if (_state.room == kCorridor || _state.room == kRecreation || _state.room == kTelevision) {
		static const byte tracks[] = {5, 6, 19};
		sample = tracks[_random.getRandomNumber(ARRAYSIZE(tracks) - 1)];
	} else if (_state.room == kTreatment) {
		sample = 200 + _random.getRandomBit();
	} else if (_state.room == kGrille) {
		sample = 28 + _random.getRandomBit();
	} else if (_state.flags[kHospitalPhase] && (_state.room == kKurgan || _state.room == kIncinerator)) {
		static const byte tracks[] = {24, 26, 27, 10};
		sample = tracks[_random.getRandomNumber(ARRAYSIZE(tracks) - 1)];
	} else if (_state.room == kCasino && !_demo) {
		sample = 11;
	} else if (_state.room == kPalmer) {
		sample = _state.flags[kHospitalPhase] == kMedicated ? 51 : 50;
	} else if (_state.room == kBedroom) {
		sample = 8 + _random.getRandomNumber(1);
	} else if (isAlleyExterior(_state.room)) {
		sample = 5 + _random.getRandomNumber(2);
	} else if (_state.room == kFinnegan) {
		sample = 8 + _random.getRandomBit();
	} else if (_state.room == kLaundry) {
		sample = 10;
	} else if (_state.room == kRooftop) {
		sample = 11 + _random.getRandomBit();
	} else if (_state.room == kTent || _state.room == kCamp) {
		sample = 10;
	} else if (_state.room == kIroningRoom) {
		sample = 5;
	} else {
		return;
	}
	_audio.play(soundBank(), sample, Audio::Mixer::kMusicSoundType, _music, 100, !_demo);
}

void RunawayEngine::animationSound(uint chunk, uint frame, bool reverse) {
	if (_state.room == kBasement) {
		if ((chunk == 15 || chunk == 16) && (frame == 6 || frame == 13 || frame == 21 || frame == 27 || frame == 33 || frame == 36))
			playFootstep();
		if ((chunk == 17 || chunk == 18) && (frame == 6 || frame == 11 || frame == 17 || frame == 23 || frame == 30))
			playFootstep();
		return;
	}
	if (_state.room == kAlley && chunk == 13 && frame == 9)
		playEffect(reverse ? 46 : 45);
	if (_state.room == kScaffold && chunk == 12 && (frame == (reverse ? 47 : 50) || frame == (reverse ? 73 : 79)))
		playFootstep();
	if (_state.room == kLaundry && chunk == 12 && frame == (reverse ? 51 : 1))
		playEffect(81);
	if (_state.room == kLaundry && chunk == 16 && frame == 4 && reverse)
		playEffect(82);
	if (_state.room == kGoldenChicken && chunk == 4 && (frame == 55 || frame == 95))
		playEffect((frame == 55 ? 105 : 107) + _random.getRandomBit());
	if (_state.room == kLadder && chunk == 6 &&
			(frame == 7 || frame == 10 || frame == 13 || frame == 16 || frame == 21 ||
			 frame == 24 || frame == 29 || frame == 32 || frame == 36 || frame == 43))
		_audio.play("RESOURCE.S00", 44 + _random.getRandomNumber(3), Audio::Mixer::kSFXSoundType, _footstep, 155);
	if (_state.room == kTent && chunk == 9 && frame == 15)
		playEffect(reverse ? 31 : 30);
	if (_state.room == kPhoneCall && chunk == 4) {
		if (frame == 192)
			playEffect(65);
		else if (frame == 148 || (frame >= 153 && frame <= 185 && (frame - 153) % 4 == 0))
			playEffect(66 + _random.getRandomNumber(3));
		return;
	}
	if (_state.room == kCabinInterior) {
		if ((chunk == 11 && reverse && frame == 2) || (chunk == 30 && frame == 5))
			playFootstep();
		if (chunk == 32 && frame == 53)
			playEffect(26 + _random.getRandomBit());
	}
	if (reverse && _state.room == kConstruction && chunk == 8) {
		if (frame == 125 || frame == 100)
			playEffect(frame == 125 ? 32 : 33);
		if (frame == 108 || frame == 92 || frame == 89)
			playFootstep();
	}
	if (reverse && _state.room == kRooftop && chunk == 5) {
		if (frame == 18 || frame == 16 || frame == 12)
			playEffect(frame == 18 ? 67 : frame == 16 ? 68 : 69);
	}
	if (reverse && _state.room == kLadder && chunk == 17) {
		if (frame == 25)
			playEffect(70);
		if (frame == 4)
			playFootstep();
	}
	if (_state.room == kTent && ((chunk == 11 && reverse && frame == 1) ||
			(chunk == 12 && !reverse && frame == 3) || (chunk == 9 && frame == (reverse ? 0U : 5U))))
		playFootstep();
	if (reverse && _state.room == kIroningRoom && chunk == 21 && frame == 17)
		playEffect(11);
	if (reverse && _state.room == kIroningRoom && chunk == 32 && frame == 6)
		playEffect(20);
	if (reverse && _state.room == kIroningRoom && chunk == 14 && (frame == 62 || frame == 20))
		playEffect(frame == 62 ? 19 : 20);
	if (_state.room == kAwning && chunk == 3 && (frame == 4 || frame == 14 || frame == 40 ||
			frame == 50 || frame == 55 || frame == 61 || frame == 64 || frame == 104 ||
			frame == 109 || frame == 113 || frame == 116))
		playFootstep();
	if (reverse) {
		if (_state.room == kCabinBathroom && chunk == 6 && frame == 6)
			playEffect(43);
		if (_state.room == kGallery && chunk == 15 && frame == 6)
			playEffect(81);
		if (_state.room == kChapel) {
			if ((chunk == 10 && frame == 11) || (chunk == 14 && frame == 1))
				playEffect(99);
			if (chunk == 8 && frame == 27)
				playFootstep();
		}
		if (_state.room == kWorkshop && chunk == 16) {
			if (frame == 34)
				playEffect(102);
			if (frame == 3 || !frame)
				playFootstep();
		}
		if (_state.room == kTent && chunk == 9 && frame == 7)
			playEffect(32);
		if (_state.room == kTent && chunk == 12 && (frame == 10 || frame == 39))
			playEffect(frame == 10 ? 35 : 37);
		if (_state.room == kCasino && chunk == 15 && frame == 36)
			playFootstep();
		if (_state.room == kRecreation && chunk == 26) {
			if (frame == 59 || frame == 29)
				playEffect(frame == 59 ? 77 : 78);
			if (frame == 47 || frame == 42 || frame == 37 || frame == 32 || frame == 2)
				playFootstep();
		}
		if (_state.room == kIroningRoom && chunk == 19 && frame == 9)
			playEffect(18);
		return;
	}
	struct SoundCue {
		SceneId room;
		byte animation, frame, sound;
	};
	// A zero sample selects one of the walking sounds from the common bank.
	static const SoundCue sounds[] = {
		{kCemeteryPath, 11, 5, 0}, {kCemeteryPath, 11, 12, 0}, {kCemeteryPath, 11, 18, 0},
		{kCemeteryPath, 12, 4, 0}, {kCemeteryPath, 12, 10, 0}, {kCemeteryPath, 12, 17, 0}, {kCemeteryPath, 12, 21, 0},
		{kGallery, 11, 6, 85}, {kGallery, 11, 11, 85}, {kGallery, 11, 17, 85},
		{kGallery, 12, 7, 0}, {kGallery, 12, 12, 0}, {kGallery, 12, 18, 0}, {kGallery, 12, 22, 0},
		{kGallery, 13, 5, 0}, {kGallery, 13, 11, 0}, {kGallery, 13, 16, 0},
		{kGallery, 15, 5, 80}, {kGallery, 17, 12, 87}, {kGallery, 17, 46, 88},
		{kChapel, 7, 5, 0}, {kChapel, 7, 12, 95}, {kChapel, 7, 18, 0}, {kChapel, 7, 35, 93},
		{kChapel, 7, 43, 94}, {kChapel, 7, 60, 91}, {kChapel, 7, 71, 0},
		{kChapel, 8, 11, 97}, {kChapel, 8, 17, 98}, {kChapel, 8, 31, 0},
		{kChapel, 10, 12, 99}, {kChapel, 14, 8, 99}, {kChapel, 16, 10, 96},
		{kChapel, 16, 45, 90}, {kChapel, 16, 83, 92}, {kChapel, 16, 105, 61}, {kChapel, 16, 116, 62},
		{kWorkshop, 5, 7, 111}, {kWorkshop, 10, 3, 0}, {kWorkshop, 10, 10, 100}, {kWorkshop, 10, 18, 0},
		{kWorkshop, 13, 13, 0}, {kWorkshop, 13, 24, 107}, {kWorkshop, 13, 30, 0},
		{kWorkshop, 16, 12, 0}, {kWorkshop, 16, 38, 101}, {kWorkshop, 16, 57, 102},
		{kWorkshop, 16, 67, 101}, {kWorkshop, 16, 79, 103}, {kWorkshop, 16, 84, 104}, {kWorkshop, 16, 113, 106},
		{kCryptExterior, 12, 55, 0}, {kCryptExterior, 12, 64, 72}, {kCryptExterior, 12, 71, 73},
		{kCryptExterior, 12, 79, 74}, {kCryptExterior, 12, 92, 74}, {kCryptExterior, 12, 112, 75},
		{kCryptExterior, 12, 117, 77}, {kCryptExterior, 12, 157, 76}, {kCryptExterior, 12, 162, 78},
		{kCryptExterior, 12, 179, 79},
		{kCrypt, 8, 6, 0}, {kCrypt, 8, 12, 0}, {kCrypt, 8, 17, 0},
		{kCrypt, 9, 2, 0}, {kCrypt, 9, 10, 0}, {kCrypt, 9, 16, 0}, {kCrypt, 9, 21, 0},
		{kUrnChamber, 6, 3, 0}, {kUrnChamber, 6, 14, 120}, {kUrnChamber, 6, 20, 0},
		{kUrnChamber, 6, 33, 0}, {kUrnChamber, 6, 43, 0}, {kUrnChamber, 6, 50, 0},
		{kUrnChamber, 6, 54, 0}, {kUrnChamber, 6, 55, 121}, {kUrnChamber, 6, 65, 0},
		{kUrnChamber, 6, 75, 0}, {kUrnChamber, 6, 81, 0}, {kUrnChamber, 6, 84, 0},
		{kUrnChamber, 7, 5, 0}, {kUrnChamber, 7, 12, 124}, {kUrnChamber, 7, 15, 122},
		{kUrnChamber, 7, 31, 123},
		{kTreatment, 14, 1, 0}, {kTreatment, 14, 6, 0}, {kTreatment, 14, 10, 0},
		{kTreatment, 15, 15, 0}, {kTreatment, 15, 21, 0}, {kTreatment, 15, 27, 0},
		{kTreatment, 16, 6, 0}, {kTreatment, 16, 14, 0}, {kTreatment, 16, 21, 0}, {kTreatment, 16, 27, 0},
		{kTreatment, 16, 28, 150},
		{kTreatment, 18, 35, 151},
		{kTreatment, 19, 7, 153}, {kTreatment, 19, 14, 154}, {kTreatment, 19, 35, 0}, {kTreatment, 19, 36, 155},
		{kTreatment, 19, 46, 0}, {kTreatment, 19, 48, 156}, {kTreatment, 19, 64, 0}, {kTreatment, 19, 76, 157},
		{kTreatment, 19, 91, 0}, {kTreatment, 19, 98, 0},
		{kTreatment, 21, 43, 0}, {kTreatment, 21, 46, 158}, {kTreatment, 21, 58, 0}, {kTreatment, 21, 61, 159},
		{kTreatment, 21, 63, 161}, {kTreatment, 21, 65, 0}, {kTreatment, 21, 77, 162}, {kTreatment, 21, 78, 160},
		{kTreatment, 21, 85, 163}, {kTreatment, 21, 88, 0}, {kTreatment, 21, 101, 0}, {kTreatment, 21, 122, 164},
		{kTreatment, 21, 142, 165}, {kTreatment, 21, 148, 0}, {kTreatment, 21, 159, 0}, {kTreatment, 21, 170, 0},
		{kTreatment, 21, 178, 0}, {kTreatment, 21, 185, 0}, {kTreatment, 21, 192, 0},
		{kTreatment, 23, 3, 0}, {kTreatment, 23, 28, 0}, {kTreatment, 23, 33, 0},
		{kTreatment, 24, 18, 166}, {kTreatment, 24, 71, 0},
		{kCorridor, 4, 7, 77}, {kCorridor, 4, 13, 0}, {kCorridor, 4, 19, 0},
		{kCorridor, 6, 4, 78}, {kCorridor, 6, 6, 0},
		{kCorridor, 8, 3, 0}, {kCorridor, 8, 8, 0}, {kCorridor, 8, 9, 79},
		{kCorridor, 8, 13, 0}, {kCorridor, 8, 18, 0}, {kCorridor, 8, 20, 77},
		{kCorridor, 8, 26, 0}, {kCorridor, 8, 28, 78}, {kCorridor, 8, 37, 0},
		{kCorridor, 8, 42, 0}, {kCorridor, 8, 47, 0},
		{kCorridor, 15, 7, 77}, {kCorridor, 15, 13, 0}, {kCorridor, 15, 20, 0},
		{kCorridor, 15, 25, 0}, {kCorridor, 17, 4, 78}, {kCorridor, 17, 6, 0},
		{kCorridor, 10, 4, 78}, {kCorridor, 10, 6, 0}, {kCorridor, 10, 11, 0},
		{kCorridor, 23, 41, 79}, {kCorridor, 23, 52, 77}, {kCorridor, 23, 58, 0},
		{kCorridor, 23, 69, 0}, {kCorridor, 41, 8, 89},
		{kCorridor, 43, 12, 83}, {kCorridor, 43, 23, 80}, {kCorridor, 43, 93, 84},
		{kCorridor, 43, 101, 81}, {kCorridor, 43, 118, 82},
		{kCorridor, 46, 7, 87}, {kCorridor, 46, 37, 88},
		{kCasino, 11, 7, 0}, {kCasino, 11, 9, 79}, {kCasino, 11, 20, 0}, {kCasino, 11, 25, 0}, {kCasino, 11, 30, 0},
		{kCasino, 12, 6, 78}, {kCasino, 12, 8, 0}, {kCasino, 13, 11, 96},
		{kCasino, 13, 17, 97}, {kCasino, 13, 22, 96}, {kCasino, 13, 32, 100},
		{kCasino, 13, 39, 0}, {kCasino, 14, 1, 96}, {kCasino, 14, 4, 101}, {kCasino, 14, 10, 97},
		{kCasino, 14, 18, 0}, {kCasino, 14, 19, 0},
		{kCasino, 15, 6, 0}, {kCasino, 15, 7, 78}, {kCasino, 15, 12, 0},
		{kCasino, 16, 10, 102}, {kCasino, 16, 17, 0}, {kCasino, 16, 23, 0}, {kCasino, 18, 12, 105}, {kCasino, 19, 3, 104},
		{kKurgan, 8, 11, 0}, {kKurgan, 8, 18, 0}, {kKurgan, 8, 24, 0},
		{kKurgan, 9, 5, 0}, {kKurgan, 9, 14, 0}, {kKurgan, 9, 18, 0}, {kKurgan, 9, 25, 0},
		{kKurgan, 9, 31, 0},
		{kKurgan, 13, 3, 132}, {kKurgan, 13, 53, 133}, {kKurgan, 13, 56, 130}, {kKurgan, 13, 67, 131},
		{kKurgan, 14, 6, 0}, {kKurgan, 14, 32, 0}, {kKurgan, 14, 44, 0}, {kKurgan, 14, 47, 134},
		{kKurgan, 14, 50, 135}, {kKurgan, 14, 87, 0}, {kKurgan, 14, 100, 136}, {kKurgan, 14, 117, 138},
		{kKurgan, 14, 152, 137},
		{kKurgan, 11, 1, 0}, {kKurgan, 11, 5, 0}, {kKurgan, 11, 8, 0}, {kKurgan, 11, 11, 0},
		{kIncinerator, 14, 5, 0}, {kIncinerator, 14, 11, 0}, {kIncinerator, 14, 30, 0},
		{kIncinerator, 14, 41, 0}, {kIncinerator, 14, 100, 0}, {kIncinerator, 14, 107, 0},
		{kIncinerator, 14, 114, 0}, {kIncinerator, 14, 120, 0}, {kIncinerator, 14, 127, 0},
		{kIncinerator, 14, 133, 0}, {kIncinerator, 14, 138, 0}, {kIncinerator, 14, 145, 0},
		{kIncinerator, 14, 151, 0}, {kIncinerator, 15, 1, 0}, {kIncinerator, 15, 5, 0},
		{kIncinerator, 15, 8, 0}, {kIncinerator, 15, 11, 0}, {kIncinerator, 16, 1, 0}, {kIncinerator, 16, 5, 0},
		{kIncinerator, 18, 8, 145}, {kIncinerator, 18, 49, 146}, {kIncinerator, 18, 69, 0}, {kIncinerator, 18, 70, 148},
		{kIncinerator, 18, 74, 0}, {kIncinerator, 18, 80, 146}, {kIncinerator, 18, 87, 147}, {kIncinerator, 18, 134, 145},
		{kIncinerator, 18, 147, 0}, {kIncinerator, 18, 163, 0},
		{kBars, 4, 100, 140},
		{kGabbo, 3, 97, 0}, {kGabbo, 3, 107, 0}, {kGabbo, 3, 114, 0},
		{kGabbo, 5, 104, 0}, {kGabbo, 5, 109, 0}, {kGabbo, 5, 115, 0}, {kGabbo, 7, 122, 0},
		{kRecreation, 11, 44, 125}, {kRecreation, 11, 45, 126}, {kRecreation, 11, 71, 127},
		{kRecreation, 11, 139, 125}, {kRecreation, 11, 140, 126}, {kRecreation, 11, 163, 127},
		{kRecreation, 12, 107, 0}, {kRecreation, 12, 117, 116}, {kRecreation, 12, 120, 117},
		{kRecreation, 12, 143, 118}, {kRecreation, 12, 187, 121}, {kRecreation, 12, 194, 122},
		{kRecreation, 12, 201, 123}, {kRecreation, 12, 218, 124},
		{kRecreation, 23, 9, 0}, {kRecreation, 23, 15, 125}, {kRecreation, 23, 23, 0},
		{kRecreation, 20, 7, 112}, {kRecreation, 20, 17, 113}, {kRecreation, 20, 40, 114},
		{kRecreation, 26, 6, 0}, {kRecreation, 26, 25, 115}, {kRecreation, 26, 30, 77},
		{kRecreation, 26, 38, 0}, {kRecreation, 26, 43, 0}, {kRecreation, 26, 48, 0},
		{kRecreation, 26, 53, 0}, {kRecreation, 26, 58, 0},
		{kTelevision, 5, 4, 38}, {kTelevision, 5, 124, 39},
		{kBedroom, 7, 7, 77}, {kBedroom, 7, 11, 0}, {kBedroom, 7, 19, 0},
		{kBedroom, 7, 22, 0}, {kBedroom, 8, 4, 78}, {kBedroom, 8, 5, 0},
		{kBedroom, 8, 11, 0}, {kBedroom, 8, 15, 0}, {kBedroom, 12, 5, 0},
		{kBedroom, 13, 10, 0}, {kBedroom, 13, 20, 95}, {kBedroom, 14, 9, 96},
		{kBedroom, 14, 16, 97}, {kBedroom, 14, 25, 98}, {kBedroom, 14, 54, 97},
		{kBedroom, 14, 55, 96}, {kBedroom, 14, 82, 96}, {kBedroom, 14, 85, 97},
		{kBedroom, 15, 1, 0}, {kBedroom, 15, 2, 0},
		{kOffice, 6, 54, 174}, {kOffice, 6, 75, 175},
		{kOffice, 6, 115, 0}, {kOffice, 6, 122, 185}, {kOffice, 6, 124, 0}, {kOffice, 6, 129, 0},
		{kOffice, 8, 1, 0}, {kOffice, 8, 2, 0}, {kOffice, 8, 9, 0}, {kOffice, 8, 10, 171},
		{kOffice, 8, 12, 0}, {kOffice, 8, 23, 0}, {kOffice, 8, 28, 0}, {kOffice, 8, 32, 0},
		{kOffice, 8, 36, 0}, {kOffice, 8, 74, 176},
		{kGrille, 4, 1, 0}, {kGrille, 4, 7, 0}, {kGrille, 4, 12, 0}, {kGrille, 4, 20, 0},
		{kGrille, 4, 27, 0}, {kGrille, 4, 33, 0},
		{kCabinExterior, 15, 6, 0}, {kCabinExterior, 15, 11, 0}, {kCabinExterior, 15, 16, 0}, {kCabinExterior, 15, 23, 0},
		{kCabinExterior, 16, 5, 0}, {kCabinExterior, 16, 12, 0}, {kCabinExterior, 16, 18, 0},
		{kCabinExterior, 17, 129, 0}, {kCabinExterior, 17, 131, 0},
		{kCabinExterior, 19, 44, 0}, {kCabinExterior, 19, 53, 0}, {kCabinExterior, 19, 58, 0},
		{kCabinBedroom, 7, 6, 0}, {kCabinBedroom, 7, 12, 0}, {kCabinBedroom, 7, 18, 0}, {kCabinBedroom, 7, 24, 0},
		{kCabinBedroom, 7, 30, 0}, {kCabinBedroom, 7, 36, 0}, {kCabinBedroom, 7, 42, 0}, {kCabinBedroom, 7, 48, 0},
		{kCabinBedroom, 7, 54, 0}, {kCabinBedroom, 7, 60, 0},
		{kCabinBedroom, 8, 16, 0}, {kCabinBedroom, 8, 20, 0}, {kCabinBedroom, 8, 25, 0}, {kCabinBedroom, 8, 30, 0},
		{kCabinBedroom, 8, 35, 0}, {kCabinBedroom, 8, 43, 0}, {kCabinBedroom, 8, 50, 0}, {kCabinBedroom, 8, 56, 0},
		{kCabinBedroom, 8, 61, 0}, {kCabinBedroom, 8, 67, 0}, {kCabinBedroom, 8, 72, 0}, {kCabinBedroom, 8, 78, 0},
		{kCabinBedroom, 10, 16, 75}, {kCabinBedroom, 10, 32, 76}, {kCabinBedroom, 10, 44, 77}, {kCabinBedroom, 10, 96, 78},
		{kCabinBedroom, 10, 106, 79}, {kCabinBedroom, 10, 127, 72}, {kCabinBedroom, 10, 134, 74}, {kCabinBedroom, 10, 155, 0},
		{kCabinBedroom, 10, 156, 73}, {kCabinBedroom, 10, 164, 0},
		{kCabinBathroom, 6, 10, 42},
		{kCabinBathroom, 8, 5, 0},
		{kCabinBathroom, 10, 5, 0},
		{kCabinBathroom, 12, 32, 0}, {kCabinBathroom, 12, 41, 0}, {kCabinBathroom, 12, 47, 0},
		{kBennett, 8, 10, 31},
		{kBackPorch, 8, 6, 0}, {kBackPorch, 8, 11, 0}, {kBackPorch, 8, 16, 0}, {kBackPorch, 8, 18, 0},
		{kBackPorch, 10, 6, 0}, {kBackPorch, 10, 13, 0}, {kBackPorch, 10, 18, 0},
		{kBackPorch, 12, 4, 23},
		{kBackPorch, 13, 5, 22}, {kBackPorch, 13, 12, 0}, {kBackPorch, 13, 17, 0},
		{kBackPorch, 15, 30, 51}, {kBackPorch, 15, 39, 50},
		{kBackPorch, 18, 12, 55},
		{kBackPorch, 19, 7, 56},
		{kBackPorch, 21, 14, 52}, {kBackPorch, 21, 17, 53}, {kBackPorch, 21, 23, 54}, {kBackPorch, 21, 38, 51},
		{kBackPorch, 23, 16, 57},
		{kBackPorch, 25, 46, 58},
		{kSheriff, 2, 34, 46}, {kSheriff, 2, 61, 47},
		{kCabinInterior, 11, 8, 0},
		{kCabinInterior, 12, 81, 30},
		{kCabinInterior, 13, 4, 0}, {kCabinInterior, 13, 9, 0}, {kCabinInterior, 13, 14, 29}, {kCabinInterior, 13, 21, 0},
		{kCabinInterior, 13, 26, 0},
		{kCabinInterior, 16, 6, 0}, {kCabinInterior, 16, 12, 0}, {kCabinInterior, 16, 18, 0}, {kCabinInterior, 16, 22, 0},
		{kCabinInterior, 17, 5, 0}, {kCabinInterior, 17, 11, 0}, {kCabinInterior, 17, 16, 0}, {kCabinInterior, 17, 22, 0},
		{kCabinInterior, 17, 28, 0}, {kCabinInterior, 17, 33, 0}, {kCabinInterior, 17, 40, 0},
		{kCabinInterior, 18, 10, 32}, {kCabinInterior, 18, 20, 39}, {kCabinInterior, 18, 50, 33}, {kCabinInterior, 18, 63, 0},
		{kCabinInterior, 18, 69, 0},
		{kCabinInterior, 20, 3, 34}, {kCabinInterior, 20, 46, 0}, {kCabinInterior, 20, 47, 35}, {kCabinInterior, 20, 56, 0},
		{kCabinInterior, 20, 62, 0}, {kCabinInterior, 20, 68, 0}, {kCabinInterior, 20, 74, 0},
		{kCabinInterior, 21, 2, 36}, {kCabinInterior, 21, 60, 37},
		{kCabinInterior, 23, 0, 38},
		{kCabinInterior, 26, 2, 0}, {kCabinInterior, 26, 5, 23},
		{kCabinInterior, 27, 5, 20}, {kCabinInterior, 27, 10, 0},
		{kCabinInterior, 28, 5, 21},
		{kCabinInterior, 30, 5, 22}, {kCabinInterior, 30, 12, 0},
		{kCabinInterior, 32, 4, 0}, {kCabinInterior, 32, 10, 0}, {kCabinInterior, 32, 16, 0}, {kCabinInterior, 32, 26, 24},
		{kCabinInterior, 32, 39, 25}, {kCabinInterior, 32, 70, 28}, {kCabinInterior, 32, 78, 0}, {kCabinInterior, 32, 82, 0},
		{kScaffold, 9, 5, 0}, {kScaffold, 9, 7, 22}, {kScaffold, 9, 16, 0},
		{kScaffold, 9, 42, 0}, {kScaffold, 9, 47, 0},
		{kScaffold, 8, 2, 23}, {kScaffold, 12, 150, 24},
		{kAlley, 9, 35, 54}, {kAlley, 9, 69, 0}, {kAlley, 9, 74, 0}, {kAlley, 9, 79, 55}, {kAlley, 9, 98, 0},
		{kAlley, 11, 53, 48}, {kAlley, 11, 65, 0}, {kAlley, 11, 78, 49}, {kAlley, 11, 90, 51},
		{kAlley, 11, 134, 50}, {kAlley, 11, 139, 51}, {kAlley, 11, 142, 0}, {kAlley, 11, 146, 0},
		{kAlley, 15, 6, 0}, {kAlley, 15, 15, 56},
		{kLadder, 7, 2, 0}, {kLadder, 7, 7, 0}, {kLadder, 7, 12, 0}, {kLadder, 7, 15, 0},
		{kLadder, 7, 19, 0}, {kLadder, 7, 23, 0}, {kLadder, 7, 27, 0}, {kLadder, 7, 30, 0},
		{kLadder, 7, 34, 0}, {kLadder, 7, 38, 0}, {kLadder, 7, 43, 0},
		{kLadder, 8, 103, 0}, {kLadder, 8, 128, 0}, {kLadder, 8, 135, 0}, {kLadder, 8, 141, 0},
		{kLadder, 8, 149, 0}, {kLadder, 8, 157, 0}, {kLadder, 8, 167, 0},
		{kLadder, 11, 1, 0}, {kLadder, 11, 7, 0}, {kLadder, 12, 10, 0}, {kLadder, 12, 16, 0},
		{kLadder, 12, 21, 0}, {kLadder, 12, 25, 0}, {kLadder, 12, 31, 0}, {kLadder, 12, 37, 0},
		{kLadder, 14, 5, 0}, {kLadder, 14, 7, 60}, {kLadder, 14, 15, 61}, {kLadder, 14, 22, 62},
		{kLadder, 14, 41, 63}, {kLadder, 14, 45, 60}, {kLadder, 14, 52, 61}, {kLadder, 14, 57, 60},
		{kLadder, 14, 69, 0}, {kLadder, 15, 13, 64}, {kLadder, 15, 16, 65},
		{kLadder, 16, 13, 64}, {kLadder, 16, 16, 65},
		{kLadder, 17, 11, 0}, {kLadder, 17, 13, 0}, {kLadder, 17, 24, 67}, {kLadder, 17, 26, 68}, {kLadder, 17, 30, 69},
		{kFinnegan, 10, 40, 0}, {kFinnegan, 10, 48, 0}, {kFinnegan, 13, 11, 75},
		{kFinnegan, 14, 6, 0}, {kFinnegan, 14, 8, 76},
		{kLaundry, 5, 9, 80}, {kLaundry, 5, 16, 0}, {kLaundry, 5, 40, 0}, {kLaundry, 5, 41, 0},
		{kLaundry, 6, 4, 0}, {kLaundry, 6, 5, 0}, {kLaundry, 7, 10, 0}, {kLaundry, 7, 17, 0},
		{kLaundry, 7, 30, 0}, {kLaundry, 7, 37, 0}, {kLaundry, 8, 5, 0}, {kLaundry, 9, 6, 35},
		{kLaundry, 9, 9, 35}, {kLaundry, 9, 20, 53}, {kLaundry, 10, 9, 80}, {kLaundry, 10, 40, 0},
		{kLaundry, 14, 3, 0}, {kLaundry, 14, 8, 0}, {kLaundry, 14, 14, 0}, {kLaundry, 14, 17, 0},
		{kLaundry, 15, 6, 0}, {kLaundry, 15, 12, 0}, {kLaundry, 15, 16, 0},
		{kLaundry, 16, 5, 55}, {kLaundry, 16, 18, 83}, {kLaundry, 16, 30, 55}, {kLaundry, 16, 31, 84},
		{kLaundry, 22, 1, 86}, {kLaundry, 22, 5, 87}, {kLaundry, 22, 13, 86}, {kLaundry, 22, 23, 88},
		{kLaundry, 24, 1, 85},
		{kLaundry, 26, 18, 0}, {kLaundry, 26, 60, 89}, {kLaundry, 26, 70, 0}, {kLaundry, 26, 71, 90},
		{kLaundry, 26, 75, 0}, {kLaundry, 26, 132, 0}, {kLaundry, 26, 138, 80},
		{kGoldenChicken, 4, 17, 0}, {kGoldenChicken, 4, 22, 0}, {kGoldenChicken, 4, 30, 0},
		{kGoldenChicken, 4, 35, 0}, {kGoldenChicken, 4, 107, 109}, {kGoldenChicken, 4, 110, 110},
		{kGoldenChicken, 4, 120, 111}, {kGoldenChicken, 4, 131, 110}, {kGoldenChicken, 4, 146, 109},
		{kGoldenChicken, 4, 180, 0}, {kGoldenChicken, 4, 186, 0}, {kGoldenChicken, 4, 191, 0},
		{kConstruction, 7, 18, 0}, {kConstruction, 7, 26, 0}, {kConstruction, 7, 40, 0}, {kConstruction, 7, 55, 0},
		{kConstruction, 7, 72, 0}, {kConstruction, 7, 81, 0}, {kConstruction, 7, 86, 0},
		{kConstruction, 8, 8, 0}, {kConstruction, 8, 15, 35}, {kConstruction, 8, 25, 0}, {kConstruction, 8, 30, 0},
		{kConstruction, 8, 46, 36}, {kConstruction, 8, 50, 37}, {kConstruction, 8, 68, 38}, {kConstruction, 8, 71, 39},
		{kConstruction, 8, 94, 0}, {kConstruction, 8, 99, 32}, {kConstruction, 8, 110, 0},
		{kConstruction, 8, 117, 34}, {kConstruction, 8, 126, 33}, {kConstruction, 8, 155, 30},
		{kConstruction, 13, 3, 0}, {kConstruction, 13, 10, 40}, {kConstruction, 13, 21, 0}, {kConstruction, 13, 33, 41},
		{kConstruction, 13, 34, 0}, {kConstruction, 13, 41, 41}, {kConstruction, 13, 49, 0}, {kConstruction, 13, 50, 41},
		{kConstruction, 13, 61, 0}, {kConstruction, 13, 62, 41}, {kConstruction, 13, 68, 0}, {kConstruction, 13, 70, 41},
		{kConstruction, 13, 77, 0}, {kConstruction, 13, 78, 41}, {kConstruction, 13, 88, 0}, {kConstruction, 13, 93, 0},
		{kConstruction, 13, 102, 0}, {kConstruction, 13, 110, 0}, {kConstruction, 13, 113, 0},
		{kConstruction, 14, 7, 0}, {kConstruction, 14, 8, 41}, {kConstruction, 14, 16, 41}, {kConstruction, 14, 24, 0},
		{kAwning, 3, 41, 95}, {kAwning, 3, 49, 96},
		{kRooftop, 5, 14, 70}, {kRooftop, 9, 15, 0}, {kRooftop, 9, 19, 0},
		{kRooftop, 10, 1, 0}, {kRooftop, 10, 5, 0}, {kRooftop, 10, 8, 71}, {kRooftop, 10, 11, 72},
		{kAlley, 9, 8, 52}, {kAlley, 9, 13, 53}, {kAlley, 11, 8, 47},
		{kAlley, 17, 4, 0}, {kAlley, 17, 35, 0}, {kAlley, 17, 44, 0},
		{kAlley, 17, 49, 0}, {kAlley, 17, 54, 0}, {kAlley, 17, 58, 0},
		{kAlley, 17, 81, 0}, {kAlley, 17, 84, 0},
		{kAlley, 18, 25, 0}, {kAlley, 18, 51, 0}, {kAlley, 18, 59, 0}, {kAlley, 18, 65, 0}, {kAlley, 18, 71, 0},
		{kTent, 12, 11, 34}, {kTent, 12, 38, 36}, {kTent, 12, 99, 38}, {kTent, 12, 115, 39},
		{kIroningRoom, 10, 19, 0}, {kIroningRoom, 10, 27, 0}, {kIroningRoom, 10, 32, 0},
		{kIroningRoom, 11, 6, 10}, {kIroningRoom, 12, 1, 16}, {kIroningRoom, 12, 29, 17},
		{kIroningRoom, 14, 7, 14}, {kIroningRoom, 14, 18, 19}, {kIroningRoom, 14, 49, 0},
		{kIroningRoom, 14, 55, 0}, {kIroningRoom, 14, 61, 20}, {kIroningRoom, 14, 71, 0},
		{kIroningRoom, 14, 76, 0}, {kIroningRoom, 14, 80, 0}, {kIroningRoom, 21, 8, 11},
		{kIroningRoom, 17, 4, 12}, {kIroningRoom, 19, 13, 0}, {kIroningRoom, 19, 29, 15},
		{kIroningRoom, 27, 32, 13}, {kIroningRoom, 32, 1, 19}, {kIroningRoom, 32, 12, 0}
	};
	if (_state.room == kRecreation && chunk == 26 && frame == 59) {
		// Approximate the muffled voice behind the closed washroom door.
		_audio.setSpeechVolume(128);
		playEffect(78);
		return;
	}
	// These sounds overlap the door effects on the main channel.
	if (_state.room == kGallery && chunk == 7 && frame == 3)
		_audio.play(soundBank(), 84, Audio::Mixer::kSFXSoundType, _footstep, 204);
	if (_state.room == kScaffold && ((chunk == 13 && frame == 3) || (chunk == 12 && frame == 130)))
		_audio.play(soundBank(), chunk == 13 ? 20 : 21, Audio::Mixer::kSFXSoundType, _ambientVoice, 190);
	if (_state.room == kKurgan && chunk == 14 && frame == 117)
		_audio.play(soundBank(), 139, Audio::Mixer::kSFXSoundType, _ambientVoice, 150, true);
	if (_state.room == kOffice && chunk == 8 && frame == 74)
		_audio.play(soundBank(), 177, Audio::Mixer::kSFXSoundType, _ambience[1], 190);
	for (const SoundCue &cue : sounds) {
		if (_state.room != cue.room || chunk != cue.animation || frame != cue.frame)
			continue;
		if (cue.sound)
			playEffect(cue.sound);
		else
			playFootstep();
		return;
	}
	if (_state.room == kOffice && chunk == 6 && (frame == 48 || frame == 69))
		playEffect(171 + _random.getRandomBit());
	if (_state.room == kWorkshop && chunk == 14 && frame == 137)
		playEffect(108 + _random.getRandomBit());
	if (_state.room == kRecreation && chunk == 12 && frame == 171)
		playEffect(119 + _random.getRandomBit());
	if (_state.room == kCorridor && chunk == 22 && (frame == 20 || frame == 29 || frame == 38 || frame == 49)) {
		if (_quicklePhase == kStriking) {
			_audio.play(soundBank(), 45 + _random.getRandomBit(), Audio::Mixer::kSFXSoundType, _footstep, 190);
			_quickleFrame = 1;
		}
		playEffect(47 + _random.getRandomBit());
		if (frame == 49 && _steamFrame)
			_audio.play(soundBank(), 49, Audio::Mixer::kSFXSoundType, _ambience[0], 85, true);
	}
	if (_state.room == kCorridor && chunk == 22 && frame == 56 && _quicklePhase == kStriking && !_quickleChant)
		startAmbientSpeech(95, 40 + _random.getRandomNumber(6));
	if (_state.room == kCorridor && chunk == 45 && (frame == 9 || frame == 14 || frame == 19 || frame == 25))
		playEffect(70 + _random.getRandomNumber(3));
}

uint32 RunawayEngine::lineId(uint row, uint variant, bool inventory) const {
	const uint bank = _state.room == kHelpRoom && _state.flags[kChapter6Phase] ? 4 : dialogueBank(_state.room);
	const SceneId room = _state.room == kPhoneCall ? kCabinBedroom : _state.room == kBennett ? kCabinInterior : _state.room;
	const uint group = inventory ? bank : bank * 100 + roomNumber(room);
	return group * 100000 + row * 1000 + variant * 10;
}

bool RunawayEngine::hasRestoredLines(uint32 first, uint count) const {
	if (!_restoredContent)
		return false;
	// Keep the original reply if this release lacks part of the exchange.
	for (uint i = 0; i < count; ++i) {
		if (_audio.findLine(first + i * 10) < 0)
			return false;
	}
	return true;
}

void RunawayEngine::inventoryLine(uint row, uint variant, bool npc) {
	speak(lineId(row, variant, true), npc);
}

void RunawayEngine::refuse() {
	if (_bank == 5) {
		static const byte variants[] = {0, 2, 30, 3};
		inventoryLine(50, variants[_random.getRandomNumber(3)]);
		return;
	}
	// Gina and Brian have matching sets of generic replies in different banks.
	const uint32 base = isChapter1(_state.room) || isChapter3(_state.room) || _state.room == kIroningRoom ? 0 : 1000000;
	const uint roll = _random.getRandomNumber(31);
	if (roll < 10)
		speak(base + 10000 + _random.getRandomBit() * 10);
	else if (roll < 20)
		speak(base + 13000 + _random.getRandomNumber(2) * 10);
	else if (roll < 25)
		speak(base + 12000 + _random.getRandomNumber(3) * 10);
	else if (roll < 28)
		speak(base + 15000 + _random.getRandomBit() * 10);
	else
		speak(base + 11000 + _random.getRandomNumber(3) * 10);
}

void RunawayEngine::say(uint row, uint variant, bool npc) {
	speak(lineId(row, variant), npc);
}

void RunawayEngine::startAmbientSpeech(uint row, uint variant) {
	stopAmbientSpeech();
	_ambientLine = _audio.findLine(lineId(row, variant));
	if (_ambientLine >= 0)
		advanceAmbientSpeech(0);
}

void RunawayEngine::stopAmbientSpeech() {
	_ambientVoice.stop();
	_ambientLine = -1;
	_ambientLineTime = 0;
	_ambientText.clear();
}

void RunawayEngine::advanceAmbientSpeech(uint elapsed) {
	// The player can walk and use the inventory during background dialogue.
	if (_ambientLineTime > elapsed) {
		_ambientLineTime -= elapsed;
		return;
	}
	if (_ambientLineTime) {
		const uint32 line = _audio.lineId(_ambientLine) / 10;
		if (_audio.lineId(++_ambientLine) / 10 != line) {
			_ambientLine = -1;
			_ambientLineTime = 0;
			_ambientText.clear();
			return;
		}
	}
	_audio.readLine(_ambientLine, _ambientText);
	if (_state.room == kCorridor && _quicklePhase == kQuiet)
		_audio.loadBackgroundLipSync(_ambientLine);
	_ambientLineTime = _audio.play("DATAAA.000", _ambientLine, Audio::Mixer::kSpeechSoundType, _ambientVoice, 190);
	if (!_ambientLineTime)
		_ambientLineTime = MAX<uint32>(1100, _ambientText.size() * 50);
}

void RunawayEngine::speak(uint32 id, bool npc) {
	if (!running())
		return;
	int index = _audio.findLine(id);
	if (index < 0) {
		warning("Runaway 3: Missing dialogue line %u", id);
		return;
	}
	_npc = npc;
	while (running() && _audio.lineId(index) / 10 == id / 10) {
		if (!_audio.playLine(index, _subtitle))
			break;
		_speaking = true;
		_speechStart = _system->getMillis();
		finishSpeech(id);
		++index;
	}
}

void RunawayEngine::finishSpeech(uint32 id) {
	if (!_speaking)
		return;
	const uint32 duration = _audio.lineDuration() ? _audio.lineDuration() : MAX<uint32>(1100, _subtitle.size() * 50);
	const bool kilgore = _state.room == kCrypt && id == lineId(91, 35);
	uint cue = 0;
	while (running() && _system->getMillis() - _speechStart < duration) {
		if (poll(false))
			break;
		// The two voices in Agatha's story overlap the end of her line.
		if (kilgore && cue < 2 && _system->getMillis() - _speechStart + (cue ? 3000 : 5000) >= duration) {
			const Common::Point pan(cue ? 1 : -1, 0);
			_audio.play(soundBank(), 146 + cue, Audio::Mixer::kSFXSoundType, cue ? _effect : _ambientVoice, 204, false, 0, &pan);
			++cue;
		}
		tick();
	}
	_audio.stopSpeech();
	_speaking = false;
	_subtitle.clear();
}

} // End of namespace Runaway3
} // End of namespace Hollywood
