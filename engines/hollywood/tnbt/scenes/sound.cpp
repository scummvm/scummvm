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
#include "hollywood/tnbt/engine.h"

namespace Hollywood {
namespace NextBigThing {

Effect &NextBigThingEngine::playEffect(uint sample, float side, float volume, GameAudio::Mode mode) {
	// It goes on the first channel that is free.
	uint channel = 0;
	while (channel + 1 < kEffectCount && _effects[channel].isPlaying())
		++channel;
	playEffect(_effects[channel], sample, side, volume, mode);
	return _effects[channel];
}

void NextBigThingEngine::playEffect(Effect &effect, uint sample, float side, float volume, GameAudio::Mode mode) {
	_audio.play(soundBank(), sample, Audio::Mixer::kSFXSoundType, effect, volume, side, mode);
	effect.set(volume, side);
}

void NextBigThingEngine::playInterfaceSound(uint sample) {
	_audio.play("RESOURCE.S00", sample, Audio::Mixer::kSFXSoundType, _interface, kInterfaceVolume * kQuiet);
}

void NextBigThingEngine::playNoise(uint channel, uint sample, float volume, float side, uint fadeIn) {
	FadingSound &noise = _noises[channel];
	_audio.play(soundBank(), sample, Audio::Mixer::kSFXSoundType, noise, 0, side, GameAudio::kLoop);
	noise.set(fadeIn ? 0 : volume, side);
	if (fadeIn)
		noise.fade(0, volume, fadeIn);
}

void NextBigThingEngine::setNoise(uint channel, uint sample, float volume, float side) {
	if (!volume)
		_noises[channel].stop();
	else if (_noises[channel].isPlaying())
		_noises[channel].set(volume, side);
	else
		playNoise(channel, sample, volume, side);
}

void NextBigThingEngine::playMusic(uint channel, uint sample, float volume, float side, uint fadeIn, uint32 start) {
	Music &music = _musics[channel];
	if (start == kAnywhere)
		start = _random.getRandomNumber(0xffffff);
	const uint32 duration = _audio.play(soundBank(), sample, Audio::Mixer::kMusicSoundType, music, 0, side, GameAudio::kOnce, start);
	music.setPiece(sample, duration ? start % duration : 0, 0);
	music.set(fadeIn ? 0 : volume, side);
	if (fadeIn)
		music.fade(0, volume, fadeIn);
}

void NextBigThingEngine::resumeMusic(uint channel, float volume, float side, uint fadeIn) {
	const Music &music = _musics[channel];
	if ((!music.isPlaying() || music.isEnding()) && music.position())
		playMusic(channel, music.sample(), volume, side, fadeIn, music.position());
}

void NextBigThingEngine::keepMusic(uint channel, uint sample, float volume, uint elapsed) {
	if (!_quiet && !_musics[kThemeMusic].isPlaying() && _musics[channel].isOver(elapsed, _random))
		playMusic(channel, sample, volume, 0.5f, kMusicFade);
}

void NextBigThingEngine::playTheme(uint sample, float volume, uint fadeIn, uint32 start, uint channel) {
	Music &music = _musics[channel];
	if (start == kAnywhere)
		start = _random.getRandomNumber(0xffffff);
	_audio.play(soundBank(), sample, Audio::Mixer::kMusicSoundType, music, 0, 0.5f, GameAudio::kLoop, start);
	music.set(fadeIn ? 0 : volume, 0.5f);
	if (fadeIn)
		music.fade(0, volume, fadeIn);
}

void NextBigThingEngine::updateSounds() {
	switch (chapter()) {
	case 1: updateChapter1Sounds(); break;
	case 2: updateChapter2Sounds(); break;
	case 3: updateChapter3Sounds(); break;
	case 4: updateChapter4Sounds(); break;
	case 5: updateChapter5Sounds(); break;
	case 6: updateChapter6Sounds(); break;
	default: break;
	}
	_scene->startRoomSound(*this);
}

void NextBigThingEngine::stopSounds() {
	for (Effect &effect : _effects)
		effect.stop();
	for (Effect &effect : _ownEffects)
		effect.stop();
	for (FadingSound &noise : _noises)
		noise.stop();
	for (uint i = 0; i < kLastMusic; ++i) {
		_musics[i].stop();
		_musics[i].setPiece(0, 0, 0);
	}
}

void NextBigThingEngine::advanceSounds(uint elapsed) {
	for (FadingSound &noise : _noises)
		noise.advance(elapsed);
	for (Music &music : _musics)
		music.advance(elapsed);
	for (Effect &effect : _effects)
		effect.advance(elapsed);
	for (Effect &effect : _ownEffects)
		effect.advance(elapsed);
	// A movie has its own music.
	const uint kStep = 250;
	for (_soundTime += elapsed; _soundTime >= kStep; _soundTime -= kStep) {
		if (!_room.id || _movie)
			continue;
		switch (chapter()) {
		case 3: advanceChapter3Sounds(kStep); break;
		case 4: advanceChapter4Sounds(kStep); break;
		case 5: advanceChapter5Sounds(kStep); break;
		case 6: advanceChapter6Sounds(kStep); break;
		default: break;
		}
		_scene->advanceRoomSound(*this, kStep);
	}
}

void NextBigThingEngine::playStep(float side, int surface, bool stop, float volume) {
	// Each kind of floor has three sounds for the steps, and one for the last step. The player has other shoes in chapter 3
	// and at the end of chapter 5, and chapter 6 has other floors.
	static const byte usual[] = {20, 24, 28, 32, 36, 40, 44, 48}, chapter3[] = {52, 32, 28, 32, 36, 40, 44, 48},
		chapter5[] = {48, 24, 28, 32, 36, 40, 44, 48}, chapter6[] = {20, 40, 32, 56, 20, 28, 44, 48};
	const byte *first = chapter() == 3 ? chapter3 : chapter() == 6 ? chapter6 : isSecondDream() ? chapter5 : usual;
	if (surface < 0)
		surface = _map.at(RoomMap::kSurface, _state.position);
	uint step = 3;
	if (!stop) {
		do {
			step = _random.getRandomNumber(2);
		} while (step == _lastStep);
	}
	_lastStep = step;
	// The smaller the player is, the farther it is.
	if (!volume)
		volume = 0.5f + _room.playerHeight(_map, _state.position) / 2000.0f;
	_audio.setDistant(isPlayerDistant());
	_audio.play("RESOURCE.S00", first[surface < (int)ARRAYSIZE(usual) ? surface : 0] + step, Audio::Mixer::kSFXSoundType,
		_footstep, kStepVolume * kQuiet * volume, side, GameAudio::kStep);
}

void NextBigThingEngine::say(uint row, uint variant) {
	_scene->showSpeaker(*this, row, variant);
	speak(TextStore::textId(_room.texts, row, variant));
}

void NextBigThingEngine::inventoryLine(uint row, uint variant) {
	speak(TextStore::textId(chapter() * 100, row, variant));
}

static GameAudio::Mode voiceOf(byte speaker, uint room) {
	if (speaker == TextStore::kNarrator)
		return GameAudio::kNarration;
	if (room == kMachineHall && speaker != TextStore::kLizSpeaker)
		return GameAudio::kRecorded;
	return TextStore::isRobot(speaker) ? GameAudio::kRobotVoice : GameAudio::kOnce;
}

bool NextBigThingEngine::startLine(int line) {
	if (!running() || line < 0)
		return false;
	_subtitle = _texts.read(line);
	_speaker = _texts.speaker(line);
	_audio.setDistant(isPlayerDistant());
	_audio.playLine(line, _texts.id(line), _muffled ? GameAudio::kMuffled : voiceOf(_speaker, _state.room), _voiceSide);
	_speaking = true;
	_speechStart = gameTime();
	return true;
}

void NextBigThingEngine::speak(uint32 id) {
	if (!running())
		return;
	int line = _texts.find(id);
	if (line < 0) {
		warning("The Next BIG Thing: Missing dialogue line %u", id);
		return;
	}
	while (_texts.id(line) / 10 == id / 10 && startLine(line)) {
		finishSpeech();
		++line;
	}
	// The answers wait for whoever is moving.
	if (_inConversation)
		waitForActors();
}

void NextBigThingEngine::sayTogether(uint row, uint variant, uint otherRow, uint otherVariant) {
	const int other = _texts.find(TextStore::textId(_room.texts, otherRow, otherVariant));
	_together = startLine(_texts.find(TextStore::textId(_room.texts, row, variant)));
	if (_together && other >= 0)
		_audio.playOtherLine(_texts.id(other), voiceOf(_texts.speaker(other), _state.room));
	finishSpeech();
	_together = false;
}

void NextBigThingEngine::sayInterrupted(uint row, uint variant, uint cut) {
	if (startLine(_texts.find(TextStore::textId(_room.texts, row, variant))))
		finishSpeech(cut);
}

void NextBigThingEngine::finishSpeech(uint cut) {
	if (!_speaking)
		return;
	const uint32 length = _audio.lineDuration() ? _audio.lineDuration() : MAX<uint32>(1100, _subtitle.size() * 50);
	const uint32 duration = length > cut ? length - cut : 0;
	bool skipped = false;
	while (running() && !skipped && gameTime() - _speechStart < duration) {
		skipped = poll(false);
		if (!skipped)
			tick();
	}
	_audio.stopSpeech(!skipped && !cut);
	_speaking = false;
	_subtitle.clear();
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
