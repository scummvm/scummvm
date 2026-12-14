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
#include "ngi/objects.h"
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

} // End of namespace Lostpilots

} // End of namespace NGI
