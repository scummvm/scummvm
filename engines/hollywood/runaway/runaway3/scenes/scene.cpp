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

#include "common/debug.h"
#include "common/system.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

const Room *RunawayEngine::findRoom(uint id) const {
	if (_demo && id == kBedroom)
		return &kDemoBedroom;

	static const Room *const rooms[] = {
		&kScene1010, &kScene1020, &kScene1030, &kScene1040, &kScene1050, &kScene1060,
		&kScene1070, &kScene1080, &kScene1090, &kScene1100, &kScene1110, &kScene1120,
		&kScene2010, &kScene2020, &kScene2030, &kScene2040, &kScene2050, &kScene2070,
		&kScene2080, &kScene2100, &kScene2110, &kScene2120, &kScene2130, &kScene2140,
		&kScene2150, &kScene2160, &kScene2190, &kScene2200, &kScene2990,
		&kScene3010, &kScene3020, &kScene3030, &kScene3060, &kScene3070,
		&kScene3080, &kScene3090, &kScene3100, &kScene3110, &kScene3120, &kScene3150,
		&kScene5010, &kScene5030, &kScene5040,
		&kScene6010, &kScene6020, &kScene6030, &kScene6040, &kScene6050, &kScene6060,
		&kScene6070, &kScene6100, &kScene6110, &kScene7010};
	for (const Room *room : rooms) {
		if (room->id == id)
			return room;
	}
	return nullptr;
}

bool RunawayEngine::loadBackground(const Room &room, uint chunk) {
	Common::Array<byte> pixels;
	return _archive.readVariableChunk(chunk, pixels) && decodeRunawaySurface(pixels, room.width, room.height, _background);
}

bool RunawayEngine::loadRoom(const Room &room) {
	_graphics.clear();
	_mask.clear();
	_maps.clear();
	_routes.clear();
	_archive.close();
	uint background = room.backgroundChunk;
	if (room.id == kRooftop && _state.flags[kChapter6Phase] >= 2)
		background = 8;
	if (room.id == kPhotos && _state.flags[kHospitalPhase])
		background = 2;
	if (room.id == kTreatment && _state.flags[kPoolState] == 1)
		background = 28;
	if (room.id == kDucts)
		background = _state.flags[kDuctEntrance];
	if (room.id == kCabinExterior && _state.flags[kGabboAtBridge])
		background = 20;
	if (room.id == kBasement)
		background = _state.flags[kAngelFell] ? 3 : _state.flags[kRiggedAngel] ? (_state.flags[kRiggedStone] ? 2 : 1) : 0;
	if (!_archive.open(Common::Path(room.archive), room.chunkCount, true) || !loadBackground(room, background))
		return false;
	if (room.id == kCabinBedroom && _state.flags[kLaptopConnected] && !placeCabinLaptop())
		return false;
	return loadWalkMap(room);
}

bool RunawayEngine::loadWalkMap(const Room &room) {
	// A scene can replace the mask without changing rooms.
	_hotspotForceRedraw = true;
	uint mask = room.maskChunk;
	uint routes = room.routeChunk;
	// These archives supply a new mask, colour tables and routes as a set.
	if (room.id == kTreatment && _state.flags[kPoolState] == 1) {
		mask = 4;
		routes = 6;
	} else if (room.id == kBasement && _state.flags[kAngelFell]) {
		mask = 7;
		routes = 9;
	} else if ((room.id == kCryptExterior && _state.flags[kAgathaOutside]) ||
			(room.id == kCemeteryEntrance && _state.flags[kLuanneLeft])) {
		mask = 4;
		routes = 6;
	} else if (room.id == kCorridor && _state.flags[kHospitalPhase]) {
		// Chuck is gone. Ernie leaves the corridor to cover for Palmer.
		if (_state.flags[kHospitalPhase] == kMedicated) {
			mask = 35;
			routes = 37;
		}
	} else if (room.id == kCorridor && _state.flags[kChuckState]) {
		mask = _state.flags[kChuckState] == 1 ? 29 : 32;
		routes = mask + 2;
	} else if (room.id == kRecreation && _state.flags[kBoardState] == 3 && _state.flags[kGaveMint]) {
		mask = 4;
		routes = 6;
	}
	// The chapel and incinerator entrances extend below the background.
	uint maskHeight = room.height;
	if (room.id == kChapel)
		maskHeight = 900;
	else if (room.id == kIncinerator)
		maskHeight = 820;
	else if (room.id == kIroningRoom)
		maskHeight = kHeight;
	if (mask && !loadRunawayMask(_archive, room.width, maskHeight, _mask, _maps, mask))
		return false;
	return !routes || (_archive.chunkSize(routes) == 51 * 51 * (80 + 49) &&
		_archive.readVariableChunk(routes, _routes));
}

