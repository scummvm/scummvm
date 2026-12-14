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

	Serializable_string(node, save, "m_sFile", _file);
	Serializable_int(node, save, "m_nIdCycledSnd", _idCycledSnd);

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
		const double value = (double)dxTexelAlpha(_alphaCopy->_pixels[i]) * alpha;

		_texture->_pixels[i] = dxTexelSetAlpha(_texture->_pixels[i], (uint32)(int64)(value + (value < 0.0 ? -0.5 : 0.5)));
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

	Serializable_int(node, save, "m_nBlinkFreq", _blinkFreq);
	Serializable_float(node, save, "m_fMaxAlpha", _maxAlpha);
	Serializable_float(node, save, "m_fMinAlpha", _minAlpha);
	Serializable_float(node, save, "m_fStepAlpha", _stepAlpha);

	if (!save && isStatic())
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

	Serializable_int(node, save, "m_nDelayOn", _delayOn);
	Serializable_int(node, save, "m_nDelayOff", _delayOff);
	Serializable_int(node, save, "m_nDelayStart", _delayStart);
	Serializable_int(node, save, "m_nIdBeamEnd", _idBeamEnd);
	Serializable_int(node, save, "m_nIdFire", _idFire);
	Serializable_int(node, save, "m_nIdStartingSnd", _idStartingSnd);
	Serializable_int(node, save, "m_nIdEndSnd", _idEndSnd);
	Serializable_int(node, save, "m_nCurDelay", _curDelay);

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

// ---- CSignalBeam ----

// CSignalBeam_ctor (47A6D0)
CSignalBeam::CSignalBeam() {
}

// CSignalBeam_copyCtor (47A730): the original gets the copy as its child
CSignalBeam::CSignalBeam(const CSignalBeam &src) : CBeam(src) {
	_maxLength = src._maxLength;
	_startX = src._startX;
	_startY = src._startY;
	_curX = src._startX;
	_curY = src._startY;
	_hitId = 0;
	_hit = nullptr;
	_reflector = nullptr;
	_child = nullptr;
	const_cast<CSignalBeam &>(src)._child = this;
	_collideBits = -1;
}

CSignalBeam::~CSignalBeam() {
}

// CSignalBeam_vf5 (47A7D0)
int CSignalBeam::serialize(GameVar *node, int save, int flag) {
	CBeam::serialize(node, save, flag);

	if (flag) {
		if (save) {
			Serializable_savePoint(node, "m_ptStep", _stepX, _stepY);
		} else {
			GameVar *step = findSubVar(node, "Point", "m_ptStep");

			if (step) {
				_stepX = step->getAttrAsInt("x");
				_stepY = step->getAttrAsInt("y");
			}
		}
	}

	Serializable_int(node, save, "m_nMaxLength", _maxLength);
	Serializable_int(node, save, "m_dwCollideBits", _collideBits);

	if (!_maxLength)
		_maxLength = 300;

	if (!save)
		_region._pos._z = -50.0;

	return _maxLength;
}

// CSignalBeam_vf8 (47A930)
int CSignalBeam::update(int ms) {
	CBeam::update(ms);
	trace(1);

	return 0;
}

// CSignalBeam_retrace (47A950): the beam and all its children are traced again
void CSignalBeam::retrace() {
	_hitId = 0;
	trace(0);

	for (CSignalBeam *child = _child; child; child = child->_child) {
		child->_hitId = 0;
		child->trace(0);
	}
}

// CSignalBeam_vf6 (47A990)
int CSignalBeam::handleMessage(Command *msg, int flag) {
	if (msg->_cmd == 17) {
		if (msg->_messageNum == 111) {
			if (!_reflector)
				clearChain(0);
		} else {
			if (msg->_messageNum != 112)
				return 0;

			if (!_reflector) {
				retrace();

				return 1;
			}
		}
	}

	return 1;
}

