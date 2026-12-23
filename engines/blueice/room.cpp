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

#include "common/memstream.h"
#include "common/stream.h"
#include "common/textconsole.h"

#include "blueice/blueice.h"
#include "blueice/tables.h"

#include "video/flic_decoder.h"

namespace BlueIce {

// Initial game state = initial values of the original .data section, used until a game is
// loaded (WinMain goes straight to room_load / room_draw after the intro).
void BlueIceEngine::initGameState() {
	static const byte kInitialFlags[] = {
		1, 12, 19, 23, 25, 28, 30, 43, 53, 55, 64, 70, 79, 82, 92, 100, 117,
		118, 119, 120, 128, 129, 131, 144, 158, 172, 175, 179, 202, 213, 232, 234, 243
	};

	_room = 0;
	memset(_flags, 0, sizeof(_flags));
	for (uint i = 0; i < ARRAYSIZE(kInitialFlags); i++)
		_flags[kInitialFlags[i]] = 1;

	memset(_vars, 0, sizeof(_vars));
	_vars[1] = 10;
	_vars[22] = 2;
	_vars[26] = 1;
	_vars[40] = 3;
	_vars[41] = 15;
	_vars[46] = 3;

	memset(_inventory, 0, sizeof(_inventory));
	_inventory[0] = 1;
	_inventory[2] = 1;

	for (int i = 0; i < kRoomCount; i++)
		_save20B[i] = (i == 20 || i >= 29) ? 0 : 1;

	memset(_roomVisited, 0, sizeof(_roomVisited));
	memset(_menuRooms, 0, sizeof(_menuRooms));
	memset(_roomDone8, 0, sizeof(_roomDone8));
	memset(_mapMarkers, 0, sizeof(_mapMarkers));
	memset(_tvPicture, 0, sizeof(_tvPicture));
	memset(_tvSlotOn, 0, sizeof(_tvSlotOn));
	_tvPicture[10] = kTvVideo1;
	_tvPicture[11] = kTvVideo2;

	for (int i = 0; i < kRoomCount; i++) {
		_sparkLoopStart[i] = -1;
		_sparkLoopEnd[i] = -1;
	}
	memset(_sparkDone, 0, sizeof(_sparkDone));

	memset(_roomNames, 0, sizeof(_roomNames));
	for (int i = 0; i < kRoomNameCount; i++)
		Common::strlcpy(_roomNames[i], kInitialRoomNames[i], kRoomNameSize);
	_curMarkerSlot = 0;

	roomTimersReset();
}

// Original room_load: loads the assets of _room.
// icxNN layout: u32 offset of a data block; the sprite bank starts after the first 4 zero bytes
// (2-byte aligned) from there, as IMG sprites until a RIFF header; then the sound effects.
void BlueIceEngine::roomLoad() {
	int16 savedPointer = _curPointer;
	_curPointer = kPointerWait;
	ptrSelectCurrent();
	screenUpdateAll();

	musicFadeOut();
	soundStopAll();
	_roomLoading = true;

	// TODO: room start sound
	if (_room == 21 && !_snowStarted)
		snowInit();
	if (_room == 20)
		sootInit();
	if (_room == 8)
		bubblesInit();

	Common::String name = Common::String::format("icx%02d", _room);
	Common::SeekableReadStream *file = openLang(name.c_str());
	if (!file)
		file = openLang("icx01");
	if (!file)
		error("roomLoad: can't open %s", name.c_str());

	int32 size = file->size();
	// The room flic reads the old icxNN
	delete _roomFlic;
	_roomFlic = nullptr;
	delete[] _icxData;
	_icxData = new byte[size];
	file->read(_icxData, size);
	delete file;

	sparksLoad();

	// Sprite bank. Unlike the original, the parsing stops at the end of the data.
	_roomSprites.clear();
	uint32 pos = READ_LE_UINT32(_icxData);
	do {
		pos += 2;
	} while (pos <= (uint32)size && READ_LE_UINT32(_icxData + pos - 4) != 0);

	while (pos + 6 <= (uint32)size && memcmp(_icxData + pos, "RIFF", 4)) {
		_roomSprites.push_back(_icxData + pos);
		int16 w = READ_LE_INT16(_icxData + pos);
		int16 h = READ_LE_INT16(_icxData + pos + 2);
		pos += 6 + w * h;
	}

	if (_room == 28)
		codeDecryptBuffers();

	// Sound effects: RIFF WAVs, one after the other
	_sfxRiff.clear();
	while (pos + 8 <= (uint32)size && !memcmp(_icxData + pos, "RIFF", 4)) {
		_sfxRiff.push_back(pos);
		pos += READ_LE_UINT32(_icxData + pos + 4) + 8;
	}

	paletteFade(0x10000, 0, 5, _fi1Palette);
	// TODO: room 28 code buffers

	_loadedRoom = _room;
	_curPointer = savedPointer;
	ptrSelectCurrent();
}

// Original room_draw: draws the room screen with its state sprites.
void BlueIceEngine::roomDraw() {
	// The original first plays the room flic once (flic_playMemOnce): its first delta frame is
	// drawn, then cleared by fi1_loadScreen, and the flic is left on that frame. The room update
	// steps it from there.
	roomFlicOpen();

	Common::String name = Common::String::format("screens\\scr%02d.fi1", _room);
	fi1LoadScreen(name.c_str(), 240, 0, 0, false, false);

	flagsApplyCombos();
	roomTimersReset();
	roomStateSelect();

	// Original screen_saveCopy: the room screen, without the effects drawn later
	_screenCopy.copyRectToSurface(_screen, 0, 0, Common::Rect(kScreenWidth, kScreenHeight));
	if (_room == 28)
		tvDraw();
	paletteFade(0, 0x10000, 5, _fi1Palette);
	_roomLoading = false;
	flushMouseClicks();
	screenUpdateAll();
	roomAnimsSelect();

	// Room 21 cycles colours 0xC0..0xDF
	if (_room == 21) {
		_palCycleFrom = 0xC0;
		_palCycleTo = 0xDF;
	} else {
		_palCycleFrom = 0;
		_palCycleTo = 0;
	}
}

// Room of the name that is the key of each frame of the room 28 videos
static const int16 kVideoFrameRoom[kVideoFrameCount] = {
	10, 23, 6, 8, 28, 11, 14, 1, 0, 14, 7, 2, 3, 27, 24, 12, 25, 15, 13, 5, 9, 22
};

// Original code_decryptBuffers: the frames of the two room 28 videos (80x40 sprites 7... and
// 29...) are encrypted, each with the name of a room as key
void BlueIceEngine::codeDecryptBuffers() {
	for (int i = 0; i < kVideoFrameCount; i++) {
		const char *key = _roomNames[kVideoFrameRoom[i]];
		uint sprites[2] = { (uint)(kVideoSprite1 + i), (uint)(kVideoSprite2 + i) };
		for (int j = 0; j < 2; j++) {
			if (sprites[j] >= _roomSprites.size()) {
				warning("codeDecryptBuffers: no sprite %d", sprites[j]);
				continue;
			}
			rikDecrypt(const_cast<byte *>(_roomSprites[sprites[j]]) + 6, key, kTvPictureSize);
		}
	}
}

// Original tv_draw: the switched on screens of the room 28 wall, at x = 126 + col * 105,
// y = 104 + row * 65
void BlueIceEngine::tvDraw() {
	for (int col = 0; col < 4; col++) {
		for (int row = 0; row < 4; row++) {
			int slot = 1 + col + row * 4;
			int16 picture = _tvPicture[slot];
			if (!picture || !_tvSlotOn[slot])
				continue;

			int16 x = 126 + col * 105;
			int16 y = 104 + row * 65;
			int16 frame = _videoFrame;
			uint sprite = (picture == kTvVideo1) ? kVideoSprite1 : kVideoSprite2;
			if (picture == kTvVideo1 || picture == kTvVideo2) {
				if (sprite + frame >= _roomSprites.size())
					warning("tvDraw: no sprite %d", sprite + frame);
				else
					imgDraw(_roomSprites[sprite + frame], x, y, true);
			}

			// The picture made by the code puzzle for room picture - 1 (the original loads it
			// from tvNN.rik)
			if (picture > 0) {
				int16 room = picture - 1;
				if (room >= kRoomNameCount || !_tvImageMade[room])
					warning("tvDraw: no picture for room %d", room);
				else
					spriteDrawSaveBg(_tvImages[room], x, y, 80, 40, nullptr);
			}
		}
	}
}

// The flic at the start of icxNN (first u32 = its size) is played at kRoomFlicX/Y, directly
// over the room: only the pixels changed by each frame are drawn, and the flic palette is ignored
// (the callback of the original is an empty function).
// Original flic_openMem / flic_playMemOnce: the flic is opened and its first frame decoded, the
// next step decodes the second frame (the first delta).
void BlueIceEngine::roomFlicOpen() {
	delete _roomFlic;
	_roomFlic = nullptr;
	_roomFlicHold = false;

	uint32 flicSize = READ_LE_UINT32(_icxData);
	Video::FlicDecoder *flic = new Video::FlicDecoder();
	if (!flic->loadStream(new Common::MemoryReadStream(_icxData, flicSize, DisposeAfterUse::NO))) {
		warning("roomFlicOpen: room %d has no flic", _room);
		delete flic;
		return;
	}
	if (kRoomFlicX[_room] + flic->getWidth() > kScreenWidth || kRoomFlicY[_room] + flic->getHeight() > kScreenHeight) {
		warning("roomFlicOpen: room %d flic is off screen", _room);
		delete flic;
		return;
	}

	flic->start();
	flic->decodeNextFrame();
	flic->clearDirtyRects();
	_roomFlic = flic;
}

// One frame of the room flic, drawn into the back buffer. The original (the routine IDA had as
// flic_reportError) loops over the frame count of the header: frames 2 to the last one, then the
// ring frame, then frame 2 again.
void BlueIceEngine::roomFlicStep() {
	if (!_roomFlic)
		return;
	if (_roomFlicHold) {
		_roomFlicHold = false;
		return;
	}

	if (_roomFlic->endOfVideo())
		_roomFlic->rewind(); // the next frame decoded is the ring frame, then frame 2
	_roomFlic->decodeNextFrame();
	_roomFlic->copyDirtyRectsToBuffer((byte *)_screen.getBasePtr(kRoomFlicX[_room], kRoomFlicY[_room]), _screen.pitch);
}

// Original room_playFlic (after a thought): the flic is opened again and its first delta frame
// drawn over the room. Like the original, the next step of the room update shows that frame
// again before going on.
void BlueIceEngine::roomPlayFlic() {
	roomFlicOpen();
	roomFlicStep();
	_roomFlicHold = true;
}

// Original flags_applyCombos. A combo with no result (kNone) sets _flags[255], which is past the
// 255 flags in the original too, and redraws the sprites without flag condition.
void BlueIceEngine::flagsApplyCombos() {
	for (int i = 0; i < kFlagComboCount; i++) {
		const FlagCombo &c = kFlagCombos[i];

		if (_flags[c.result] && c.result != kNone)
			continue;
		if (!_flags[c.req[0]] || !_flags[c.req[1]])
			continue;
		if (c.req[2] != kNone && !_flags[c.req[2]])
			continue;
		if (c.req[3] != kNone && !_flags[c.req[3]])
			continue;
		if (c.req[4] != kNone && !_flags[c.req[4]])
			continue;

		_flags[c.result] = 1;
		_flags[c.clear] = 0;
		roomStateOnFlag(c.result);

		// Results 250..254 are counted
		if (c.result > 0xF9 && c.result < 0xFF)
			_vars[kVarCombos]++;
	}
}

// Original roomTimers_reset: frees both timer slots
void BlueIceEngine::roomTimersReset() {
	for (int i = 0; i < 2; i++) {
		_timerDelay[i] = -1;
		_timerFrom[i] = -1;
	}
}

// Start of the original roomState_select / roomState_onFlag: a few hard-wired state fixes
void BlueIceEngine::roomStateFixVars(bool select) {
	if (_flags[kFlagRooms14And27Open])
		_save20B[14] = 1;

	if (_flags[kFlagEyeOpen]) {
		_vars[kVarEyeState] = 10;
		_flags[kFlagEyeOpen] = 0;
	}

	// roomState_onFlag only checks state 18, roomState_select also state 0
	if (_vars[kVarEyeState] == 18 || (select && _vars[kVarEyeState] == 0))
		_save20B[0] = 1;
	if (_vars[kVarEyeState] == 1)
		_save20B[0] = 0;
}

// Puts a timer in slot 0 if it is free, else in slot 1 (overwriting it)
void BlueIceEngine::roomTimerArm(int timer) {
	const RoomTimer &t = kRoomTimers[timer];
	int slot = (_timerDelay[0] == -1) ? 0 : 1;
	_timerFrom[slot] = t.from;
	_timerTo[slot] = t.to;
	_timerDelay[slot] = t.delay;
	_timerVar[slot] = t.var;
}

// Original roomState_select: arms the timers whose trigger holds in this room and draws the
// room sprites whose condition holds.
void BlueIceEngine::roomStateSelect() {
	roomStateFixVars(true);

	for (int i = 0; i < kRoomTimerCount; i++) {
		const RoomTimer &t = kRoomTimers[i];

		// Flag timers: trigger flag set and not already armed in slot 0
		for (int f = 0; f < 250; f++) {
			if (_flags[f] && t.var == kNone && t.from == f && _timerFrom[0] != f && t.room == _room)
				roomTimerArm(i);
		}

		// Variable timers (variables 0..49 only)
		for (int v = 0; v < 50; v++) {
			if (t.var == v && t.from == _vars[v] && t.room == _room)
				roomTimerArm(i);
		}
	}

	for (int i = 0; i < kRoomSpriteDefCount; i++) {
		const RoomSpriteDef &d = kRoomSpriteDefs[i];

		if (d.reqFlag != kNone && !_flags[d.reqFlag])
			continue;
		if (d.room != _room)
			continue;
		if (d.var != kNone && _vars[d.var] != d.value)
			continue;
		if (d.sprite >= _roomSprites.size()) {
			warning("roomStateSelect: room %d has no sprite %d", _room, d.sprite);
			continue;
		}

		imgDraw(_roomSprites[d.sprite], d.x, d.y, false);
		_screenDirty = true;
	}
}

// Original roomState_onFlag: roomState_select limited to one flag that was just set
void BlueIceEngine::roomStateOnFlag(byte flag) {
	roomStateFixVars(false);

	for (int i = 0; i < kRoomTimerCount; i++) {
		const RoomTimer &t = kRoomTimers[i];
		if (_flags[flag] && t.var == kNone && t.from == flag && t.room == _room)
			roomTimerArm(i);
	}

	for (int i = 0; i < kRoomSpriteDefCount; i++) {
		const RoomSpriteDef &d = kRoomSpriteDefs[i];

		if (d.reqFlag != flag || d.room != _room)
			continue;
		if (d.var != kNone && _vars[d.var] != d.value)
			continue;
		if (d.sprite >= _roomSprites.size()) {
			warning("roomStateOnFlag: room %d has no sprite %d", _room, d.sprite);
			continue;
		}

		imgDraw(_roomSprites[d.sprite], d.x, d.y, false);
		_screenDirty = true;
	}
}

// Original roomAnims_select: the animations of the room whose conditions hold, up to 4
void BlueIceEngine::roomAnimsSelect() {
	for (int i = 0; i < kAnimSlotCount; i++)
		_animCountdown[i] = kAnimUnused;

	int slot = 0;
	for (int i = 0; i < kRoomAnimCount && slot < kAnimSlotCount; i++) {
		const RoomAnim &anim = kRoomAnims[i];
		if (anim.room != _room)
			continue;
		if (anim.reqFlag != kNone && !_flags[anim.reqFlag])
			continue;
		if (anim.notFlag != kNone && _flags[anim.notFlag])
			continue;
		if (anim.reqVar != kNone && !_vars[anim.reqVar])
			continue;
		if (anim.reqItem != kNone && !_inventory[anim.reqItem])
			continue;

		_animDelay[slot] = anim.delay;
		_animCountdown[slot] = anim.delay;
		_animSprite[slot] = anim.firstSprite;
		_animFirst[slot] = anim.firstSprite;
		_animLast[slot] = anim.lastSprite;
		_animX[slot] = anim.x;
		_animY[slot] = anim.y;
		slot++;
	}
}

// Original roomAnims_update, in the room update: when its countdown ends, an animation shows its
// next sprite (after the last one, the first one again). The sprite is shown by the main loop.
void BlueIceEngine::roomAnimsUpdate() {
	for (int i = 0; i < kAnimSlotCount; i++) {
		if (_animCountdown[i] == kAnimUnused)
			continue;
		if (_animCountdown[i]-- != 0)
			continue;

		_animCountdown[i] = _animDelay[i];
		if (_animSprite[i]++ == _animLast[i])
			_animSprite[i] = _animFirst[i];
		if ((uint)_animSprite[i] >= _roomSprites.size()) {
			warning("roomAnimsUpdate: room %d has no sprite %d", _room, _animSprite[i]);
			_animCountdown[i] = kAnimUnused;
			continue;
		}
		imgDraw(_roomSprites[_animSprite[i]], _animX[i], _animY[i], false);
		_animDirty[i] = true;
	}
}

// Original WinMain: the rectangles of the animations drawn by the room update are shown, unless
// the whole screen is. The original lists them by the number of sprites drawn rather than by
// animation, so a sprite of the second animation drawn alone shows the rectangle of the first one;
// here each drawn sprite is shown.
void BlueIceEngine::roomAnimsShow() {
	for (int i = 0; i < kAnimSlotCount; i++) {
		if (_animDirty[i] && !_screenDirty) {
			const byte *sprite = _roomSprites[_animSprite[i]];
			screenUpdateRect(_animX[i], _animY[i], READ_LE_INT16(sprite), READ_LE_INT16(sprite + 2));
		}
		_animDirty[i] = false;
	}
}

// Original video_update, room 28 update: the videos step to their next frame, and a random screen
// that is switched on without a picture shows one of the 4 noise sprites
void BlueIceEngine::videoUpdate() {
	_videoFrame++;
	if (_videoFrame == kVideoFrameCount)
		_videoFrame = 0;

	bool anyOn = false;
	for (int i = 1; i <= kTvSlotCount; i++) {
		if (_tvSlotOn[i])
			anyOn = true;
	}

	if (anyOn) {
		int col, row, noise, slot;
		do {
			col = _rnd.getRandomNumber(3);
			row = _rnd.getRandomNumber(3);
			noise = _rnd.getRandomNumber(3);
			slot = 1 + col + row * 4;
		} while (!_tvSlotOn[slot]);

		if (!_tvPicture[slot])
			imgDraw(_roomSprites[noise], 126 + col * 105, 104 + row * 65, true);
	}

	for (int col = 0; col < 4; col++) {
		for (int row = 0; row < 4; row++) {
			int slot = 1 + col + row * 4;
			if (!_tvSlotOn[slot])
				continue;
			uint sprite;
			if (_tvPicture[slot] == kTvVideo1)
				sprite = kVideoSprite1 + _videoFrame;
			else if (_tvPicture[slot] == kTvVideo2)
				sprite = kVideoSprite2 + _videoFrame;
			else
				continue;
			if (sprite < _roomSprites.size())
				imgDraw(_roomSprites[sprite], 126 + col * 105, 104 + row * 65, true);
		}
	}
}

} // End of namespace BlueIce