void RunawayEngine::enter(SceneId id, Common::Point position, byte facing, bool startAmbience) {
	if (!running())
		return;
	const Room *room = findRoom(id);
	if (!room || !loadBank(id) || !loadRoom(*room)) {
		fail("Cannot load a Runaway 3 scene");
		return;
	}
	debugC(1, kDebugScene, "Runaway 3: room %d, position (%d, %d)", id, position.x, position.y);
	const bool stayOutside = isCemeteryExterior(id) && isCemeteryExterior(_state.room);
	const bool stayInCrypt = (id == kCrypt && _state.room == kAngel) || (id == kAngel && _state.room == kCrypt);
	// Ernie's two music channels play only at the cemetery entrance.
	if (_state.room == kCemeteryEntrance && !_state.flags[kLuanneLeft]) {
		_music.stop();
		_musicCue.stop();
	}
	const bool stayInAlley = isAlleyExterior(id) && isAlleyExterior(_state.room);
	const bool changeScore = (id / 1000 == 6 && id != _state.room && !stayInAlley) ||
		(isChapter1(id) && !stayOutside && !stayInCrypt) ||
		(isChapter3(id) && (id == kPhoneCall || id == kSheriff || _state.room == kSheriff ||
			isCabinExterior(id) != isCabinExterior(_state.room)));
	if (id == kDucts || id == kGrille || id == kBars)
		_music.stop();
	if (changeScore || id == kBedroom || _state.room == kBedroom || id == kCasino || _state.room == kCasino ||
			id == kPalmer || _state.room == kPalmer || id == kSession)
		_music.stop();
	stopFightDialogue();
	stopAmbientSpeech();
	_quicklePhase = kQuiet;
	_quickleFrame = 0;
	if (!stayOutside && !stayInCrypt)
		_musicCue.stop();
	if (changeScore || id / 1000 != _state.room / 1000 || id == kSession || (!_demo && id / 1000 == 2)) {
		for (SoundChannel &channel : _ambience)
			channel.stop();
	}
	_state.room = id;
	if (startAmbience && !stayInCrypt)
		updateAmbience();
	_state.position = position;
	_state.facing = facing;
	_walk.reset(position);
	_camera = Common::Point(0, position.y >= kHeight ? _background.h - kHeight : 0);
	if (id == kTreatment || id == kCemeteryPath || id == kGallery || id == kCemeteryEntrance || id == kCabinExterior)
		updateCamera();
	else
		setCameraX(position.x - kWidth / 2);
	_idleFrame = _idleWait = 0;
	_npcFrame = _actorTime = 0;
	if (id == kCamp)
		_npcFrame = 56;
	if (id == kGrave)
		_ravenDelay = _random.getRandomNumberRng(16, 34) * 12;
	if (id == kWorkshop) {
		_stoveFrame = _state.flags[kStoveLit] ? 40 : 0;
		_luanneCold = _luanneShivered = false;
		resetLuanneDelay();
	}
	if (id == kCorridor) {
		_steamFrame = _chuckFrame = _gestureRepeats = 0;
		_chuckReverse = false;
		_corridorDelay = !_state.flags[kHospitalPhase] && _state.flags[kChuckState] == 2 ? _random.getRandomNumberRng(1, 30) * 1000 / kChapter2FrameTime :
			_random.getRandomNumberRng(36, 74) * 3;
	}
	if (id == kRecreation)
		initRecreation();
	_npcReverse = _idleReverse = false;
	_inventory = false;
	_toolbarTime = 0;
	_held = _spot = 0;
	_verb = kLook;
	if (!_speaking)
		_subtitle.clear();
	_time = _commandTime = _radiatorTime = _system->getMillis();
	if (isChapter1(id))
		_cemeteryCommands = CemeteryCommands();
	_radiatorAction = _scalesAction = _pokerTableAction = 0;
	_sinkholeAction = 0;
	_markerActions = 0;
	_photoBoardAction = _demo || (!_state.flags[kCasinoUnlocked] && _state.flags[kUsedPhotoBoard] == 1);
	if (id == kLadder)
		_phoneAction = _random.getRandomBit();
	if (id == kLaundry)
		_washerAction = _random.getRandomBit();
	if (id == kOffice) {
		_officeCoffee = _random.getRandomNumberRng(21, 49) * 1000;
		_officeTurn = _random.getRandomNumberRng(16, 74) * 1000;
		_officeSequence = _officeStep = _officePause = _officeIdle = 0;
	}
}

void RunawayEngine::setCameraX(int x) {
	// Some cemetery backgrounds extend past the edges of the visible scene.
	if (_state.room == kTreatment && _state.flags[kPoolState] == 1)
		_camera.x = _background.w - kWidth;
	else if (_state.room == kGrave)
		_camera.x = 0;
	else if (_state.room == kCemeteryEntrance)
		_camera.x = CLIP(x, 0, 608);
	else if (_state.room == kCemeteryPath)
		_camera.x = CLIP(x, 60, 310);
	else
		_camera.x = CLIP<int>(x, 0, MAX(0, _background.w - kWidth));
}

void RunawayEngine::updateCamera() {
	const int x = _state.position.x;
	if (_state.room == kTreatment) {
		// The close-up at the bottom of the pool has a fixed viewport.
		_camera.y = _state.flags[kPoolState] == 1 ? 360 : CLIP<int>(_state.position.y - 366, 0, 360);
		setCameraX(x - kWidth / 2);
	} else if (_state.room == kCemeteryPath) {
		// Gina's walk between x=200 and x=1390 spans the entire camera range.
		setCameraX(60 + ((x - 200) * 250 + 595) / 1190);
	} else if (_state.room == kGallery) {
		setCameraX(((x - 100) * 344 + 712) / 1424);
		_camera.y = CLIP(((_state.position.y - 70) * 160 + 362) / 725, 0, 160);
	} else if (_state.room == kCabinExterior) {
		setCameraX(((x - 200) * 544 + 712) / 1424);
	} else if (_state.room == kCemeteryEntrance) {
		setCameraX(((x - 600) * 608 + 400) / 800);
	} else if (_background.w > kWidth) {
		setCameraX(CLIP<int>(_camera.x, x - kWidth + 320, x - 320));
	}
}

byte RunawayEngine::walkZone() const {
	const Common::Point &pos = _state.position;
	const uint pixel = pos.y * _background.w + pos.x;
	return pixel < _mask.size() ? _maps[_mask[pixel]] : 0;
}