// CSignalBeam_trace (47A9F0): the beam grows from the start by the step until it hits an object
void CSignalBeam::trace(int post) {
	CScene *scene = getCurrentScene();
	int length = 0;

	_curX = _startX;
	_curY = _startY;

	if (_maxLength <= 0) {
		_hitId = 0;
		return;
	}

	for (;;) {
		_hit = scene->findObjectInCell(_curX, _curY, nullptr, _reflector, -1);

		if (!_hit) {
			_curX += _stepX;
			_curY += _stepY;
			length = ABS(_curX + _curY - _startY - _startX);
		} else {
			const int bits = static_cast<CPhysicalObject *>(_hit)->_categoryBits;

			if ((_collideBits & bits) != 0 && (bits & 0x80) == 0)
				break;

			_curX += _stepX;
			_curY += _stepY;
		}

		if (length >= _maxLength) {
			_hitId = 0;
			return;
		}
	}

	if (_hit->_id == _hitId)
		return;

	if (_child) {
		_child->removeChain(post);
		_child = nullptr;
	}

	if (_hit->_id) {
		if (isKindOf(_hit, "CBeamReflector")) {
			static_cast<CBeamReflector *>(_hit)->addHit(this);
		} else if (post) {
			Command command(0, 17, 109, 0, 0, 0, 1, 0, 0, 0);

			_hit->handleMessage(&command, 0);
		}
	}

	if (_hitId) {
		CGameObject *old = Scene_getChildById(scene, _hitId);

		if (old) {
			if (isKindOf(old, "CBeamReflector")) {
				static_cast<CBeamReflector *>(old)->removeHit(this);
			} else if (post) {
				Command command(0, 17, 110, 0, 0, 0, 1, 0, 0, 0);

				old->handleMessage(&command, 0);
			}
		}
	}

	_hitId = _hit->_id;
}

// CSignalBeam_vf19 (47AD60): the strip from the start to the end of the beam, ten pixels thick
int CSignalBeam::buildQuad(float x, float y) {
	if (_stepX) {
		double x0;
		double x1;

		if (_stepX <= 0) {
			x0 = (double)_curX + x;
			x1 = (double)_startX + x;
		} else {
			x0 = (double)_startX + x;
			x1 = (double)_curX + x;
		}

		const double center = (double)_startY + y;

		dxQuad(g_beamVertices, (float)x0, (float)(center - 5.0), (float)x1, (float)(center + 5.0), 0.0f, 0.0f, 1.0f, 1.0f);
	} else {
		const double center = (double)_startX + x;
		double y0;
		double y1;

		if (_stepY <= 0) {
			y0 = (double)_curY + y;
			y1 = (double)_startY + y;
		} else {
			y0 = (double)_startY + y;
			y1 = (double)_curY + y;
		}

		dxQuad(g_beamVertices, (float)(center - 5.0), (float)y0, (float)(center + 5.0), (float)y1, 0.0f, 0.0f, 1.0f, 1.0f);
		g_beamVertices[0]._u = 1.0f;
		g_beamVertices[0]._v = 0.0f;
		g_beamVertices[1]._u = 0.0f;
		g_beamVertices[1]._v = 0.0f;
		g_beamVertices[2]._u = 1.0f;
		g_beamVertices[2]._v = 1.0f;
		g_beamVertices[3]._u = 0.0f;
		g_beamVertices[3]._v = 1.0f;
	}

	return 0;
}

// CSignalBeam_vf13 (47B060)
int CSignalBeam::postLoad() {
	if (!CBeam::postLoad())
		return 0;

	const WinPoint topLeft = _region.getTopLeft();

	_startX = topLeft.x;
	_startY = topLeft.y;
	_curX = topLeft.x;
	_curY = topLeft.y;

	if (!_reflector) {
		retrace();
		startSound(_idCycledSnd, 1);
	}

	return 1;
}

