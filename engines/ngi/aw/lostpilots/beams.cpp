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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/statics.h"
#include "ngi/gfx.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/render.h"

namespace NGI {

namespace Lostpilots {

// The vertex buffer at 5161D8 that CBeam_vf18 draws: written by the buildQuad of the class
static DxVertex g_beamVertices[4];

// ---- CBeam ----

// CBeam_ctor (460360)
CBeam::CBeam() {
}

// CBeam_copyCtor (460410): the textures are shared
CBeam::CBeam(const CBeam &src) : CVisibleObject(src) {
	_texture = src._texture;
	_n280 = 1;
	_file = src._file;
	_time = src._time;
	_alpha = src._alpha;
	_alphaCopy = src._alphaCopy;
	_queueId = src._queueId;
	_idCycledSnd = src._idCycledSnd;
}

// CBeam_dtor (4604F0)
CBeam::~CBeam() {
	_texture.reset();
	_alphaCopy.reset();

	if (_queueId) {
		CScene *scene = getCurrentScene();

		if (scene)
			Scene_deleteQueue(scene, _queueId);

		_queueId = 0;
	}
}

// CBeam_vf5 (4605A0)
int CBeam::serialize(GameVar *node, int save, int flag) {
	CVisibleObject::serialize(node, save, flag);

	if (!save) {
		_file = Serializable_getString(node, "m_sFile");
		_idCycledSnd = Serializable_getInt(node, "m_nIdCycledSnd");
	}

	return _idCycledSnd;
}

// CBeam_vf13 (460640)
int CBeam::postLoad() {
	CScene *scene = getCurrentScene();

	_queueId = Scene_createQueue(scene);

	if (_queueId)
		Scene_setQueueParams(scene, _queueId, (int)_region._pos._x, (int)_region._pos._y);

	return 1;
}

// CBeam_vf16 (460740)
int CBeam::load() {
	if (_texture)
		return 1;

	if (!loadTexture())
		return 0;

	createAlphaCopy();

	return 1;
}

// CBeam_vf17 (460820)
int CBeam::unload() {
	_texture.reset();
	_alphaCopy.reset();

	return 0;
}

// CBeam_loadTexture (460860): D3DX_DEFAULT size, the file size (no power of two device)
bool CBeam::loadTexture() {
	_texture = dxCreateTextureFromFile(_file);

	return _texture;
}

// CBeam_createAlphaCopy (460780): the system memory copy that applyAlpha takes the alpha from
void CBeam::createAlphaCopy() {
	if (_texture)
		_alphaCopy = DxTexturePtr(new DxTexture(*_texture));
}

// CBeam_vf18 (4606A0): the vertices come from buildQuad (a nullsub in CBeam)
int CBeam::draw(void *screen, const WinPoint *offset) {
	if (!_texture)
		load();

	buildQuad((float)offset->x, (float)offset->y);

	if (_texture)
		dxDrawStrip(*_texture, g_beamVertices);

	return CVisibleObject::draw(screen, offset);
}

// CBeam_vf19 (nullsub_12 489DD0)
int CBeam::buildQuad(float x, float y) {
	return 0;
}

// CBeam_vf8 (460940)
int CBeam::update(int ms) {
	if (_queueId) {
		WinRect bounds;
		WinRect visible;

		getRect(&bounds);

		if (intersectRect(bounds, Scene_getViewport(getCurrentScene()), &visible)) {
			const int x = (visible.right + visible.left) / 2;
			const int y = (visible.bottom + visible.top) / 2;

			Scene_setQueueParams(getCurrentScene(), _queueId, x, y);
		}
	}

	_time += ms;

	return updateAlpha();
}

// CBeam_vf20 (4609F0): the alpha steps with the time
int CBeam::updateAlpha() {
	if (_flags & 0x20) {
		if (_time <= 300) {
			if (_time <= 200) {
				if (_time > 100 && _alpha != 0.75f) {
					_alpha = 0.75f;
					applyAlpha(0.75f);
				}
			} else if (_alpha != 0.4f) {
				_alpha = 0.4f;
				applyAlpha(0.4f);
			}
		} else {
			_flags &= ~4;
			_time = 0;
		}
	} else if (_time <= 164) {
		if (_time > 82 && _alpha != 1.0f) {
			_alpha = 1.0f;
			applyAlpha(1.0f);
		}
	} else if (_alpha != 0.5f) {
		_alpha = 0.5f;
		applyAlpha(0.5f);
		_time = 0;
	}

	return 0;
}

// CBeam_applyAlpha (460AD0): alpha of the copy times alpha, the colours of the texture stay
void CBeam::applyAlpha(float alpha) {
	if (!_texture || !_alphaCopy)
		return;

	const uint count = MIN(_texture->_pixels.size(), _alphaCopy->_pixels.size());

	for (uint i = 0; i < count; i++) {
		const double value = (double)(_alphaCopy->_pixels[i] >> 24) * alpha;

		_texture->_pixels[i] = (_texture->_pixels[i] & 0xFFFFFF) | ((uint32)(int64)(value + (value < 0.0 ? -0.5 : 0.5)) << 24);
	}
}

// CBeam_startSound (460BF0)
bool CBeam::startSound(int soundId, int flag) {
	CScene *scene = getCurrentScene();
	int volume = 0;
	int pan = 0;

	Scene_clampToViewport(scene, (int)_region._pos._x, (int)_region._pos._y, &volume, &pan);

	return Scene_playSoundInQueue(scene, soundId, flag, _queueId, volume, pan);
}

// CBeam_runQueue (460CA0)
bool CBeam::runQueue() {
	Scene_runQueueCommands(getCurrentScene(), _queueId);

	return true;
}

// ---- CBlinkingPicture ----

// CBlinkingPicture_ctor (460D50)
CBlinkingPicture::CBlinkingPicture() {
	setDefaults();
}

CBlinkingPicture::~CBlinkingPicture() {
}

// CBlinkingPicture_setDefaults (461190)
void CBlinkingPicture::setDefaults() {
	_blinkFreq = 1;
	_maxAlpha = 1.0f;
	_minAlpha = 0.5f;
	_stepAlpha = 0.05f;
	_rising = 0;
	_alpha = 1.0f;
}

// CBlinkingPicture_isStatic (461140)
bool CBlinkingPicture::isStatic() const {
	return !_blinkFreq && _minAlpha == 0.0f && _maxAlpha == 0.0f && _stepAlpha == 0.0f;
}

// CBlinkingPicture_vf5 (460DD0)
int CBlinkingPicture::serialize(GameVar *node, int save, int flag) {
	CBeam::serialize(node, save, flag);

	if (save)
		return 0;

	_blinkFreq = Serializable_getInt(node, "m_nBlinkFreq");
	_maxAlpha = (float)Serializable_getFloat(node, "m_fMaxAlpha");
	_minAlpha = (float)Serializable_getFloat(node, "m_fMinAlpha");
	_stepAlpha = (float)Serializable_getFloat(node, "m_fStepAlpha");

	if (isStatic())
		setDefaults();

	return 0;
}

// CBlinkingPicture_vf19 (460EF0): the quad of the region at the offset
int CBlinkingPicture::buildQuad(float x, float y) {
	const CFloatRect rect = _region.getWorldPointRect();
	const float left = (float)(x + rect._left);
	const float right = (float)(x + rect._right);
	const float top = (float)(y + rect._top);
	const float bottom = (float)(y + rect._bottom);

	dxQuad(g_beamVertices, left, top, right, bottom, 0.0f, 0.0f, 1.0f, 1.0f);

	return -1;
}

// CBlinkingPicture_vf20 (4610A0)
int CBlinkingPicture::updateAlpha() {
	if (_time > _blinkFreq) {
		const int rising = _rising;

		_time = 0;

		if (rising) {
			_alpha = (float)((double)_stepAlpha + _alpha);

			if (_alpha >= _maxAlpha) {
				_rising = 0;
				_alpha = _maxAlpha;
				applyAlpha(_alpha);

				return 0;
			}
		} else {
			_alpha = (float)((double)_alpha - _stepAlpha);

			if (_alpha <= _minAlpha) {
				_rising = 1;
				_alpha = _minAlpha;
			}
		}

		applyAlpha(_alpha);
	}

	return _time;
}

// ---- CKillingBeam ----

// CKillingBeam_ctor (479430)
CKillingBeam::CKillingBeam() {
}

// CKillingBeam_dtor (4794F0)
CKillingBeam::~CKillingBeam() {
	delete _end;
	_end = nullptr;
	delete _fire;
	_fire = nullptr;
}

// CKillingBeam_vf5 (479570)
int CKillingBeam::serialize(GameVar *node, int save, int flag) {
	CBeam::serialize(node, save, flag);

	if (save)
		return 0;

	_delayOn = Serializable_getInt(node, "m_nDelayOn");
	_delayOff = Serializable_getInt(node, "m_nDelayOff");
	_delayStart = Serializable_getInt(node, "m_nDelayStart");
	_idBeamEnd = Serializable_getInt(node, "m_nIdBeamEnd");
	_idFire = Serializable_getInt(node, "m_nIdFire");
	_idStartingSnd = Serializable_getInt(node, "m_nIdStartingSnd");
	_idEndSnd = Serializable_getInt(node, "m_nIdEndSnd");
	_curDelay = Serializable_getInt(node, "m_nCurDelay");

	return _curDelay;
}

// CKillingBeam_vf13 (479770): returns 0 as the exe does
int CKillingBeam::postLoad() {
	if (CBeam::postLoad()) {
		startSound(_idCycledSnd, 1);

		if (!_curDelay)
			_curDelay = _delayStart;
	}

	return 0;
}

// CKillingBeam_vf15 (4797B0)
int CKillingBeam::restartSound() {
	if (!(_flags & 0x10)) {
		runQueue();

		return startSound(_idCycledSnd, 1);
	}

	return _flags & 0x10;
}

// CKillingBeam_vf8 (4797E0)
int CKillingBeam::update(int ms) {
	if (_flags & 0x10) {
		_curDelay += ms;

		if (_curDelay > ((_flags & 4) ? _delayOn : _delayOff))
			toggle(0);
	}

	if (_flags & 4) {
		CScene *scene = getCurrentScene();
		WinRect rect;

		getRect(&rect);

		if (Scene_raycast(scene, rect.left, rect.top, rect.right, rect.bottom, "CHero")) {
			getRect(&rect);
			Scene_moveObjectChecked(getCurrentScene(), rect, this, 10, 7, 2);
		}

		if (_fire) {
			_fire->update(ms);
			updateFire(ms);
		}
	}

	return CBeam::update(ms);
}

// CKillingBeam_vf6 (4798E0)
int CKillingBeam::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != 17)
		return 0;