float RunawayEngine::playerScale(Common::Point pos) const {
	// Perspective planes from the room's reference points, in thousandths.
	float scale = 800;
	switch (_state.room) {
	case kCabinExterior:
		if (pos.y < 250)
			scale = 3.0f * pos.y - 630;
		else if (pos.y < 386)
			scale = 1.04286f * pos.y - 140.71428f;
		else
			scale = 1.55814f * pos.y - 341.67441f;
		return CLIP(scale, 60.0f, 1000.0f) / 1000;
	case kCabinBedroom:
		scale = 1.50376f * pos.y + (pos.x < 871 ? 0.05976f * pos.x + 54.39815f : -0.02187f * pos.x + 125.41708f);
		break;
	case kCabinInterior:
		if (pos.y < kHeight)
			scale = 0.05453f * pos.x + 0.39353f * pos.y + 307.91033f;
		else
			scale = MIN(1000.0f, 0.00106f * pos.x + 3.88919f * pos.y - 4041.00268f);
		break;
	case kCabinHallway:
		scale = -0.01092f * pos.x + 2.38121f * pos.y - 541.12507f;
		break;
	case kBackPorch:
		if (findRunawayLight(pos, _background.w, _mask, _maps) == 24)
			scale = pos.x < 751 ? 320 + (pos.x - 533) * 30.0f / 218 : 350 + (pos.x - 751) * 150.0f / 334;
		else
			scale = (pos.y < 515 ? 400 + (pos.y - 392) * 350.0f / 123 : 750 + (pos.y - 515) * 206.0f / 184) +
				(pos.x - 673) * 0.175f;
		break;
	case kCabinBathroom:
		scale = 0.2607f * pos.x + 3.26537f * pos.y - 950.94251f;
		break;
	case kGrave:
		scale = 1.69082f * pos.y - 215.70049f;
		break;
	case kCemeteryPath:
		scale = pos.y < 355 ? 0.25974f * pos.y + 47.79221f : 0.36364f * pos.y + 10.90909f;
		return CLIP(scale, 100.0f, 200.0f) / 1000;
	case kGallery:
		scale = -0.055559f * pos.x + 1.507713f * pos.y - 528.82846f;
		return CLIP(scale, 100.0f, 1000.0f) / 1000;
	case kChapel:
		scale = -0.00161f * pos.x + 0.824997f * pos.y + 130.26346f;
		break;
	case kWorkshop:
		scale = 1.41414f * pos.y + 176.9697f;
		break;
	case kCemeteryEntrance:
		scale = -0.042816f * pos.x + 1.873796f * pos.y - 173.2444f;
		return CLIP(scale, 100.0f, 1000.0f) / 1000;
	case kCryptExterior:
		scale = pos.y > 1050 ? 1.53846f * pos.y - 1275.38464f : 0.8f * pos.y - 500;
		break;
	case kCrypt:
		if (pos.y < 451)
			scale = 2.89474f * pos.y - 697.63159f;
		else if (pos.y < 629)
			scale = 2.13483f * pos.y - 355.67416f;
		else
			scale = 1.875f * pos.y - 192.5f;
		break;
	case kBasement:
		scale = MIN(1000.0f, -0.159667f * pos.x + 1.34144f * pos.y - 208.563f);
		break;
	case kUrnChamber:
		scale = 0.91743f * pos.y + 340.367f;
		break;
	case kConstruction:
		if (pos.x >= 887 && pos.y <= 484)
			scale = -0.22619f * pos.x + 518.631f;
		else
			scale = MIN(1000.0f, 0.072072f * pos.x + 2.029279f * pos.y - 727.119f);
		break;
	case kRooftop:
		if (pos.x < 528)
			scale = -0.036364f * pos.x + 459.2f;
		else if (pos.x < 703)
			scale = -0.028571f * pos.x + 455.086f;
		else if (pos.x < 802)
			scale = -0.050505f * pos.x + 470.505f;
		else
			scale = -0.039526f * pos.x + 461.7f;
		break;
	case kScaffold:
		if (pos.y >= 820)
			return 0.84f;
		scale = pos.x < 702 ? 0.047414f * pos.x + 336.716f : -0.021212f * pos.x + 384.891f;
		break;
	case kFinnegan:
		scale = 0.316456f * pos.x + 628.165f;
		break;
	case kLaundry:
		if (pos.y >= 1183)
			scale = 0.606838f * pos.y - 388.889f;
		else if (pos.y >= kHeight)
			scale = 1.490566f * pos.y - 1434.340f;
		else if (pos.y < 300)
			scale = (281 - pos.y) * 70.0f / 11 + 270;
		else
			scale = MIN(1000.0f, -0.193208f * pos.x + 1.809308f * pos.y - 326.939f);
		break;
	case kAlley:
		if (pos.y < 436)
			scale = 4.84127f * pos.y - 1690.794f;
		else if (pos.y < 486)
			scale = 4 * pos.y - 1324;
		else
			scale = 2.06522f * pos.y - 383.696f;
		break;
	case kLadder:
		if (_state.flags[kChapter6Phase] && pos.y < kHeight)
			scale = CLIP(5833.14f - 0.80982f * pos.x - 8.27586f * pos.y, 280.0f, 1000.0f);
		else
			scale = MIN(1000.0f, 0.12618f * pos.x + 1.49431f * pos.y - 1186.162f);
		break;
	case kTent:
		if (pos.y < kHeight)
			scale = -0.16043f * pos.x + 3.72549f * pos.y - 1497.701f;
		else if (pos.y < 1376)
			scale = 1.03306f * pos.y - 421.488f;
		else
			scale = 1.6129f * pos.y - 1220.968f;
		break;
	case kCamp:
		scale = 1.23457f * pos.y - 270.370f;
		break;
	case kIroningRoom:
		scale = 0.04901f * pos.x + 2.12633f * pos.y - 384.557f;
		break;
	case kTreatment:
		if (_state.flags[kPoolState] == 1)
			scale = 0.32782f * pos.y - 0.00214f * pos.x + 137.88714f;
		else if (pos.x >= 1112 || pos.y > 586)
			scale = 0.31292f * pos.y + 0.16592f * pos.x - 47.87088f;
		else
			scale = 0.19137f * pos.y - 0.02971f * pos.x + 240.89152f;
		return CLIP(scale, 200.0f, 1000.0f) / 1000;
	case kKurgan:
		scale = pos.y < 872 ? 2.58333f * pos.y - 1392.66663f : 3.58974f * pos.y - 2270.25635f;
		return MAX(550.0f, scale) / 1000;
	case kGrille:
		scale = 2.1771f * pos.y + 0.019f * pos.x - 403.57f;
		return CLIP(scale, 160.0f, 1000.0f) / 1000;
	case kCorridor:
		if (pos.x < 1368)
			scale = 0.082f * pos.x + 3.1024f * pos.y - 1081.52f;
		else
			scale = -0.0341f * pos.x + 3.2656f * pos.y - 1022.09f;
		break;
	case kCasino:
		if (pos.y < 581)
			scale = 2.64151f * pos.y - 674.717f;
		else if (pos.y < 613)
			scale = 4.375f * pos.y - 1681.875f;
		else
			scale = 1.14943f * pos.y + 295.402f;
		break;
	case kIncinerator:
		scale = -0.09893f * pos.x + 0.63116f * pos.y - 32.146f;
		break;
	case kRecreation:
		if (pos.y < 502)
			scale = 7.21053f * pos.y - 3022.684f;
		else if (pos.y < kHeight)
			scale = MIN(1000.0f, -0.03323f * pos.x + 2.67032f * pos.y - 719.047f);
		else
			scale = 2.69886f * pos.y - 2535.653f + 0.02f * (pos.x - 170);
		break;
	case kBedroom:
		if (pos.y < kHeight)
			scale = -0.152f * pos.x + 1.2334f * pos.y + 340.71f;
		else
			scale = MIN(1000.0f, 3.1818f * pos.y - 3298.64f);
		break;
	default:
		break;
	}
	return CLIP(scale, 280.0f, 1100.0f) / 1000;
}

