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

#include "twine/menu/menuoptions.h"

#include "common/algorithm.h"
#include "common/endian.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/system.h"
#include "twine/audio/music.h"
#include "twine/audio/sound.h"
#include "twine/input.h"
#include "twine/menu/interface.h"
#include "twine/renderer/renderer.h"
#include "twine/renderer/renderer_software.h"
#include "twine/renderer/screens.h"
#include "twine/resources/hqr.h"
#include "twine/resources/resources.h"
#include "twine/scene/animations.h"
#include "twine/scene/movements.h"
#include "twine/text.h"
#include "twine/twine.h"

namespace TwinE {

namespace {

constexpr int kCreditsObjectSize = 420;
constexpr int kCreditsLineHeight = 40;
constexpr int kCreditsMaxObjects = 64;

struct CreditsActor {
	BodyData body;
	AnimData walk;
	AnimData greeting;
	const AnimData *animation = nullptr;
	AnimTimerDataStruct timer;
	IVec3 pos;
	IVec3 destination;
	IVec3 lastStep;
	int32 beta = 0;
	int32 frame = 0;
	bool permanent = false;

	void start(const AnimData &anim, uint32 now, int32 nextFrame = 0) {
		animation = &anim;
		frame = nextFrame;
		timer.time = now;
		timer.ptr = anim.getKeyframe(frame);
		lastStep = IVec3();
	}

	bool advance(TwinEEngine &engine, uint32 now) {
		const KeyFrame &key = *animation->getKeyframe(frame);
		const int32 length = MAX<int32>(1, key.length);
		const int32 elapsed = MIN<int32>(now - timer.time, length);
		const IVec3 step(key.x * elapsed / length, key.y * elapsed / length, key.z * elapsed / length);
		const IVec3 delta = step - lastStep;
		const IVec2 motion = engine._renderer->rotate(delta.x, delta.z, beta);
		pos += IVec3(motion.x, delta.y, motion.y);
		lastStep = step;
		if (!engine._animations->setInterAnimObjet2(frame, *animation, body, &timer, now)) {
			return false;
		}
		timer.time = now;
		lastStep = IVec3();
		if (++frame < (int32)animation->getNbFramesAnim()) {
			return false;
		}
		frame = animation->getLoopFrame();
		return animation == &greeting;
	}
};

struct CreditsLine {
	Common::String text;
	byte color;
};

bool loadCreditsAnimation(AnimData &animation, const byte *data, uint32 size, uint32 offset) {
	if (offset > size || size - offset < 8) {
		return false;
	}
	const byte *start = data + offset;
	const uint16 frames = READ_LE_UINT16(start);
	const uint16 bones = READ_LE_UINT16(start + 2);
	const uint16 loop = READ_LE_UINT16(start + 4);
	const uint64 length = 8 + uint64(frames) * (bones + 1) * 8;
	return frames && bones && loop < frames && length <= size - offset && animation.loadFromBuffer(start, length, false);
}

} // namespace

void MenuOptions::showLba2Credits(bool ending) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(HQR::makeReadStream("credits.hqr", 0));
	if (!stream || stream->size() < 12 || stream->size() > 2 * 640 * 480) {
		return;
	}
	Common::Array<byte> contents;
	contents.resize(stream->size());
	if (stream->read(contents.data(), contents.size()) != contents.size()) {
		return;
	}
	const byte *data = contents.data();
	const uint32 count = READ_LE_UINT32(data);
	const uint32 textOffset = READ_LE_UINT32(data + 4);
	const uint32 xplOffset = READ_LE_UINT32(data + 8);
	if (count < 2 || count > kCreditsMaxObjects || textOffset != 12 + count * kCreditsObjectSize ||
		xplOffset < textOffset || xplOffset > contents.size() || contents.size() - xplOffset < 44) {
		return;
	}
	const byte *xpl = data + xplOffset;
	const uint32 paletteOffset = READ_LE_UINT32(xpl + 4);
	const uint32 clutOffset = READ_LE_UINT32(xpl + 12);
	const uint32 xplSize = contents.size() - xplOffset;
	if (paletteOffset > xplSize || xplSize - paletteOffset < 768 ||
		clutOffset > xplSize || xplSize - clutOffset < 16 * 16 * 256) {
		return;
	}
	const byte fogColor = READ_LE_UINT32(xpl + 32);
	const int32 shade = CLIP<int32>(READ_LE_INT32(xpl + 24), 0, 15);
	const Graphics::Palette palette(xpl + paletteOffset, 256);
	Common::Array<CreditsActor> actors;
	actors.resize(count);
	for (uint32 i = 0; i < count; ++i) {
		const byte *record = data + 12 + i * kCreditsObjectSize;
		const uint32 body = READ_LE_UINT32(record + 408);
		const uint32 walk = READ_LE_UINT32(record + 412);
		const uint32 hello = READ_LE_UINT32(record + 416);
		CreditsActor &actor = actors[i];
		if (body >= contents.size() || !actor.body.loadFromBuffer(data + body, contents.size() - body, false) ||
			!actor.body.getNumVertices() || !loadCreditsAnimation(actor.walk, data, contents.size(), walk) ||
			(i >= 2 && !loadCreditsAnimation(actor.greeting, data, contents.size(), hello))) {
			return;
		}
	}
	Common::Array<CreditsLine> lines;
	const byte *ptr = data + textOffset;
	byte color = COLOR_WHITE;
	while (ptr < xpl && *ptr != '.') {
		const byte *end = ptr;
		while (end < xpl && *end >= 32) {
			++end;
		}
		if (*ptr == '>') {
			color = 189;
		} else if (*ptr == '+' || *ptr == '-') {
			color = COLOR_WHITE;
		}
		lines.push_back({end - ptr > 2 ? Common::String((const char *)ptr + 2, end - ptr - 2) : Common::String(), color});
		ptr = end;
		while (ptr < xpl && *ptr < 32) {
			++ptr;
		}
	}