	if (_flags & 0x8000000)
		return 0;

	if (msg->_messageNum == 100)
		return toggle(0);

	if (msg->_messageNum != 110)
		return 0;

	if (_flags & 4)
		_flags |= 0x20;

	_flags |= 0x8000000;

	return 1;
}

// CKillingBeam_vf21 (479940): switches the beam on, or off when it runs
int CKillingBeam::toggle(int flag) {
	const int flags = _flags;

	_time = 0;
	_curDelay = 0;

	if (!(flags & 4) || (flags & 0x20)) {
		_alpha = 1.0f;
		applyAlpha(1.0f);
		_flags = (_flags & ~0x24) | 4;
		runQueue();
		startSound(_idStartingSnd, 0);
		startSound(_idCycledSnd, 1);
	} else {
		_flags = flags | 0x20;
		runQueue();
		startSound(_idEndSnd, 0);
	}

	return 1;
}

// CKillingBeam_vf16 (4799F0)
int CKillingBeam::load() {
	if (!CBeam::load())
		return 0;

	if (_idBeamEnd)
		createEnd();

	if (_idFire)
		createFire();

	return 1;
}

// CKillingBeam_vf18 (479A30)
int CKillingBeam::draw(void *screen, const WinPoint *offset) {
	if (_flags & 4) {
		if (_end)
			drawEnd(offset);

		CBeam::draw(screen, offset);

		if (_fire)
			drawFire(offset);
	}

	return _flags & 4;
}