void RunawayEngine::walkInView(Common::Point target, byte facing, uint32 speech, bool freeWalk) {
	if (!running())
		return;
	Common::Array<byte> floor;
	if (freeWalk && (_state.room == kAwning || _state.room == kGoldenChicken || (_state.room == kLaundry && _state.flags[kUsingLaundryWindow])))
		return;
	if (freeWalk && (_state.room == kConstruction || _state.room == kCorridor || _state.room == kCabinBedroom || _state.room == kCabinExterior)) {
		// Some zones are reserved for scripted walks through exits.
		floor = _maps;
		for (uint i = 0; i < 256; ++i) {
			const byte zone = floor[i];
			if ((_state.room == kConstruction && zone >= 2 && zone <= 6 && (zone != 4 || _state.flags[kPlateRaised])) ||
					(_state.room == kCorridor && zone >= 4 && zone <= 6) ||
					(_state.room == kCabinBedroom && (zone == 3 || zone == 6)) ||
					(_state.room == kCabinExterior && (zone == 8 || zone == 9 || zone > 29 ||
						(_state.flags[kGabboAtBridge] && zone <= 2))))
				floor[i] = 0;
		}
	}
	const RunawayWalkMap map(_background.w, _mask.size() / _background.w, _mask, floor.empty() ? _maps : floor, &_routes, 51,
			_walk.active() ? _walk.zone() : 0);
	if (freeWalk) {
		if (_state.room == kScaffold)
			target.x = CLIP<int>(target.x, 692, 1094);
		else if (_state.room == kGallery)
			target.x = CLIP<int>(target.x, 386, 1238);
		else if (_state.room == kChapel)
			target.x = CLIP<int>(target.x, 350, _state.flags[kTrapdoorOpen] ? 912 : 1005);
		else if (_state.room == kCemeteryEntrance)
			target.x = MAX<int>(target.x, _state.flags[kLuanneLeft] ? 175 : 506);
		else if (_state.room == kWorkshop)
			target.x = CLIP<int>(target.x, 298, 794);
		else if (_state.room == kCabinBedroom)
			target.x = MIN<int>(target.x, 1285);
		else if (_state.room == kCabinBathroom)
			target.x = MAX<int>(target.x, 146);
		else if (_state.room == kCabinHallway)
			target.x = CLIP<int>(target.x, 341, 1466);
		else if (_state.room == kBackPorch)
			target.x = CLIP<int>(target.x, 150, 1080);
		else if (_state.room == kCabinInterior)
			target.x = _camera.y ? CLIP<int>(target.x, 12, 1203) : MIN<int>(target.x, 947);
		else if (_state.room == kCabinExterior && _state.flags[kGabboAtBridge]) {
			if (target.x < 987) {
				approachGabbo();
				return;
			}
			target.x = MAX<int>(target.x, 1339);
		}
		if (!map.projectToFloor(target) || target.y < _camera.y || target.y >= _camera.y + kHeight)
			return;
		if (_walk.active() && target == _walk.waypoints().back().position) {
			_walk.finish(_state.position, _state.facing);
			updateCamera();
			return;
		}
	}
	if (_state.room == kBackPorch && target.x >= 0 && target.x < _background.w && target.y >= 0 && target.y < _background.h) {
		// The steps separate the raised porch from the yard. The two
		// landing points have their own animations in each direction.
		const bool up = _maps[_mask[target.y * _background.w + target.x]] == 1;
		if (up != (walkZone() == 1)) {
			const Common::Point porch(709, 344), yard(673, 392);
			const Common::Point landing = up ? yard : porch;
			if (_state.position != landing)
				walkSegment(map, landing, up ? 1 : 5, 0);
			animate(up ? 8 : 10);
			_state.position = up ? porch : yard;
			_state.facing = up ? 1 : 5;
		}
	}
	if (_state.room == kLaundry && !_camera.y && _animation < 0 && target.x >= 0 && target.x < kWidth &&
			target.y >= 0 && target.y < kHeight) {
		const bool up = _maps[_mask[target.y * kWidth + target.x]] == 2;
		if (up != (_state.flags[kFreightLiftUp] != 0))
			rideFreightLift(up);
	}
	// Floor clicks leave the event loop in control. Scripted actions wait for arrival.
	if (freeWalk)
		startWalk(map, target, facing);
	else
		walkSegment(map, target, facing, speech);
}

void RunawayEngine::startWalk(const RunawayWalkMap &map, Common::Point target, byte facing) {
	// A new destination mid-stride continues from the current walking cel.
	if (!_walk.active())
		_walk.reset(_state.position);
	_walk.findPath(map, target);
	for (RunawayWalkWaypoint &waypoint : _walk.waypoints())
		waypoint.scale = playerScale(waypoint.position);
	_walk.start(_state.facing, facing, playerScale(_state.position), RunawayWalkPath::kTurtle);
}