// CSignalBeam_removeChain (47B0D0): the beam and its children leave the scene and are deleted
void CSignalBeam::removeChain(int post) {
	if (_child) {
		_child->removeChain(post);
		_child = nullptr;
	}

	if (_hitId && post) {
		CGameObject *old = Scene_getChildById(getCurrentScene(), _hitId);

		if (old) {
			if (isKindOf(old, "CBeamReflector")) {
				static_cast<CBeamReflector *>(old)->removeHit(this);
			} else {
				Command command(0, 17, 110, 0, 0, 0, 1, 0, 0, 0);

				old->handleMessage(&command, 0);
			}
		}
	}

	Scene_removeChild(getCurrentScene(), this);
	delete this;
}

// CSignalBeam_clearChain (47B1B0)
void CSignalBeam::clearChain(int post) {
	if (_child) {
		_child->removeChain(post);
		_child = nullptr;
	}
}

// ---- CReflectorState ----

// CReflectorState_vf5 (47B2C0)
int CReflectorState::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	Common::Point *points[4] = { &_reflectFromBottom, &_reflectFromLeft, &_reflectFromRight, &_reflectFromTop };
	const char *names[4] = { "m_ptReflectFromBottom", "m_ptReflectFromLeft", "m_ptReflectFromRight", "m_ptReflectFromTop" };

	if (save) {
		for (int i = 0; i < 4; i++)
			Serializable_savePoint(node, names[i], points[i]->x, points[i]->y);

		return _reflectFromTop.y;
	}

	for (int i = 0; i < 4; i++) {
		GameVar *point = findSubVar(node, "Point", names[i]);

		if (point) {
			points[i]->x = point->getAttrAsInt("x");
			points[i]->y = point->getAttrAsInt("y");
		}
	}

	return _reflectFromTop.y;
}

// CReflectorState_reflect (47B530)
Common::Point CReflectorState::reflect(const Common::Point &direction) const {
	const int axis = direction.x ? direction.x : direction.y;
	const int length = ABS(axis);
	const Common::Point *side = nullptr;

	if (direction.x > 0)
		side = &_reflectFromLeft;
	else if (direction.x < 0)
		side = &_reflectFromRight;
	else if (direction.y > 0)
		side = &_reflectFromTop;
	else if (direction.y < 0)
		side = &_reflectFromBottom;

	if (!side)
		return Common::Point(0, 0);

	return Common::Point(length * side->x, length * side->y);
}

// ---- CBeamReflector ----

// CBeamReflector_ctor (47B660)
CBeamReflector::CBeamReflector() {
}

// CBeamReflector_dtor (47B700)
CBeamReflector::~CBeamReflector() {
	for (uint i = 0; i < _moveIds.size(); i++)
		delete _moveIds[i];

	for (uint i = 0; i < _reflectorStates.size(); i++)
		delete _reflectorStates[i];
}

// CBeamReflector_vf5 (47B830)
int CBeamReflector::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	if (flag && save) {
		Serializable_saveArray(node, "m_apMoveIds", _moveIds, flag);
		Serializable_saveArray(node, "m_apReflectorStates", _reflectorStates, flag);
	} else if (flag) {
		GameVar *ids = findSubVar(node, "Array", "m_apMoveIds");

		if (ids) {
			for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj) {
				CSerializable *object = Serializable_createByName(child->_varName.c_str());

				if (!object)
					continue;

				object->serialize(child, 0, flag);
				_moveIds.push_back(static_cast<CMovementId *>(object));
			}
		}

		GameVar *states = findSubVar(node, "Array", "m_apReflectorStates");

		if (states) {
			for (GameVar *child = states->_subVars; child; child = child->_nextVarObj) {
				CSerializable *object = Serializable_createByName(child->_varName.c_str());

				if (!object)
					continue;

				object->serialize(child, 0, flag);
				_reflectorStates.push_back(static_cast<CReflectorState *>(object));
			}
		}
	}

	Serializable_int(node, save, "m_nCurrentState", _currentState);

	if (!save)
		_region._pos._z = -100.0;

	return _currentState;
}

// CBeamReflector_vf8 (47BC80)
int CBeamReflector::update(int ms) {
	return CAnimatedObject::update(ms);
}