// CKillingBeam_vf19 (479B90): the quad of the region, the texture turned for a vertical beam
int CKillingBeam::buildQuad(float x, float y) {
	const CFloatRect rect = _region.getWorldPointRect();
	const float left = (float)(x + rect._left);
	const float right = (float)(x + rect._right);
	const float top = (float)(y + rect._top);
	const float bottom = (float)(y + rect._bottom);

	dxQuad(g_beamVertices, left, top, right, bottom, 0.0f, 0.0f, 1.0f, 1.0f);

	if (!(_flags & 1)) {
		g_beamVertices[0]._u = 1.0f;
		g_beamVertices[0]._v = 0.0f;
		g_beamVertices[1]._u = 0.0f;
		g_beamVertices[1]._v = 0.0f;
		g_beamVertices[2]._u = 1.0f;
		g_beamVertices[2]._v = 1.0f;
		g_beamVertices[3]._u = 0.0f;
		g_beamVertices[3]._v = 1.0f;
	}

	return -1;
}

// CKillingBeam_createEnd (479EA0): where the two end pictures are drawn
void CKillingBeam::createEnd() {
	const CFloatRect rect = _region.getWorldPointRect();
	const double centerX = (rect._right + rect._left) * 0.5;
	const double centerY = (rect._bottom + rect._top) * 0.5;

	if (_flags & 1) {
		_end1X = (int)(rect._left - 3.0);
		_end1Y = (int)(centerY - 9.0);
		_end2X = (int)(rect._right - 3.0);
		_end2Y = (int)(centerY - 9.0);
	} else {
		_end1X = (int)(centerX - 9.0);
		_end1Y = (int)(rect._top - 3.0);
		_end2X = (int)(centerX - 9.0);
		_end2Y = (int)(rect._bottom - 3.0);
	}

	_end = lrGetTexture(_idBeamEnd);
}