void RunawayEngine::stopWalk() {
	if (!_walk.active())
		return;
	_walk.clear();
	// The horizontal directions have no standing poses.
	if (_state.facing == 2 || _state.facing == 6)
		_state.facing = _state.facing == 2 ? 3 : 5;
}

void RunawayEngine::walkSegment(const RunawayWalkMap &map, Common::Point target, byte facing, uint32 speech, bool npc) {
	startWalk(map, target, facing);
	if (speech)
		speak(speech, npc);
	while (running() && _walk.active()) {
		if (poll(false))
			_walk.finish(_state.position, _state.facing);
		tick();
	}
	updateCamera();
}

void RunawayEngine::walkTo(int x, int y, byte facing) {
	if (_state.room == kLaundry && ((y >= kHeight) != (_camera.y != 0)))
		turnInLaundry();
	if (_state.room == kRecreation && ((y >= kHeight) != (_camera.y != 0)))
		turnInRecreation();
	if (_state.room == kCabinInterior && ((y >= kHeight) != (_camera.y != 0)))
		turnInCabin(y >= kHeight);
	if (_state.room == kBedroom && ((y >= kHeight) != (_camera.y != 0)))
		switchView();
	walkInView(Common::Point(x, y), facing);
}

byte RunawayEngine::hotspotAt(Common::Point pos) const {
	int right = pos.x + 1;
	return hotspotRun(pos, right);
}

byte RunawayEngine::hotspotRun(Common::Point pos, int &right) const {
	if (!_screen.getBounds().contains(pos) || _mask.empty())
		return 0;
	if (sheriffAvailable() && pos.y >= 640 && pos.y < 704) {
		if (pos.x < 1200)
			right = MIN(right, 1200);
		else if (pos.x < 1264) {
			right = MIN(right, 1264);
			return kSheriffButton;
		}
	}
	if (_toolbarTime && pos.y < 132) {
		static const int edges[] = {394, 490, 586, 694, 790, 886};
		for (uint i = 0; i < ARRAYSIZE(edges); ++i) {
			if (pos.x < edges[i]) {
				right = MIN(right, edges[i]);
				if (i)
					return kHelpButton + i - 1;
				break;
			}
		}
	}
	const int left = pos.x;
	pos += _camera;
	const uint pixel = pos.y * _background.w + pos.x;
	if (pixel >= _mask.size())
		return 0;
	if (_state.room == kTent && pos.y >= (_camera.y ? kHeight + 105 : 105)) {
		const int edge = _camera.y ? 631 : 898;
		if (pos.x < edge) {
			right = MIN(right, edge - _camera.x);
			if (_camera.y)
				return kTurnAround;
		} else if (!_camera.y) {
			return kTurnAround;
		}
	}

	// Within a row the remaining hotspots depend only on the mask colour.
	const byte *run = _mask.data() + pixel;
	const byte color = *run;
	if (right > left + 1) {
		const int length = MIN<uint>(right - left, _mask.size() - pixel);
		int i = 1;
		while (i < length && run[i] == color)
			++i;
		right = left + i;
	}
	const byte spot = _maps[256 + color];
	if (_state.room == kOffice && spot == 3 && _npcFrame >= 56 && _npcFrame < 75)
		return 0;
	if (isChapter1(_state.room))
		return chapter1Spot(spot);
	if (_state.room == kCabinInterior && (_maps[color] == (_camera.y ? 18 : 17) ||
			(!spot && pos.y - _camera.y >= kHeight - 38)))
		return kTurnAround;
	if (isChapter3(_state.room))
		return chapter3Spot(spot);
	if (_state.room == kTreatment) {
		if (spot == 6 && hasItem(kBowl))
			return 7;
		if (spot == 2 && _state.flags[kTakenShackles])
			return 4;
		if ((spot == 12 && hasItem(kForceps)) || (spot == 13 && (hasItem(kHose) || _state.flags[kPoolDrawer] == 2)))
			return 0;
	}
	if (_state.room == kDucts) {
		if (spot > 4)
			return spot == _spot + 4 ? _spot : 0;
		if (spot == 4 && !_state.flags[kFoundTreatment])
			return 0;
	}
	if (_state.room == kBars) {
		if (spot == 3 && !_state.flags[kAttachedShackles])
			return 0;
		if (spot == 6)
			return _state.flags[kAttachedShackles] ? 3 : 2;
	}
	if (_state.room == kRecreation) {
		if (_maps[color] == (_camera.y ? 12 : 8))
			return kTurnAround;
		return recreationSpot(spot);
	}
	if (_state.room == kCasino) {
		if (spot == 9 && (!_state.flags[kSeenScales] || hasItem(kWeight)))
			return 4;
		if (spot == 5 && (hasItem(kTube) || _state.flags[kVacuumState]))
			return 8;
	}
	if (_state.room == kTent && spot == 8)
		return 0;
	if (_state.room == kLadder) {
		if (_camera.y && spot >= 7)
			return 0;
		if (!_camera.y && spot != 2 && spot < 7)
			return 0;
	}
	if (_state.room == kConstruction) {
		if (spot == 2 && !_state.flags[kPlateRaised])
			return 0;
		if (spot == 4 || spot == 5)
			return _state.flags[kPlateRaised] ? 5 : spot == 4 ? 4 : 0;
		if (spot == 7 && _state.flags[kTakenHammer])
			return 0;
		if (spot == 8)
			return _state.flags[kTakenRubble] ? 0 : 6;
	}
	if (_state.room == kRooftop) {
		if (_state.flags[kChapter6Phase] == 1) {
			if (spot >= 9)
				return 2;
			if (spot == 3 || spot == 4)
				return 0;
		} else {
			if (spot == 9)
				return 0;
			if (spot == 2 || spot == 10)
				return 3;
			if (spot == 11)
				return 4;
		}
	}
	if (_state.room == kScaffold && spot == 4 && _state.flags[kTakenIronHook])
		return 0;
	if (_state.room == kGoldenChicken) {
		if (spot == 2 && _state.flags[kTestedRubble] == 2)
			return 0;
		if (spot == 3 && (_state.flags[kTestedRubble] != 2 || _state.flags[kTakenBills]))
			return 0;
	}
	if (_state.room == kLaundry) {
		if (_state.flags[kUsingLaundryWindow]) {
			if ((spot == 16 || spot == 20) && !_state.flags[kFoundScarf])
				return 16;
			if (spot == 17 || spot == 20)
				return 17;
			return spot == 15 ? 15 : 0;
		}
		if (_maps[color] == (_camera.y ? 7 : 6) || (!spot && pos.y - _camera.y >= kHeight - 38))
			return kTurnAround;
		if (spot == 18 || spot == 19)
			return spot == (_state.flags[kFreightLiftUp] ? 19 : 18) ? 5 : 0;
		if (spot == 7 && !_state.flags[kIronedSuit])
			return 0;
		if (spot >= 15)
			return 0;
	}
	if (_state.room == kIroningRoom) {
		// The cord and funnel appear on the second visit in chapter 6.
		if (spot == 8 && (!_state.flags[kChapter6Phase] || _state.flags[kTakenCord]))
			return 0;
		if (spot == 9 && (!_state.flags[kChapter6Phase] || _state.flags[kTakenFunnel]))
			return 0;
		if (spot == 4 && (!_state.flags[kMarkedScarf] || hasItem(kIron)))
			return 0;
		if (spot == 6 && (!_state.flags[kBucketOnWindow] || _state.flags[kChapter6Phase]))
			return 1;
	}
	if (_state.room == kBedroom) {
		// Walking into either foreground strip reverses the camera.
		if (_maps[color] == (_camera.y ? 5 : 4) || pos.y - _camera.y >= kHeight - 38)
			return kTurnAround;
		if (!_demo) {
			// After the performance Marcelo is asleep in the other bed.
			const bool asleep = !_state.flags[kHospitalPhase] && _state.flags[kCasinoUnlocked];
			const bool miming = _state.flags[kHospitalPhase] != kFirstVisit;
			if (miming && spot >= 26 && spot <= 31 && _state.flags[kMime] != 4 && _state.flags[kMime] != 7)
				return 26;
			switch (spot) {
			case 1:
			case 22:
			case 23: if (asleep || miming) return 0; break;
			case 13:
			case 14: if (asleep || miming) return 11; break;
			case 21: if (asleep || miming) return 5; break;
			case 24:
			case 25: if (asleep || miming) return 18; break;
			case 17:
			case 26: return miming ? spot : 0;
			case 27: return 0;
			case 28: return 15;
			case 29: return miming ? 26 : 19;
			case 30: return 19;
			case 31: return miming ? 26 : 16;
			case 32: return asleep ? 27 : 4;
			case 33: return asleep ? 27 : 5;
			case 34: return asleep ? 27 : 8;
			case 35: return asleep ? 27 : 0;
			default: break;
			}
		}
		// Marcelo uncovers parts of the poster and the wardrobe as he sits.
		const bool seated = _npcFrame >= 116 && _npcFrame <= 121;
		switch (spot) {
		case 10: return 18;
		case 13: return seated ? 11 : 1;
		case 14:
		case 21: return 1;
		case 23: return seated ? 0 : 22;
		case 24: return 22;
		case 25: return seated ? 18 : 22;
		case 29: return 19;
		default: break;
		}
	}
	if (_state.room == kCorridor && spot == 9 && (!useFullHospitalActions() || !_state.flags[kQuickleState]))
		return 17;
	return spot;
}