// CBeamReflector_vf6 (47BC90)
int CBeamReflector::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != 17)
		return 0;

	if (msg->_messageNum == 100)
		return activate(0);

	if (msg->_messageNum != 111)
		return 0;

	_hits.clear();

	return 1;
}

// CBeamReflector_vf21 (47BD10): the next state, the beams are reflected anew
int CBeamReflector::activate(int flag) {
	for (uint i = 0; i < _hits.size(); i++)
		_hits[i]->clearChain(1);

	if (_currentState >= (int)_reflectorStates.size() - 1)
		_currentState = 0;
	else
		_currentState++;

	if (_currentState < (int)_moveIds.size())
		setStatics(CMovementId_getId(_moveIds[_currentState]));

	for (uint i = 0; i < _hits.size(); i++)
		reflectBeam(_hits[i]);

	return 1;
}

// CBeamReflector_addHit (47BDC0)
void CBeamReflector::addHit(CSignalBeam *beam) {
	_hits.push_back(beam);
	reflectBeam(beam);
}

// CBeamReflector_removeHit (47BF40)
bool CBeamReflector::removeHit(CSignalBeam *beam) {
	for (uint i = 0; i < _hits.size(); i++) {
		if (_hits[i] == beam) {
			_hits.remove_at(i);

			return true;
		}
	}

	return false;
}

// CBeamReflector_reflectBeam (47BFB0): a new beam leaves from the point of the hit
void CBeamReflector::reflectBeam(CSignalBeam *beam) {
	if (_currentState >= (int)_reflectorStates.size())
		return;

	const Common::Point direction = _reflectorStates[_currentState]->reflect(Common::Point(beam->_stepX, beam->_stepY));

	if (direction.x || direction.y) {
		CSignalBeam *child = new CSignalBeam(*beam);

		child->_startX = beam->_curX;
		child->_startY = beam->_curY;
		child->setPosition(beam->_curX, beam->_curY);
		child->_stepX = direction.x;
		child->_stepY = direction.y;
		child->_reflector = this;
		Scene_addChild(getCurrentScene(), child);
	}
}

// ---- CBeamDetector ----

// CBeamDetector_ctor (47C120)
CBeamDetector::CBeamDetector() {
	_categoryBits = 1024;
}

// CBeamDetector_copyCtor (47C220)
CBeamDetector::CBeamDetector(const CBeamDetector &src) : CPhysicalObject(src), _cmdBeamStart(src._cmdBeamStart),
		_cmdBeamStop(src._cmdBeamStop), _idMoveStart(src._idMoveStart), _idMoveStop(src._idMoveStop) {
	_categoryBits = 1024;
}

// CBeamDetector_clone (47C1A0)
CGameObject *CBeamDetector::clone() {
	return new CBeamDetector(*this);
}

// CBeamDetector_vf5 (47C340)
int CBeamDetector::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdMoveStart", _idMoveStart);
	Serializable_int(node, save, "m_nIdMoveStop", _idMoveStop);

	if (flag) {
		if (save) {
			saveEvent(node, "m_cmdBeamStart", &_cmdBeamStart);
			saveEvent(node, "m_cmdBeamStop", &_cmdBeamStop);
		} else {
			loadEvent(node, "m_cmdBeamStart", &_cmdBeamStart);
			loadEvent(node, "m_cmdBeamStop", &_cmdBeamStop);
		}
	}

	if (!save)
		_region.setZ(30);

	_categoryBits = 1024;

	return _idMoveStop;
}

// CBeamDetector_vf6 (47C4F0): 109 the beam arrives, 110 it is gone
int CBeamDetector::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != 17)
		return 0;

	if (msg->_messageNum == 109) {
		if (static_cast<int16>(_cmdBeamStart._parentId))
			_cmdBeamStart.postMessage();

		resetToStatics();
		startMovement(_idMoveStart);

		return 1;
	}

	if (msg->_messageNum != 110)
		return 0;

	if (static_cast<int16>(_cmdBeamStop._parentId))
		_cmdBeamStop.postMessage();

	resetToStatics();
	startMovement(_idMoveStop);

	return 1;
}