// CKillingBeam_createFire (47A150): the fire runs from the first to the second end
void CKillingBeam::createFire() {
	const CFloatRect rect = _region.getWorldPointRect();
	const double centerX = (rect._right + rect._left) * 0.5;
	const double centerY = (rect._bottom + rect._top) * 0.5;

	if (_flags & 1) {
		_fireStartX = (int)(rect._left + 10.0);
		_fireStartY = (int)(centerY - 2.0);
		_fireEndX = (int)(rect._right - 10.0);
		_fireEndY = (int)(centerY - 2.0);
	} else {
		_fireStartX = (int)(centerX - 2.0);
		_fireStartY = (int)(rect._top + 10.0);
		_fireEndX = (int)(centerX - 2.0);
		_fireEndY = (int)(rect._bottom - 10.0);
	}

	_fireX = _fireStartX;
	_fireY = _fireStartY;
	_fire = lrCreateAniObject(_idFire);

	if (_fire) {
		Movement *movement = _fire->getMovementByIndex(1);

		if (movement)
			_fire->startAnimEx((uint16)movement->_id, 0, -1, -1);
	}
}

// CKillingBeam_drawEnd (47A420)
void CKillingBeam::drawEnd(const WinPoint *offset) {
	_end->_x = _end1X + offset->x;
	_end->_y = offset->y + _end1Y;
	_end->render(-1, -1, 0, 0);

	_end->_x = offset->x + _end2X;
	_end->_y = offset->y + _end2Y;
	_end->render(-1, -1, 0, 0);
}

// CKillingBeam_drawFire (47A4A0)
void CKillingBeam::drawFire(const WinPoint *offset) {
	if (!_fireTimer) {
		_fire->setPos(offset->x + _fireX, offset->y + _fireY);
		_fire->render();
	}
}

// CKillingBeam_updateFire (47A4F0): the fire moves at 0.7317 pixels per ms and starts over
void CKillingBeam::updateFire(int ms) {
	static const uint32 kSpeedBits = 0x3F3B512C;
	float speed;

	memcpy(&speed, &kSpeedBits, sizeof(speed));

	const bool horizontal = _flags & 1;
	int &position = horizontal ? _fireX : _fireY;
	const int end = horizontal ? _fireEndX : _fireEndY;
	const int start = horizontal ? _fireStartX : _fireStartY;

	position = (int)((double)(uint)ms * (double)speed + (double)position);

	if (position > end)
		_fireTimer += ms;

	if (_fireTimer <= 500) {
		if (_fireTimer > 200) {
			if (g_ngi->_rnd.getRandomNumber(32767) % 10 == 0) {
				_fireTimer = 0;
				position = start;
			}
		}
	} else {
		_fireTimer = 0;
		position = start;
	}
}

// ---- CPoolBeam ----

// PoolBeam_toggle (4863B0)
int CPoolBeam::toggle(int flag) {
	if (_flags & 4)
		_flags &= ~4;
	else
		_flags |= 4;

	return 1;
}

// PoolBeam_update (nullsub_5 4516C0)
int CPoolBeam::update(int ms) {
	return 0;
}

} // End of namespace Lostpilots

} // End of namespace NGI