Common::U32String RunawayEngine::hotspotName(byte id) const {
	if (_state.room == kRooftop && id == 6 && _state.flags[kChapter6Phase] >= 2)
		return _strings.caption(1, roomNumber(kRooftop), 15);
	if (_state.room == kIroningRoom && id == 11)
		return _strings.caption(1, roomNumber(kIroningRoom), _state.flags[kSeenChute] ? 21 : 20);
	if (id == kSheriffButton)
		return _strings.caption(1, roomNumber(kSheriff), 30);
	if (_state.room == kCabinHallway && (id == 4 || id == 5))
		id = 15;
	if (_state.room == kShed && id == 10 && _state.flags[kSeenRodHolder])
		id = 16;
	if (id == kTurnAround)
		return _strings.caption(2, roomNumber(_state.room), 0);
	if (id >= kHelpButton && id <= kMenuButton) {
		if (!_demo || (id == kHelpButton && _restoredContent))
			return _strings.caption(7, 0, 154 + id - kHelpButton);
		static const uint labels[] = {189, 155, 156, 190, 158};
		return _strings.caption(7, 0, labels[id - kHelpButton]);
	}
	if (_state.room == kIncinerator && id == 2)
		id = 10 + _state.flags[kSeenMorgueDoor];
	if (_state.room == kOffice && id == 9 && _state.flags[kSeenBust])
		id = 15;
	if (isChapter1(_state.room))
		id = chapter1Label(id);
	return _strings.caption(1, roomNumber(_state.room), id);
}

bool RunawayEngine::hotspotsVisible() const {
	return !_busy && !_inventory && !_menu.isOpen() && _state.room != kEnd && !_mask.empty();
}

bool RunawayEngine::hotspotDirty() const {
	if (!hotspotsVisible())
		return _hotspotView.visible;

	// Flags and inventory affect both the mask interpretation and the labels.
	return !_hotspotView.visible || _hotspotView.room != _state.room || _hotspotView.camera != _camera ||
		_hotspotView.toolbar != (_toolbarTime != 0) || _hotspotView.items != _state.items ||
		memcmp(_hotspotView.flags, _state.flags, sizeof(_state.flags)) != 0 ||
		((_state.room == kBedroom || _state.room == kRecreation) && _hotspotView.npcFrame != _npcFrame);
}

void RunawayEngine::getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) {
	_hotspotView.visible = hotspotsVisible();
	if (!_hotspotView.visible)
		return;

	_hotspotView.room = _state.room;
	_hotspotView.camera = _camera;
	_hotspotView.toolbar = _toolbarTime != 0;
	_hotspotView.npcFrame = _npcFrame;
	memcpy(_hotspotView.flags, _state.flags, sizeof(_state.flags));
	if (_hotspotView.items != _state.items)
		_hotspotView.items = _state.items;

	HotspotSource::getHotspotPositions(hotspots, _screen.getBounds());
}