	_engine->_sound->stopSamples();
	_engine->_music->stopMusic();
	_engine->_screens->fadeToBlack(_engine->_screens->_ptrPal);
	_engine->_interface->memoClip();
	_engine->_interface->unsetClip();
	Graphics::ManagedSurface &front = _engine->_frontVideoBuffer;
	Graphics::ManagedSurface backdrop(front.w, front.h, front.format);
	backdrop.clear(fogColor);
	Common::Array<int32> depth;
	depth.resize(front.w * front.h, 0x7fff);
	SoftwareRenderer backgroundRenderer(backdrop, depth.data());
	SoftwareRenderer actorRenderer(front, depth.data(), false);
	Common::ScopedPtr<Renderer> renderer(new Renderer(_engine));
	renderer->setProjection(front.w / 2, front.h / 2, 1000, 600, 600);
	renderer->setFollowCamera(23552, 1536, 20480, 75, 2500, 0, 5000);
	renderer->setLightVector(600, 1500, 0);
	front.blitFrom(backdrop);
	_engine->_screens->fadeToPal(palette);
	_engine->_music->playMusic(2, true);
	ScopedKeyMap keymap(_engine, cutsceneKeyMapId);
	const uint32 start = _engine->_system->getMillis();
	uint32 lastFrame = start;
	if (ending) {
		actors[0].pos = IVec3(24248, 331, 20336);
		actors[0].beta = 2990;
		actors[1].pos = IVec3(23802, 500, 20320);
		actors[1].beta = 1024;
		actors[0].permanent = actors[1].permanent = true;
		actors[0].start(actors[0].walk, start);
		actors[1].start(actors[1].walk, start, MIN<int32>(6, actors[1].walk.getNbFramesAnim() - 1));
	}

	const auto drawActor = [&](const CreditsActor &actor, int32 z, SoftwareRenderer &rasterizer) {
		const int32 fog = boundRuleThree(0, 15, 9000, z - 5000);
		const byte *colors = xpl + clutOffset + fog * 16 * 256;
		Common::Rect bounds;
		renderer->affObjetIso(actor.pos.x, actor.pos.y, actor.pos.z, 0, actor.beta, 0, actor.body, bounds,
			_engine->_resources->_bodyTextureAtlas, colors, &rasterizer, shade);
	};