// ---- CBeamDetectorEx ----

// CBeamDetectorEx_ctor (47C630)
CBeamDetectorEx::CBeamDetectorEx() {
	_categoryBits = -129;
	_collideBits = -7;
}

// CBeamDetectorEx_copyCtor (47C730)
CBeamDetectorEx::CBeamDetectorEx(const CBeamDetectorEx &src) : CBeamDetector(src), _cmdBeamStartEx(src._cmdBeamStartEx),
		_cmdBeamStopEx(src._cmdBeamStopEx) {
	_categoryBits = -129;
	_collideBits = -7;
}

// CBeamDetectorEx_clone (47C6B0)
CGameObject *CBeamDetectorEx::clone() {
	return new CBeamDetectorEx(*this);
}

// CBeamDetectorEx_vf5 (47C840)
int CBeamDetectorEx::serialize(GameVar *node, int save, int flag) {
	const int result = CBeamDetector::serialize(node, save, flag);

	if (flag) {
		if (save) {
			saveEvent(node, "m_cmdBeamStartEx", &_cmdBeamStartEx);
			saveEvent(node, "m_cmdBeamStopEx", &_cmdBeamStopEx);
		} else {
			loadEvent(node, "m_cmdBeamStartEx", &_cmdBeamStartEx);
			loadEvent(node, "m_cmdBeamStopEx", &_cmdBeamStopEx);
		}
	}

	_categoryBits = -129;
	_collideBits = -7;

	return result;
}

// CBeamDetectorEx_vf6 (47C970)
int CBeamDetectorEx::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != 17)
		return 0;

	if (msg->_messageNum == 109) {
		if (static_cast<int16>(_cmdBeamStart._parentId))
			_cmdBeamStart.postMessage();

		if (static_cast<int16>(_cmdBeamStartEx._parentId))
			_cmdBeamStartEx.postMessage();

		resetToStatics();
		startMovement(_idMoveStart);

		return 1;
	}

	if (msg->_messageNum != 110)
		return 0;

	if (static_cast<int16>(_cmdBeamStop._parentId))
		_cmdBeamStop.postMessage();

	if (static_cast<int16>(_cmdBeamStopEx._parentId))
		_cmdBeamStopEx.postMessage();

	resetToStatics();
	startMovement(_idMoveStop);

	return 1;
}

// CKillingBeam_vf9 (479A80)
int CKillingBeam::debugDraw(void *screen, WinPoint *offset) {
	if (!_end)
		return CVisibleObject::debugDraw(screen, offset);

	WinRect rect = _region.getBoundsRect();

	offsetRect(&rect, offset->x, offset->y);
	drawRectLines(14474460, rect);
	drawText(_name.c_str(), rect.left, rect.bottom);

	return 0;
}

// CSignalBeam_vf9 (47AC70)
int CSignalBeam::debugDraw(void *screen, WinPoint *offset) {
	CVisibleObject::debugDraw(screen, offset);

	int x = _startX;
	int y = _startY;

	// guard: the original loops until the end point is hit exactly
	for (int steps = 0; (x != _curX || y != _curY) && steps < 4096; steps++) {
		const int cx = offset->x + x;
		const int cy = offset->y + y;

		vrtLine(16711680, 0xFFFFFFFF, cx - 1, cy, cx + 1, cy);
		vrtLine(16711680, 0xFFFFFFFF, cx, cy - 1, cx, cy + 1);
		x += _stepX;
		y += _stepY;
	}

	const int cx = offset->x + x;
	const int cy = offset->y + y;

	vrtLine(16776960, 0xFFFFFFFF, cx - 2, cy, cx + 2, cy);
	vrtLine(16776960, 0xFFFFFFFF, cx, cy - 2, cx, cy + 2);

	return 0;
}

} // End of namespace Lostpilots

} // End of namespace NGI