void RunawayEngine::playPlayerFrames(uint first, uint last) {
	const uint32 start = _system->getMillis();
	const uint length = first > last ? first - last : last - first;
	while (running()) {
		const uint frame = (_system->getMillis() - start) / animationFrameTime();
		if (frame > length || poll(false))
			break;
		_playerFrame = first > last ? first - frame : first + frame;
		tick();
	}
	_playerFrame = 0;
}

void RunawayEngine::reachForItem(bool returning) {
	// Gina bends down, Brian uses the first three cels of the standing reach.
	const uint first = isChapter1(_state.room) ? 84 : 94;
	const uint last = isChapter1(_state.room) ? 93 : 96;
	playPlayerFrames(returning ? last : first, returning ? first : last);
}

void RunawayEngine::animate(uint chunk, uint first, int last, int companion, uint32 speech, bool npc) {
	if (!running())
		return;
	if (!loadGraphic(chunk) || (companion >= 0 && !loadGraphic(companion))) {
		fail("Cannot read a Runaway 3 animation");
		return;
	}
	const int end = last < 0 ? (int)_graphics[chunk].frameCount() - 1 : last;
	_animation = chunk;
	_companion = companion;
	// A short voice cue can accompany the action without stopping its playback.
	if (speech) {
		const int index = _audio.findLine(speech);
		_npc = npc;
		_speaking = index >= 0 && _audio.playLine(index, _subtitle);
		_speechStart = _system->getMillis();
	}
	const bool reverse = (int)first > end;
	const uint length = reverse ? first - end : end - first;
	uint nextCue = 0;
	const uint32 start = _system->getMillis();
	while (running()) {
		uint elapsed = (_system->getMillis() - start) / animationFrameTime();
		if (poll(false) || (elapsed > length && !(speech && _speaking)))
			break;
		// Hold the last pose if the accompanying line outlasts the action.
		elapsed = MIN(elapsed, length);
		_frame = reverse ? first - elapsed : first + elapsed;
		if (speech && _speaking && _system->getMillis() - _speechStart >= _audio.lineDuration()) {
			_speaking = false;
			_subtitle.clear();
		}
		while (nextCue <= elapsed) {
			animationSound(chunk, reverse ? first - nextCue : first + nextCue, reverse);
			++nextCue;
		}
		tick();
	}
	if (speech) {
		_audio.stopSpeech();
		_speaking = false;
		_subtitle.clear();
	}
	_animation = _companion = -1;
}

void RunawayEngine::doAction(byte spot, Verb verb, Common::Point position) {
	stopWalk();
	if (spot == kTurnAround) {
		if (_state.room == kCabinInterior)
			turnInCabin(!_camera.y);
		else if (_state.room == kTent)
			turnInTent();
		else if (_state.room == kLaundry)
			turnInLaundry();
		else if (_state.room == kRecreation)
			turnInRecreation();
		else
			switchView(position + _camera);
		return;
	}

	const byte item = _held;
	_held = 0;
	if (_ambientLine >= 0 && (_state.room == kWorkshop || (_state.room == kCorridor && _quicklePhase == kQuiet)))
		stopAmbientSpeech();
	if (_bank == 1 && canAskForDonation(spot, item)) {
		// The collection basket has replies about both Gina and the recipient.
		if (_random.getRandomBit())
			inventoryLine(54, _random.getRandomNumber(2));
		else
			inventoryLine(55, _random.getRandomBit());
		return;
	}
	if (_state.room == kOffice)
		_officeIdle = 0;
	if (_bank == 2 && item == kKurganBody && !(_state.room == kOffice && spot == 2) && _state.room != kTelevision) {
		inventoryLine(88, _state.flags[kTriedChecklist] ? _random.getRandomNumber(3) : 0);
		_state.flags[kTriedChecklist] = 1;
		return;
	}
	if (isVentilationFan(_state.room, spot)) {
		fanAction(verb, item);
		return;
	}
	switch (_state.room) {
	case kCemeteryPath: cemeteryPathAction(spot, verb, item); break;
	case kCryptExterior: cryptExteriorAction(spot, verb, item); break;
	case kCrypt: cryptAction(spot, verb, item); break;
	case kAngel: angelAction(spot, verb, item); break;
	case kBasement: basementAction(spot, verb, item); break;
	case kUrnChamber: urnChamberAction(spot, verb, item); break;
	case kGallery: galleryAction(spot, verb, item); break;
	case kChapel: chapelAction(spot, verb, item); break;
	case kWorkshop: workshopAction(spot, verb, item); break;
	case kCemeteryEntrance: cemeteryEntranceAction(spot, verb, item); break;
	case kCrack: crackAction(spot, verb, item); break;
	case kGrave: graveAction(spot, verb, item); break;
	case kTreatment: treatmentAction(spot, verb, item); break;
	case kOffice: officeAction(spot, verb, item); break;
	case kDucts: ductsAction(spot, verb, item); break;
	case kBars: barsAction(spot, verb, item); break;
	case kGrille: grilleAction(spot, verb, item); break;
	case kKurgan: kurganAction(spot, verb, item); break;
	case kIncinerator: incineratorAction(spot, verb, item); break;
	case kCorridor: corridorAction(spot, verb, item); break;
	case kCasino: casinoAction(spot, verb, item); break;
	case kRecreation: recreationAction(spot, verb, item); break;
	case kBedroom: bedroomAction(spot, verb, item); break;
	case kTelevision: televisionAction(spot, verb, item); break;
	case kPhotos: photoAction(spot, verb, item); break;
	case kCabinExterior: cabinExteriorAction(spot, verb, item); break;
	case kCabinBedroom: cabinBedroomAction(spot, verb, item); break;
	case kUnderCabinet: underCabinetAction(spot, verb, item); break;
	case kCabinBathroom: cabinBathroomAction(spot, verb, item); break;
	case kCabinHallway: cabinHallwayAction(spot, verb, item); break;
	case kBackPorch: backPorchAction(spot, verb, item); break;
	case kShed: shedAction(spot, verb, item); break;
	case kCabinInterior: cabinInteriorAction(spot, verb, item); break;
	case kConstruction: constructionAction(spot, verb, item); break;
	case kRooftop: rooftopAction(spot, verb, item); break;
	case kAwning: awningAction(spot, verb, item); break;
	case kScaffold: scaffoldAction(spot, verb, item); break;
	case kLaundry: laundryAction(spot, verb, item); break;
	case kGoldenChicken: barAction(spot, verb, item); break;
	case kAlley: alleyAction(spot, verb, item); break;
	case kLadder: ladderAction(spot, verb, item); break;
	case kTent: tentAction(spot, verb, item); break;
	case kCamp: campAction(spot, verb, item); break;
	case kIroningRoom: ironingAction(spot, verb, item); break;
	default: break;
	}
}