	uint32 nextActor = 2;
	int32 walkers = 0;
	while (!_engine->shouldQuit()) {
		FrameMarker frame(_engine, 60);
		_engine->readKeys();
		if (_engine->_input->hasAnyAction() || _engine->_input->toggleAbortAction()) {
			break;
		}
		const uint32 now = _engine->_system->getMillis();
		const int32 elapsed = now - start;
		const int32 scroll = elapsed / 20;
		if (scroll >= (int32)lines.size() * kCreditsLineHeight + front.h) {
			break;
		}
		if (count > 2 && walkers < 4) {
			CreditsActor &actor = actors[nextActor];
			if (!actor.animation) {
				actor.beta = ClampAngle(_engine->getRandomNumber(2048) + 2600);
				const IVec2 goal = renderer->rotate(0, 800 + elapsed / 20 + _engine->getRandomNumber(1100), actor.beta);
				const IVec2 spawn = renderer->rotate(0, 7000, actor.beta);
				actor.destination = IVec3(24000 + goal.x, 300, 20320 + goal.y);
				actor.pos = IVec3(24000 + spawn.x, 300, 20320 + spawn.y);
				actor.start(actor.walk, now);
				++walkers;
			}
			if (++nextActor == count) {
				nextActor = 2;
			}
		}

		Common::Array<uint32> drawOrder;
		for (uint32 i = 0; i < count; ++i) {
			CreditsActor &actor = actors[i];
			if (!actor.animation) {
				continue;
			}
			if (!actor.permanent && actor.animation == &actor.walk) {
				const int32 target = _engine->_movements->getAngle(actor.pos, actor.destination);
				const int32 turn = (now - lastFrame) * 1100 / 1000;
				const int32 angle = ClampAngle(target - actor.beta + LBAAngles::ANGLE_180) - LBAAngles::ANGLE_180;
				actor.beta = ClampAngle(actor.beta + CLIP(angle, -turn, turn));
				if (getDistance2D(actor.pos, actor.destination) <= 550) {
					actor.start(actor.greeting, now);
				}
			}
			const bool finished = actor.advance(*_engine, now);
			const int32 z = renderer->projectPoint(renderer->longWorldRot(actor.pos.x, actor.pos.y, actor.pos.z)).z - 1000;
			if (finished) {
				if (z > 0 && z < 12000) {
					drawActor(actor, z, backgroundRenderer);
				}
				actor.animation = nullptr;
				--walkers;
			} else if (z > 0 && z < 12000) {
				drawOrder.push_back(i);
			}
		}
		lastFrame = now;
		front.blitFrom(backdrop);
		const auto depthOf = [&](uint32 i) {
			const IVec3 &p = actors[i].pos;
			return renderer->projectPoint(renderer->longWorldRot(p.x, p.y, p.z)).z;
		};
		Common::sort(drawOrder.begin(), drawOrder.end(), [&](uint32 left, uint32 right) { return depthOf(left) > depthOf(right); });
		for (uint32 i : drawOrder) {
			drawActor(actors[i], depthOf(i) - 1000, actorRenderer);
		}
		for (uint32 i = 0; i < lines.size(); ++i) {
			const int32 y = front.h - scroll + (int32)i * kCreditsLineHeight;
			if (y <= -kCreditsLineHeight || y >= front.h || lines[i].text.empty()) {
				continue;
			}
			const char *text = lines[i].text.c_str();
			_engine->_text->setFontColor(lines[i].color);
			_engine->_text->drawText((front.w - _engine->_text->sizeFont(text)) / 2, y, text);
		}
	}
	_engine->_music->stopMusic();
	_engine->_screens->fadeToBlack(palette);
	_engine->_screens->clearScreen();
	_engine->_interface->restoreClip();
	_engine->setPalette(_engine->_screens->_ptrPal);
}

} // namespace TwinE
