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
		_scene->startRoomSound(*this);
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
	} else if (isAlleyExterior(_state.room) && !_ambience[0].isPlaying()) {
		_audio.play(soundBank(), 0, Audio::Mixer::kSFXSoundType, _ambience[0], 128, true);
	} else {
		_scene->startRoomSound(*this);
	}
}

void RunawayEngine::updateMusic() {
	if (_musicCue.isPlaying() || _music.isPlaying())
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
	} else if (_state.flags[kHospitalPhase] && (_state.room == kKurgan || _state.room == kIncinerator)) {
		static const byte tracks[] = {24, 26, 27, 10};
		sample = tracks[_random.getRandomNumber(ARRAYSIZE(tracks) - 1)];
	} else if (isAlleyExterior(_state.room)) {
		sample = 5 + _random.getRandomNumber(2);
	} else if (_state.room == kTent || _state.room == kCamp) {
		sample = 10;
	} else {
		const int track = _scene->musicTrack(*this);
		if (track < 0)
			return;
		sample = track;
	}
	_audio.play(soundBank(), sample, Audio::Mixer::kMusicSoundType, _music, 100, !_demo);
}

bool RunawayEngine::playAnimationCue(const AnimationCue *cues, uint count, uint chunk, uint frame) {
	for (uint i = 0; i < count; ++i) {
		const AnimationCue &cue = cues[i];
		if (chunk != cue.animation || frame != cue.frame)
			continue;
		// A zero sample selects one of the walking sounds from the common bank.
		if (cue.sound)
			playEffect(cue.sound);
		else
			playFootstep();
		return true;
	}
	return false;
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

void RunawayEngine::stopFightDialogue() {
	if (!_fightLine)
		return;
	_audio.stopSpeech();
	_subtitle.clear();
	_speaking = false;
	_fightLine = 0;
	_corridorDelay = _random.getRandomNumberRng(40, 59) * 1000 / kChapter2FrameTime;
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
	// Some localized lines, including a US hint greeting, have neither speech nor text.
	uint32 duration = _audio.lineDuration();
	if (!duration && !_subtitle.empty())
		duration = MAX<uint32>(1100, _subtitle.size() * 50);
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
