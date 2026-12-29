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

#include "hollywood/runaway/runaway2/audio.h"
#include "hollywood/runaway/runaway2/scenes/scene.h"

namespace Hollywood {
namespace Runaway2 {

void RunawayAudio::roomSound() {
	// Adjacent rooms often share a score. A count of zero marks a scripted
	// piece which does not participate in the periodic music selection.
	int background = -1, secondary = -1;
	byte level = 64, secondLevel = 51;
	switch (_room->id) {
	case kJungle: case kQuicksand:
		selectMusic(0, 5, false, 1000);
		background = 30;
		level = 128;
		break;
	case kCockpit: case kPlane:
		selectMusic(6, 1, false, _entry == 1103 ? 0 : 1000, _entry == 1101 ? UINT32_MAX : 0);
		background = 30;
		level = 77;
		break;
	case kBridge:
		selectMusic(7, 1, false, 1000);
		background = 30;
		secondary = 31;
		level = secondLevel = 128;
		break;

	case kHighway: case kMilitaryCamp:
		selectMusic(0, 5, false, 200);
		background = 23;
		secondary = 28;
		secondLevel = 153;
		break;
	case kColonel:
		selectMusic(5, 1, false, 200);
		break;
	case kBeach: case kIslandMap: case kPhotoStand: case kBasementDoors: case kBeachHummer: case kBronco:
		selectMusic(6, 6, false, 200);
		background = 23;
		secondary = 26;
		secondLevel = 153;
		if (_room->id == kBeachHummer) {
			level = 102;
			secondLevel = 26;
		} else if (_room->id == kBronco || _room->id == kPhotoStand) {
			level = _room->id == kBronco ? 51 : 26;
			secondLevel = 102;
		} else if (_room->id == kBasementDoors) {
			level = 128;
			secondLevel = 76;
		}
		break;
	case kSurferCove: case kKnifeTalk: case kKaiTalk: case kMotorboat:
		selectMusic(14, 1, false, 200);
		background = 24;
		level = 51;
		break;
	case kBasement: case kBreakers:
		selectMusic(19, 1, false, 500);
		background = 27;
		level = 51;
		break;
	case kRitualHut:
		selectMusic(16, 1, false, 200);
		break;
	case kGraves:
		selectMusic(15, 1, false, 200);
		break;
	case kKoala:
		selectMusic(17, 1, false, 800);
		break;
	case kBeachBar:
		selectMusic(18, 1, false, 200);
		background = 23;
		secondary = 26;
		level = 51;
		secondLevel = 76;
		break;
	case kMonkShack:
		selectMusic(20, 1, false, 500);
		background = 23;
		secondary = 26;
		level = secondLevel = 76;
		break;

	case kArrival:
		selectMusic(0, 0, true, 0);
		break;
	case kMonitor:
		selectMusic(10, 0, false, 0);
		background = 21;
		level = 51;
		secondary = 22;
		secondLevel = 102;
		break;
	case kColiseum: case kTemple: case kStatueHead: case kCrypt: case kBallRoom:
	case kStatueMouth: case kOpening:
		selectMusic(6, 4, false, 500, UINT32_MAX);
		if (_room->id == kTemple || _room->id == kCrypt || _room->id == kBallRoom) {
			background = 20;
			level = _room->id == kTemple ? 153 : 128;
		}
		break;
	case kHummers: case kOConnor:
		selectMusic(1, 5, false, 1000);
		background = 21;
		level = 51;
		break;
	case kCove:
		selectMusic(0, 0, true, 1000);
		background = 21;
		level = 128;
		secondary = 23;
		break;
	case kEscape:
		selectMusic(14, 0, false, 0);
		background = 21;
		break;

	case kSimonsHouse: case kRiver: case kTower: case kTowerRoof: case kTowerCabin: case kOutside:
		selectMusic(0, 5, false, _entry == 2010 ? 0 : 1000);
		background = 25;
		level = _room->id == kTowerCabin ? 26 : 77;
		if (_room->id == kOutside) {
			secondary = 27;
			secondLevel = 77;
		}
		break;
	case kShelter:
		if (_entry == 2062) {
			selectMusic(-1, 0, false, 500);
		} else {
			selectMusic(6, 0, true, _entry == 2061 ? 0 : 1000, _entry == 2060 ? UINT32_MAX : 0);
			background = 26;
			level = 51;
		}
		break;
	case kLookout:
		selectMusic(8, 0, true, _entry == 2083 ? 5000 : 1000, UINT32_MAX);
		break;
	case kLake:
		selectMusic(6, 0, true, 1000, UINT32_MAX);
		background = 27;
		level = 77;
		break;
	case kGhostTown:
		selectMusic(15, 0, false, 2000);
		background = 25;
		break;

	case kFlashback:
		selectMusic(0, 0, false, 100);
		background = 23;
		break;
	case kSeaLock:
		selectMusic(1, 0, true, 3000);
		background = 21;
		level = 89;
		break;
	case kWheelhouse: case kWorkshop:
		selectMusic(_room->id == kWheelhouse ? 2 : 3, 1, false, 1000, UINT32_MAX);
		background = 20;
		level = _room->id == kWheelhouse ? 26 : 51;
		secondary = 22;
		secondLevel = _room->id == kWheelhouse ? 77 : 51;
		break;
	case kDeck:
		selectMusic(4, 1, false, 1000, UINT32_MAX);
		background = 20;
		level = 51;
		break;
	case kHallway: case kStairwell:
		selectMusic(5, 1, false, _entry == 4120 ? 5000 : 1000, _entry == 4120 ? 0 : UINT32_MAX);
		background = 20;
		level = 77;
		secondary = 22;
		secondLevel = _room->id == kHallway ? 77 : 102;
		break;
	case kTank: case kLaunch:
		selectMusic(6, _room->id == kLaunch ? 0 : 1, _room->id == kLaunch, 1000);
		background = 21;
		level = 89;
		break;
	case kInterview: case kDive:
		// The movie controls both the score and the background sounds.
		selectMusic(-1, 0, false, 0);
		break;

	case kCabin: case kBalcony: case kPassage: case kOffice: case kTreasure: case kGlobe:
		selectMusic(0, 4, false, 200, _entry == 5010 ? 11319 : 0);
		background = 17;
		level = _room->id == kBalcony ? 128 : _room->id == kCabin ? 102 : _room->id == kPassage ? 77 : 51;
		if (_room->id != kBalcony) {
			secondary = 16;
			secondLevel = _room->id == kTreasure ? 26 : 51;
		}
		break;
	}
	ambience(0, background, level);
	ambience(1, secondary, secondLevel);
	if (_room->id == kBeachBar)
		ambience(2, 25, 102);
	else if (_room->id == kColonel)
		ambience(2, 127, 128);
	else
		ambience(2, -1, 0);
}

void RunawayAudio::updateChapterOneMovie(uint movie, uint frame) {
	if (movie == 10) {
		// Lower the jungle sounds in five steps as the camera enters the plane.
		if (!frame)
			ambience(0, 30, 204);
		if (frame >= 620 && frame <= 716 && (frame - 620) % 24 == 0) {
			static const byte levels[] = {179, 153, 128, 102, 77};
			_ambience[0].channel.setVolume(levels[(frame - 620) / 24]);
		}
		if (frame && frame % 6 == 0)
			update(250);
	} else if (movie == 8) {
		// At 24 fps the ambience fades over half a second and the score over two.
		if (frame <= 12) {
			for (Ambience &ambient : _ambience)
				ambient.channel.setVolume(128 * (12 - frame) / 12);
		}
		if (frame == 800)
			selectMusic(-1, 0, false, 2000);
		if (frame > 800 && frame <= 848)
			updateMusic(frame * 1000 / 24 - (frame - 1) * 1000 / 24);
	}
}

void RunawayAudio::updateTraffic(uint index, uint frame) {
	Effect &vehicle = _traffic[index];
	if (frame == 1) {
		vehicle.x = index ? 840 : 1000;
		vehicle.y = 1000;
		vehicle.z = index ? 160 : 50;
		vehicle.volume = 0;
		play("RESOURCE.S02", 124 + index, Audio::Mixer::kSFXSoundType, vehicle.channel, 0, true);
	} else if (frame == (index ? 652U : 354U)) {
		vehicle.channel.stop();
	} else if (frame % 5 == 0) {
		static const int approach[] = {1120, 1050, 1000, 1000, 980, 940, 920, 900, 880, 860, 840};
		static const int departure[] = {780, 750, 720, 700, 680, 670, 660, 640, 600};
		const uint end = index ? 605 : 310;
		if (frame <= 55) {
			vehicle.volume = (frame - 5) * 255 / 50;
			if (!index)
				vehicle.x = approach[frame / 5 - 1];
		} else if (frame >= end && frame <= end + 40) {
			vehicle.volume = (end + 40 - frame) * 255 / 50;
			vehicle.x = departure[(frame - end) / 5];
			vehicle.y = 1000;
			vehicle.z = 50;
		}
		if (index) {
			switch (frame) {
			case 20: vehicle.x = 830; vehicle.z = 100; break;
			case 35: vehicle.x = 820; vehicle.z = 80; break;
			case 50: vehicle.x = 810; vehicle.z = 70; break;
			case 180: vehicle.x = 711; vehicle.z = 95; break;
			case 340: vehicle.x = 840; vehicle.z = 50; break;
			case 450: vehicle.x = 1000; vehicle.y = 1500; break;
			default: break;
			}
		} else if (frame == 250) {
			vehicle.x = 800;
		}
		vehicle.update(_listener);
	}
}

void RunawayAudio::updateRepairs(bool tools, bool interrupted) {
	Ambience &repair = _ambience[2];
	if (interrupted) {
		if (repair.channel.isPlaying()) {
			repair.channel.stop();
			playAt(196 + _random.getRandomNumber(2), 512, 0, 0, 255);
		}
		_repairDelay = 1;
		return;
	}
	if (repair.channel.isPlaying())
		return;
	if (_repairDelay > 1) {
		--_repairDelay;
		return;
	}

	// On entry Joshua can already be partway through the repair sequence.
	static const uint starts[] = {2220, 3164, 4827, 6688, 0, 0, 0, 10505};
	const uint start = _repairDelay ? 0 : starts[_random.getRandomNumber(ARRAYSIZE(starts) - 1)];
	repair.sample = tools ? 195 : 194;
	play("RESOURCE.S02", repair.sample, Audio::Mixer::kSFXSoundType, repair.channel, 255, false, start);
	_repairDelay = _random.getRandomBit() ? 168 : 1;
}

void RunawayAudio::playBackgroundSpeech(uint index) {
	const uint32 id = lineId(index);
	if (id >= 50118110 && id < 50118140) {
		static const int16 positions[][3] = {{1024, 10, 200}, {3000, 600, 1200}, {-1500, 600, 1000}};
		const int16 *pos = positions[(id - 50118110) / 10];
		playAt(_backgroundSpeech, "DATAAA.000", index, pos[0], pos[1], pos[2], 255, Audio::Mixer::kSpeechSoundType);
		return;
	}
	if (_room->id == kColiseum && id < 1000000) {
		playAt(_backgroundSpeech, "DATAAA.000", index, 1000, -100, 0, 255, Audio::Mixer::kSpeechSoundType);
		return;
	}
	if (_room->id == kHummers || _room->id == kSeaLock)
		loadLipSync(index, _backgroundMouth);
	_backgroundSpeech.volume = 0;
	const bool quiet = _room->id == kCrypt || _room->id == kBalcony || _room->id == kSeaLock;
	play("DATAAA.000", index, Audio::Mixer::kSpeechSoundType, _backgroundSpeech.channel, quiet ? 153 : 255);
}

void RunawayAudio::updateRadio(uint frame) {
	if (frame == 13 || frame == 202)
		ambience(2, 82, 51, _random.getRandomNumber(27999));
	else if (frame == 207) {
		ambience(2, -1, 0);
		playEffect(88);
	} else if (frame == 212) {
		playEffect(89);
	}
}

void RunawayAudio::playHouseSound(int x) {
	const uint distance = ABS(x - 1210) / 150;
	if (_random.getRandomNumber(distance * 2 + 1))
		return;

	// Near the gate there are three additional sounds. Avoid overlapping copies.
	uint16 active = 0;
	for (const Effect &effect : _effects) {
		if (effect.sample >= 33 && effect.sample <= 42 && effect.channel.isPlaying())
			active |= 1 << (effect.sample - 33);
	}
	const uint count = distance ? 7 : 10;
	if ((active & ((1 << count) - 1)) == (1 << count) - 1)
		return;
	uint sample;
	do {
		sample = _random.getRandomNumber(count - 1);
	} while (active & (1 << sample));
	playEffect(33 + sample);
}

void RunawayAudio::playAmbientLine(uint32 id, int x, int y, int z) {
	const int index = findLine(id);
	if (index < 0)
		return;
	for (Effect &effect : _effects) {
		if (!effect.channel.isPlaying()) {
			playAt(effect, "DATAAA.000", index, x, y, z, 255, Audio::Mixer::kSpeechSoundType);
			return;
		}
	}
}

void RunawayAudio::randomEffect() {
	int sample, radius, angle = _random.getRandomNumber(359);
	int center = 1000, y = 500 + _random.getRandomNumber(999);
	switch (_room->id) {
	case kJungle: case kQuicksand: case kPlane: case kBridge: case kCockpit: {
		sample = _random.getRandomNumber(21);
		int x = (int)_random.getRandomNumber(_room->width * 7 / 5 - 1) - (int)_room->width / 5;
		y = sample < 17 ? _random.getRandomNumber(_room->height - 1) : 0;
		if (_room->id == kCockpit) {
			radius = 600 + _random.getRandomNumber(5999);
			angle %= 180;
			x = radius * cos(angle * M_PI / 180);
			y = radius * sin(angle * M_PI / 180);
			playAt(sample, x, y, sample < 17 ? (int)_random.getRandomNumber(999) - 600 : 400, 255);
		} else if (_room->id == kBridge) {
			playAt(sample, x, -3000, 0, 255);
		} else if (_room->id == kPlane) {
			playAt(sample, x, y, 800, 255);
		} else {
			const int z = 400 + _random.getRandomNumber(399);
			playAt(sample, x, y, _random.getRandomBit() ? z : -z, 255);
		}
		return;
	}
	case kColonel: case kHighway: case kBeachBar: case kGraves:
	case kMonkShack: case kSurferCove:
	case kBeachHummer: case kPhotoStand: case kBasementDoors: case kBeach: case kMilitaryCamp:
		sample = _random.getRandomNumber(19);
		switch (_room->id) {
		case kColonel:
			radius = 1400 + _random.getRandomNumber(4999);
			break;
		case kHighway: case kBeachBar: case kGraves:
			radius = 2400 + _random.getRandomNumber(3999);
			break;
		case kMonkShack: case kSurferCove:
			center = 500;
			radius = _room->id == kMonkShack ? 500 + _random.getRandomNumber(3999) : 3500 + _random.getRandomNumber(2999);
			break;
		default:
			radius = 1800 + _random.getRandomNumber(4599);
			angle = _random.getRandomNumber(319);
			if (_room->id == kBasementDoors || _room->id == kBeach || _room->id == kMilitaryCamp) {
				playAt(sample, radius * cos(angle * M_PI / 180), y + 1000, 5000, 255);
				return;
			}
			break;
		}
		break;
	case kTemple: case kCrypt: case kBallRoom:
		sample = _random.getRandomNumber(14);
		if (sample == 7 || sample == 8)
			sample = 10;
		radius = 1400 + _random.getRandomNumber(4999);
		break;
	case kSimonsHouse: case kRiver: case kTower: case kTowerRoof: case kTowerCabin:
	case kShelter: case kOutside: case kLookout: case kLake: {
		const bool lake = _room->id == kOutside || _room->id == kLookout || _room->id == kLake;
		sample = _random.getRandomNumber(lake ? 10 : 6);
		int minRadius = 1400;
		switch (_room->id) {
		case kRiver: minRadius = 2400; break;
		case kTower: case kTowerRoof: minRadius = 1700; break;
		case kTowerCabin: minRadius = 3500; center = 500; break;
		case kShelter: minRadius = 4000; center = 500; break;
		case kOutside:
			minRadius = 1800;
			angle = _random.getRandomNumber(319);
			if (angle > 140)
				angle += 40;
			if (sample >= 7)
				angle = 140 + _random.getRandomNumber(39);
			break;
		case kLookout: case kLake:
			minRadius = _room->id == kLake ? 1800 : 2900;
			center = _room->id == kLake ? 1000 : 800;
			angle = 100 + _random.getRandomNumber(259);
			if (sample >= 7)
				angle = _room->id == kLake ? 10 + _random.getRandomNumber(149) : 40 + _random.getRandomNumber(49);
			break;
		default: break;
		}
		if (_room->id == kTowerRoof || _room->id == kTowerCabin)
			y = sample < 4 ? (int)_random.getRandomNumber(299) - 100 : -800;
		else if (sample >= 4)
			y = 0;
		radius = minRadius + _random.getRandomNumber((_room->id == kTowerCabin || _room->id == kShelter ? 6500 : 6400) - minRadius - 1);
		break;
	}
	case kSeaLock:
		sample = _random.getRandomNumber(9);
		center = 500;
		radius = 1400 + _random.getRandomNumber(4999);
		break;
	case kWheelhouse: case kWorkshop: case kHallway:
		sample = 7 + _random.getRandomNumber(4);
		radius = 1400 + _random.getRandomNumber(9999);
		break;
	case kStairwell:
		sample = _random.getRandomNumber(8);
		center = 500;
		radius = 1400 + _random.getRandomNumber(2999);
		break;
	case kTank:
		sample = _random.getRandomNumber(6);
		center = 50;
		radius = 1000 + _random.getRandomNumber(1999);
		y = 500 + _random.getRandomNumber(99);
		break;
	case kCabin: case kBalcony: case kPassage: case kOffice: case kTreasure: case kGlobe:
		sample = 180 + _random.getRandomNumber(_room->id == kTreasure || _entry == 5031 || _entry == 5034 ? 5 : 32);
		radius = 1400 + _random.getRandomNumber(9999);
		break;
	default:
		return;
	}
	const double radians = angle * M_PI / 180;
	playAt(sample, center + radius * cos(radians), y, radius * sin(radians), 255);
}

uint32 RunawayAudio::playSpeech(uint index) {
	// Most dialogue is centered. Only the lines spoken from a fixed point
	// in the room use the listener position.
	static const struct {
		SceneId room;
		byte row, first, last;
		int16 x, y, z;
	} voices[] = {
		{kBreakers, 2, 1, 1, 1024, 10, 200},
		{kBreakers, 2, 5, 6, 1024, 10, 200},
		{kBreakers, 4, 0, 0, 1024, 10, 200},
		{kBreakers, 4, 2, 8, 1024, 10, 200},
		{kBreakers, 8, 0, 2, 1024, 10, 200},
		{kColiseum, 0, 0, 8, 1000, -100, 0},
		{kColiseum, 0, 11, 12, 1000, -100, 0},
		{kSeaLock, 50, 0, 2, 400, 100, 20},
		{kSeaLock, 50, 10, 12, 620, 100, 20},
		{kSeaLock, 60, 2, 3, 400, 100, 20},
		{kSeaLock, 60, 5, 5, 400, 100, 20},
		{kSeaLock, 60, 7, 7, 400, 100, 20},
		{kDeck, 10, 1, 1, 1500, 0, 600},
		{kHallway, 60, 1, 1, 2000, 10, 100},
		{kCabin, 95, 0, 30, 20, 150, 100},
		{kPassage, 0, 21, 22, 0, 20, 20},
		{kPassage, 0, 24, 24, 0, 20, 20},
		{kPassage, 0, 26, 27, 0, 20, 20},
		{kPassage, 0, 30, 32, 0, 20, 20},
		{kPassage, 0, 34, 34, 0, 20, 20},
		{kPassage, 0, 43, 43, 0, 20, 20},
		{kPassage, 0, 46, 46, 0, 20, 20},
		{kPassage, 0, 48, 48, 0, 20, 20},
		{kPassage, 0, 50, 50, 0, 20, 20},
		{kPassage, 0, 52, 52, 0, 20, 20},
		{kPassage, 4, 1, 1, 1000, 50, 800}
	};
	for (const auto &voice : voices) {
		if (!_room || _room->id != voice.room)
			continue;
		const uint32 row = voice.room * 1000 + voice.row * 100;
		const uint32 line = _ids[index] / 10;
		if (line >= row + voice.first && line <= row + voice.last)
			return playAt(_speech, "DATAAA.000", index, voice.x, voice.y, voice.z, 255, Audio::Mixer::kSpeechSoundType);
	}
	_speech.volume = 0;
	return play("DATAAA.000", index, Audio::Mixer::kSpeechSoundType, _speech.channel, Audio::Mixer::kMaxChannelVolume);
}

void RunawayAudio::playInventoryEffect(uint index, byte volume) {
	play(Common::String::format("RESOURCE.S%02u", _chapter).c_str(), index, Audio::Mixer::kSFXSoundType, _interface, volume);
}

uint32 RunawayAudio::playEffect(uint index) {
	// Positions are in room coordinates. Several consecutive samples often
	// belong to the same object, with different volume levels per action.
	struct Source {
		byte first, last;
		int16 x, y, z;
		byte volume;
	};
	static const Source island[] = {
		{30, 41, 461, 1285, 0, 80}, {42, 42, 461, 1285, 0, 50}, {43, 46, 450, 0, 540, 90},
		{47, 47, 461, 1285, 0, 100}, {48, 48, 461, 1285, 0, 90}, {52, 53, 461, 1285, 0, 80},
		{56, 56, 88, 0, 973, 100}, {57, 57, 149, 0, 789, 50}, {58, 58, 149, 0, 789, 70},
		{59, 59, 210, 0, 789, 60}, {60, 60, 281, 0, 808, 60}, {61, 61, 300, 0, 789, 100},
		{62, 62, 180, 0, 789, 100}, {65, 66, 520, 550, 0, 100}, {67, 67, 721, 100, 344, 50},
		{68, 69, 359, 100, 322, 20},
		{70, 70, 520, 0, 265, 70}, {71, 71, 520, 0, 344, 100}, {72, 72, 1224, 100, 431, 50},
		{73, 73, 1314, 100, 200, 100}, {74, 75, 1314, 100, 200, 80},
		{76, 76, 721, 100, 344, 100}, {77, 77, 359, 100, 322, 60},
		{78, 78, 450, 0, 540, 70}, {79, 79, 450, 0, 540, 100},
		{82, 83, 1092, 100, 420, 100}, {85, 85, 1092, 0, 420, 100},
		{90, 91, 512, 0, 0, 100}, {92, 93, 512, 0, 0, 20}, {95, 95, 512, 0, 0, 100},
		{96, 97, 512, 0, 0, 20}, {98, 99, 512, 0, 0, 50},
		{100, 100, 524, 400, 242, 100}, {101, 101, 825, 100, 285, 60},
		{102, 103, 247, 0, 430, 100}, {105, 106, 514, 0, 506, 100},
		{108, 117, 679, 0, 346, 100}, {118, 119, 679, 0, 346, 80},
		{126, 126, 1188, 0, 432, 100}, {128, 128, 640, 10, 400, 100},
		{129, 134, 927, 0, 269, 100}, {135, 138, 393, 0, 326, 50}, {139, 139, 393, 0, 326, 70},
		{142, 142, 693, 0, 636, 100}, {145, 145, 900, 0, 300, 80}, {146, 146, 693, 0, 636, 30},
		{147, 147, 512, 0, 0, 100}, {148, 149, 181, 0, 442, 90},
		{150, 152, 929, 0, 540, 60}, {153, 153, 929, 0, 540, 100},
		{155, 155, 929, 0, 540, 60}, {157, 157, 929, 0, 540, 60},
		{160, 161, 1390, 0, 100, 100}, {162, 162, 1390, 0, 100, 60}, {163, 164, 1390, 0, 100, 100},
		{165, 165, 1390, 0, 400, 100}, {166, 167, 512, 800, 300, 25},
		{170, 172, 894, 0, 542, 60}, {173, 173, 894, 0, 542, 100}, {174, 178, 894, 0, 542, 60},
		{179, 182, 894, 0, 542, 50}, {185, 186, 718, 0, 542, 40}, {187, 188, 803, 0, 563, 100},
		{190, 190, 300, 0, 789, 70}, {191, 191, 300, 0, 789, 100}, {192, 192, 300, 0, 400, 100},
		{193, 193, 300, 0, 789, 100},
		{200, 202, 520, 0, 100, 100}, {203, 203, 520, 0, 100, 80}, {204, 206, 251, 0, 537, 100},
		{207, 207, 520, 0, 100, 90}, {208, 209, 718, 0, 542, 100}, {210, 210, 894, 0, 542, 100},
		{211, 211, 718, 0, 542, 80}, {212, 212, 718, 0, 542, 100}, {213, 213, 1092, 100, 420, 60},
		{220, 220, 890, 0, 469, 100},
		{230, 230, 679, 0, 346, 100},
		{240, 240, 359, 100, 322, 20}, {241, 241, 1290, 200, 464, 100}
	};
	static const Source jungle[] = {
		{22, 22, 520, 200, 400, 10}, {40, 40, 520, 200, 400, 100}, {41, 41, 520, 0, 400, 100},
		{42, 42, 960, 0, 400, 100}, {43, 43, 1370, 0, 400, 50}, {44, 44, 0, 0, 885, 100},
		{46, 46, 520, 200, 400, 100}, {50, 51, 512, 800, 400, 100}, {52, 53, 512, 0, 400, 100},
		{54, 55, 250, 0, 400, 100}, {56, 57, 512, 0, 400, 100}, {58, 59, 512, 100, 100, 100},
		{60, 60, 250, 0, 400, 100}, {61, 63, 230, 0, 400, 100}, {70, 70, 906, 0, 400, 80},
		{81, 81, 630, 0, 400, 100}, {82, 82, 630, 0, 400, 30}, {83, 83, 630, 0, 400, 50},
		{90, 90, 350, 0, 800, 100},
		{91, 91, 280, 0, 800, 100}, {92, 92, 280, 0, 800, 80}, {93, 93, 160, 0, 200, 100},
		{94, 94, 670, 0, 800, 100},
		{95, 95, 670, 0, 600, 100}, {96, 97, 317, 0, 400, 100}, {98, 99, 550, -400, 600, 100},
		{100, 101, 280, 0, 800, 50}
	};
	static const Source temple[] = {
		{25, 25, 640, 10, 570, 100}, {30, 30, 909, 0, 828, 100}, {31, 32, 617, 20, 830, 100},
		{33, 33, 617, 20, 830, 80}, {34, 34, 617, 20, 830, 100}, {36, 36, 677, 0, 478, 60},
		{37, 37, 677, 0, 478, 80}, {38, 38, 617, 20, 830, 40}, {39, 39, 677, 0, 478, 80},
		{40, 40, 690, 0, 517, 100}, {45, 46, 512, 400, 800, 50}, {47, 47, 512, 0, 800, 100},
		{48, 49, 512, 400, 800, 100}, {50, 50, 202, 800, 828, 100}, {57, 58, 628, 100, 415, 100},
		{60, 60, 739, 0, 482, 90}, {61, 61, 739, 0, 482, 20}, {62, 67, 739, 0, 482, 100},
		{68, 68, 628, 100, 415, 80}, {69, 69, 720, 0, 482, 90}, {70, 70, 720, 0, 482, 40},
		{71, 71, 739, 0, 782, 100}, {72, 72, 320, 100, 100, 100}, {80, 82, 345, 0, 440, 100},
		{83, 84, 732, 4500, 409, 100}, {85, 85, 732, 4500, 409, 70},
		{86, 87, 345, 100, 440, 100}, {88, 89, 732, 4500, 409, 100},
		{90, 91, 1000, -100, 0, 100}, {92, 92, 1024, -100, 0, 100}, {93, 93, 345, 100, 440, 80},
		{142, 144, 282, 0, 555, 100}
	};
	static const Source alaska[] = {
		{15, 15, 0, 365, 0, 100}, {18, 18, 340, 0, 300, 100}, {19, 19, 400, 365, 0, 100},
		{30, 30, 992, 10, 400, 70}, {31, 31, 1400, 50, 400, 18}, {32, 42, 1210, 0, 300, 60},
		{43, 43, 370, 484, 0, 60}, {44, 44, 992, 10, 400, 60}, {45, 45, 1100, 519, 0, 90},
		{47, 49, 810, 0, 400, 100}, {50, 50, 627, 365, 0, 100}, {51, 51, 627, 365, 0, 80},
		{52, 52, 627, 365, 0, 100}, {53, 53, 456, 0, 996, 100}, {54, 54, 819, 0, 890, 100},
		{55, 55, 0, 0, 400, 60}, {56, 59, 340, 365, 0, 100}, {60, 61, 541, 0, 764, 100}, {62, 64, 700, 0, 400, 100},
		{65, 66, 785, 200, 400, 40}, {67, 67, 541, 100, 764, 100}, {68, 68, 150, 679, 0, 100},
		{69, 69, 150, 679, 0, 80}, {70, 71, 150, 679, 0, 100}, {72, 72, 150, 679, 0, 70},
		{73, 73, 150, 679, 0, 100}, {74, 74, 332, 613, 0, 100}, {75, 75, 482, 0, 782, 100},
		{76, 77, 786, 754, 0, 80}, {78, 78, 786, 754, 0, 60}, {79, 79, 786, 754, 0, 70},
		{80, 80, 500, 0, 452, 70}, {81, 85, 586, 0, 452, 70}, {86, 88, 512, 0, 400, 70},
		{90, 93, 1450, 0, 400, 100}, {94, 95, -200, 0, 278, 100}, {96, 97, 1280, 0, 400, 100},
		{98, 99, 1280, 0, 400, 60}, {100, 102, 1217, 400, 0, 100}, {103, 103, 800, 0, 100, 100},
		{104, 104, 1490, 470, 0, 100}, {105, 105, 1500, 0, 500, 100}, {106, 106, 1217, 400, 0, 20},
		{108, 110, 288, 0, 710, 40}, {111, 113, 451, 499, 286, 100}, {117, 117, 364, 533, 0, 70},
		{119, 119, 451, 499, 286, 80}, {120, 120, 678, 479, 0, 40}, {142, 142, 400, 365, 0, 50},
		{145, 145, 786, 754, 0, 70}, {146, 146, 800, 533, 0, 90}, {152, 152, 408, 452, 0, 60},
		{155, 155, 1217, 400, 0, 60}, {156, 156, 1217, 400, 0, 80}, {157, 157, 1217, 400, 0, 60},
		{158, 158, 1217, 400, 0, 50}, {159, 159, 1217, 400, 0, 100}, {160, 160, 300, 498, 0, 80},
		{161, 161, 300, 498, 0, 100}, {162, 163, 291, 1000, 0, 15}
	};
	static const Source yacht[] = {
		{30, 30, 1453, 100, 435, 40}, {33, 33, 253, 100, 510, 40}, {36, 37, 1148, 400, 434, 100},
		{38, 38, 1148, 400, 434, 90}, {39, 39, 1148, 400, 434, 100}, {40, 41, 600, 400, 1000, 60},
		{42, 43, 600, 800, 1000, 60}, {44, 44, 600, 400, 1000, 60}, {60, 60, 1000, 1000, 470, 80},
		{67, 67, 620, 200, 470, 70}, {68, 69, 320, 200, 470, 100}, {70, 72, 1245, 100, 495, 80},
		{73, 73, 1245, 100, 495, 50}, {76, 79, 1245, 100, 495, 80}, {83, 83, 1222, 200, 800, 60},
		{84, 87, 1222, 200, 470, 100}, {88, 89, 1002, 200, 470, 100}, {91, 91, 590, 200, 511, 80},
		{92, 92, 159, 100, 255, 100}, {93, 93, 100, 100, 102, 80}, {94, 94, 1402, 200, 470, 100},
		{95, 95, 414, 200, 292, 80}, {96, 96, 740, 200, 363, 100}, {99, 99, 100, 200, 292, 100},
		{101, 101, 200, -400, 800, 100}, {102, 102, 1240, 200, 363, 100}, {118, 118, 512, 0, 1024, 100},
		{120, 121, 1000, 0, 600, 100}, {122, 123, 1500, 0, 600, 100}, {129, 129, 800, 100, 360, 20},
		{132, 132, 500, 200, 471, 60}, {133, 133, 374, 200, 360, 60}, {134, 134, 374, 200, 360, 40},
		{135, 137, 1000, 100, 500, 80}, {139, 139, 662, 200, 471, 60}, {144, 144, 1210, 100, 442, 50},
		{145, 145, 1453, 600, 435, 100}, {150, 151, 300, 100, 50, 100}, {152, 152, 762, 100, 100, 100},
		{153, 153, 400, 100, 50, 60}, {154, 154, 400, 100, 50, 80}, {155, 156, 600, 300, 100, 60},
		{157, 158, 1441, 400, 500, 100}, {160, 160, 512, 10, 500, 100}
	};
	static const Source pirates[] = {
		{31, 33, 951, 100, 20, 90}, {34, 36, 436, 150, 100, 80},
		{37, 37, 1050, 250, 100, 80}, {38, 38, 1050, 150, 100, 100}, {40, 40, 500, 0, 100, 100},
		{41, 41, 420, 0, 100, 100}, {42, 42, 500, 0, 100, 100}, {43, 43, 250, 0, 100, 100},
		{44, 44, 700, 0, 100, 100}, {45, 45, 500, 0, 100, 100}, {46, 47, 100, 0, 100, 100},
		{48, 48, 300, 0, 100, 70}, {49, 49, 800, 0, 100, 70}, {50, 50, 800, 80, 511, 80},
		{51, 51, 800, 80, 511, 100}, {52, 52, 800, 0, 100, 80}, {53, 53, 800, 80, 511, 100},
		{54, 54, 100, 80, 511, 100}, {55, 55, 150, 0, 100, 70}, {56, 56, 400, 80, 511, 80},
		{57, 57, 400, 8, 511, 100}, {58, 58, 400, 0, 100, 80}, {62, 62, 0, 20, 400, 70},
		{63, 63, 0, 20, 20, 100}, {64, 64, 700, 150, 100, 100}, {65, 69, 0, 20, 400, 100},
		{70, 70, 800, 10, 60, 100}, {71, 78, 700, 150, 100, 100}, {80, 83, 512, 20, 60, 80},
		{84, 85, 512, 20, 60, 100}, {90, 92, 512, 50, 400, 100}, {93, 93, 512, 50, 400, 60},
		{94, 94, 512, 50, 400, 30}, {95, 95, 512, 50, 400, 60}, {96, 96, 512, 50, 400, 50},
		{121, 129, 512, 0, 12, 100}, {130, 130, 800, 100, 20, 90}, {131, 131, 800, 100, 20, 60},
		{132, 133, 800, 100, 20, 70}, {140, 140, 600, 50, 100, 20}, {141, 147, 600, 50, 100, 100},
		{160, 165, 150, 50, 400, 100}
	};
	static const struct {
		const Source *sources;
		uint count;
	} banks[] = {
		{nullptr, 0}, {jungle, ARRAYSIZE(jungle)}, {island, ARRAYSIZE(island)}, {temple, ARRAYSIZE(temple)},
		{alaska, ARRAYSIZE(alaska)}, {yacht, ARRAYSIZE(yacht)}, {pirates, ARRAYSIZE(pirates)}
	};

	if (_room->id == kTowerRoof && (index == 62 || index == 64))
		return playAt(index, 400, 0, 400, index == 62 ? 179 : 255);
	if (_room->id == kTank && index == 61)
		return playAt(index, _listener.x, _listener.y, 0, 230);
	if (_room->id == kLaunch && (index == 97 || index == 98 || index == 100)) {
		// The close-up replaces the first loop with a one-shot on the same channel.
		Ambience &launch = _ambience[2];
		launch.sample = index;
		return play("RESOURCE.S05", index, Audio::Mixer::kSFXSoundType, launch.channel, index == 100 ? 102 : 204, index != 98);
	}
	if (_room->id == kBeachBar && index == 213)
		return playAt(index, 718, 0, 542, 255);
	if (_room->id == kPhotoStand && index >= 150 && index <= 152)
		return playAt(index, 1092, 100, 420, 255);
	const auto &bank = banks[_chapter];
	for (uint i = 0; i < bank.count; ++i) {
		const Source &source = bank.sources[i];
		if (index >= source.first && index <= source.last)
			return playAt(index, source.x, source.y, source.z, (source.volume * 255 + 50) / 100);
	}
	return playAt(index, _listener.x, _listener.y, 400, 128);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