void RunawayEngine::drawRoom() {
	if (_state.room == kLadder && _state.flags[kChapter6Phase]) {
		if (_animation == 6)
			_camera.y = 632 - _frame * 8;
		else if (_animation == 11)
			_camera.y = 280 - _frame * 35;
		else if (_animation == 7)
			_camera.y = (_frame - 26) * 632 / 18;
	}
	if (_state.room == kBennett)
		_camera.y = _animation == 8 || (_animation < 0 && _speaking && !_npc) ? kHeight : 0;
	const Common::Rect view(_camera.x, _camera.y, _camera.x + kWidth, _camera.y + kHeight);
	_screen.blitFrom(_background, view, Common::Point());
	switch (_state.room) {
	case kCemeteryPath: drawCemeteryPath(); break;
	case kCryptExterior: drawCryptExterior(); break;
	case kCrypt: drawCrypt(); break;
	case kAngel: drawAngel(); break;
	case kBasement: drawBasement(); break;
	case kUrnChamber: drawUrnChamber(); break;
	case kGallery: drawGallery(); break;
	case kChapel: drawChapel(); break;
	case kWorkshop: drawWorkshop(); break;
	case kCemeteryEntrance: drawCemeteryEntrance(); break;
	case kCrack: break;
	case kGrave: drawGrave(); break;
	case kTreatment: drawTreatment(); break;
	case kOffice: drawOffice(); break;
	case kDucts: drawDucts(); break;
	case kBars: drawBars(); break;
	case kGrille: drawGrille(); break;
	case kCorridor: drawCorridor(); break;
	case kCasino: drawCasino(); break;
	case kGabbo: drawGabbo(); break;
	case kKurgan: drawKurgan(); break;
	case kIncinerator: drawIncinerator(); break;
	case kRecreation: drawRecreation(); break;
	case kPalmer: drawPalmer(); break;
	case kTelevision: drawTelevision(); break;
	case kBlackboard: break;
	case kBedroom: drawBedroom(); break;
	case kPhotos: drawPhotos(); break;
	case kEnd: drawEnd(); break;
	case kHelpRoom:
		drawHelp();
		return;
	case kCabinExterior: drawCabinExterior(); break;
	case kCabinBedroom: drawCabinBedroom(); break;
	case kPhoneCall: drawPhoneCall(); break;
	case kUnderCabinet: drawUnderCabinet(); break;
	case kCabinBathroom: drawCabinBathroom(); break;
	case kBennett: drawBennett(); break;
	case kCabinHallway: drawCabinHallway(); break;
	case kBackPorch: drawBackPorch(); break;
	case kShed: drawShed(); break;
	case kSheriff: drawSheriff(); break;
	case kCabinInterior: drawCabinInterior(); break;
	case kConstruction: drawConstruction(); break;
	case kRooftop: drawRooftop(); break;
	case kAwning: drawAwning(); break;
	case kScaffold: drawScaffold(); break;
	case kFinnegan: drawFinnegan(); break;
	case kLaundry: drawLaundry(); break;
	case kGoldenChicken: drawBar(); break;
	case kAlley: drawAlley(); break;
	case kLadder: drawLadder(); break;
	case kSession: drawSession(); break;
	case kTent: drawTent(); break;
	case kCamp: drawCamp(); break;
	case kIroningRoom: drawIroningRoom(); break;
	}
}

void RunawayEngine::drawActor() {
	// Agatha's turns run independently of Gina's pose.
	if ((_state.room == kCrypt && _animation == 11) || (_state.room == kCryptExterior && _animation == 18)) {
		drawPlayer();
		return;
	}
	if (_companion >= 0 && !(_state.room == kBedroom && _companion == 18))
		drawAnimation(_companion, _frame);
	if (_animation >= 0) {
		const bool talking = _speaking && !_npc &&
			((_state.room == kGrave && ((_animation == 17 && (_frame == 19 || _frame == 59)) || (_animation == 6 && _frame == 9))) ||
			 (_state.room == kGallery && _animation == 15 && _frame == 13) ||
			 (_state.room == kChapel && ((_animation == 10 && _frame == 12) ||
			  (_animation == 14 && (_frame == 11 || _frame == 35 || _frame == 59)))) ||
			 (_state.room == kWorkshop && _animation == 16 && _frame == 14) ||
			 (_state.room == kRecreation && _animation == 26 && _frame == 6) ||
			 (_state.room == kBedroom && ((_animation == 14 && _frame == 59) || _animation == 16)) ||
			 (_state.room == kCabinExterior && _animation == 17 && _frame == 11) ||
			 (_state.room == kCabinBedroom && _animation == 9 && _frame == 29) ||
			 (_state.room == kAlley && ((_animation == 17 && _frame == 9) || (_animation == 13 && _frame == 14))) ||
			 (_state.room == kConstruction && _animation == 8 && _frame == 130) ||
			 (_state.room == kIroningRoom && _animation == 14 && _frame == 93) ||
			 (_state.room == kTent && _animation == 9 && _frame == 16));
		drawAnimation(_animation, _frame + (talking ? mouthFrame() : 0));
	} else {
		drawPlayer();
	}
}

} // End of namespace Runaway3
} // End of namespace Hollywood
