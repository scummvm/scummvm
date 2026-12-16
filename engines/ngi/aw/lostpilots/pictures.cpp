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
#include "ngi/gfx.h"
#include "ngi/objects.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/render.h"

namespace NGI {

namespace Lostpilots {

// CAwPicture_loadTiles (45DA80) clamps the device caps to 1024
static const int kMaxTileSize = 1024;

// ---- CAwPicture ----

// CAwPicture_ctor (45D600)
CAwPicture::CAwPicture() {
}

// CAwPicture_copyCtor (45D6B0)
CAwPicture::CAwPicture(const CAwPicture &src) : CVisibleObject(src) {
	_useDirectX = src._useDirectX;
	_n304 = src._n304;
	_texture = nullptr;
	for (int i = 0; i < 4; i++)
		_copy288[i] = src._copy288[i];
	_file = src._file;
}

// CAwPicture_dtor (45D7B0)
CAwPicture::~CAwPicture() {
	CAwPicture::unload();
}

// CAwPicture_vf5 (45D9E0)
int CAwPicture::serialize(GameVar *node, int save, int flag) {
	CVisibleObject::serialize(node, save, flag);

	Serializable_string(node, save, "m_sFile", _file);
	Serializable_int(node, save, "m_bUseDirectX", _useDirectX);

	return _useDirectX;
}

// CAwPicture_vf16 (45D840)
int CAwPicture::load() {
	if (_useDirectX) {
		if (_tiles.empty())
			return loadTiles();

		return 1;
	}

	if (_texture)
		return 1;

	if (!_idVis)
		return 1;

	_texture = lrGetTexture(_idVis);

	return _texture != nullptr;
}

// CAwPicture_vf17 (45E510)
int CAwPicture::unload() {
	delete _texture;
	_texture = nullptr;
	_tiles.clear();

	return 0;
}

// CAwPicture_setFile (45E040)
bool CAwPicture::setFile(const Common::String &file) {
	_useDirectX = 1;
	_file = file;

	return loadTiles();
}

// CAwPicture_loadTiles (45DA80): the picture is cut into textures of at most 1024 x 1024
bool CAwPicture::loadTiles() {
	DxTexturePtr picture = dxCreateTextureFromFile(_file);

	if (!picture)
		return false;

	const int width = picture->_width;
	const int height = picture->_height;
	const int tileWidth = kMaxTileSize;
	const int tileHeight = kMaxTileSize;
	const int columns = width / tileWidth + 1;
	const int rows = height / tileHeight + 1;
	int top = 0;

	_tiles.clear();

	for (int row = 0; row < rows; row++, top += tileHeight) {
		int left = 0;
		int textureWidth = tileWidth;

		for (int column = 0; column < columns; column++, left += tileWidth) {
			int textureHeight = tileHeight;

			if (column == columns - 1) {
				textureWidth = nextPowerOfTwo(width - tileWidth * (columns - 1));
			}

			if (row == rows - 1)
				textureHeight = nextPowerOfTwo(height - tileHeight * (rows - 1));

			DxTile tile;

			tile._x = (float)left;
			tile._y = (float)top;
			tile._u0 = 0.0f;
			tile._v0 = 0.0f;

			if (column == columns - 1) {
				tile._width = (float)((double)width - tile._x);
				tile._u1 = (float)(tile._width / (double)textureWidth);
			} else {
				tile._u1 = 1.0f;
				tile._width = (float)tileWidth;
			}

			if (row == rows - 1) {
				tile._height = (float)((double)height - tile._y);
				tile._v1 = (float)(tile._height / (double)textureHeight);
			} else {
				tile._v1 = 1.0f;
				tile._height = (float)tileHeight;
			}

			tile._texture = dxCopyRect(*picture, (int)tile._x, (int)tile._y, (int)(tile._width + tile._x),
			                           (int)(tile._height + tile._y), textureWidth, textureHeight);
			_tiles.push_back(tile);

			textureWidth = tileWidth;
		}
	}

	return true;
}

// CAwPicture_drawTile (45E070): the quad of the tile is half a pixel larger on every side
void CAwPicture::drawTile(int index, float x, float y) {
	const DxTile &tile = _tiles[index];
	DxVertex vertices[4];

	const float x0 = (float)((double)tile._x - 0.5 + x);
	const float x1 = (float)((double)tile._width + tile._x + x + 0.5);
	const float y0 = (float)((double)tile._y - 0.5 + y);
	const float y1 = (float)((double)tile._height + tile._y + y + 0.5);

	dxQuad(vertices, x0, y0, x1, y1, tile._u0, tile._v0, tile._u1, tile._v1);

	if (tile._texture)
		dxDrawStrip(*tile._texture, vertices);
}

// CAwPicture_vf18 (45D8C0)
int CAwPicture::draw(void *screen, const WinPoint *offset) {
	if (_tiles.empty() && !_texture)
		load();

	if (_useDirectX) {
		const float x = (float)(_region._pos._x + (double)offset->x);
		const float y = (float)(_region._pos._y + (double)offset->y);

		for (uint i = 0; i < _tiles.size(); i++)
			drawTile(i, x, y);
	} else if (_texture && _visibleFlag) {
		const WinPoint topLeft = _region.getTopLeft();

		_texture->_x = offset->x + topLeft.x;
		_texture->_y = offset->y + topLeft.y;
		_texture->render(-1, -1, 0, 0);
	}

	return CVisibleObject::draw(screen, offset);
}

// ---- CAwDynamicDxPicture ----

// CAwDynamicDxPicture_ctor (45E620)
CAwDynamicDxPicture::CAwDynamicDxPicture() {
}

// CAwDynamicDxPicture_ctorSized (45E6B0)
CAwDynamicDxPicture::CAwDynamicDxPicture(int width, int height, uint32 color) {
	_height = (float)height;
	_width = (float)width;
	_pos[0] = 0.0f;
	_pos[1] = 0.0f;
	_u0 = 0.0f;
	_u1 = (float)((double)_width / (double)nextPowerOfTwo(width));
	_v0 = 0.0f;
	_v1 = (float)((double)_height / (double)nextPowerOfTwo(height));
	_fillColor = color;
	_created = 0;
}

// CAwDynamicDxPicture_vf16 (45EA80): a texture of the size, filled with the colour
int CAwDynamicDxPicture::load() {
	if (_created == 1 || (_height == 0.0f && _width == 0.0f))
		return 0;

	const int width = (int)_width;
	const int height = (int)_height;

	DxTexturePtr texture(new DxTexture(roundUpPowerOfTwo(width), roundUpPowerOfTwo(height)));

	// D3DCOLOR 0xAARRGGBB to the texture format
	const uint32 texel = dxTexelFromColor(_fillColor);

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++)
			texture->_pixels[y * texture->_width + x] = texel;
	}

	_texture = texture;
	_created = 1;

	return 1;
}

// CAwDynamicDxPicture_vf17 (45EA40)
int CAwDynamicDxPicture::unload() {
	_texture.reset();
	_created = 0;

	return 0;
}

// CAwDynamicDxPicture_vf18 (45E7E0)
int CAwDynamicDxPicture::draw(void *screen, const WinPoint *offset) {
	CVisibleObject::draw(screen, offset);

	if (_created != 1)
		load();

	if (!_created)
		return 0;

	const float x = (float)(_region._pos._x + (double)offset->x);
	const float y = (float)(_region._pos._y + (double)offset->y);
	const float x0 = (float)((double)x - 0.5);
	const float x1 = (float)((double)x + _width + 0.5);
	const float y0 = (float)((double)y - 0.5);
	const float y1 = (float)((double)y + _height + 0.5);
	DxVertex vertices[4];

	dxQuad(vertices, x0, y0, x1, y1, _u0, _v0, _u1, _v1);

	if (_texture)
		dxDrawStrip(*_texture, vertices);

	return 1;
}

// CAwDynamicDxPicture_setAlpha (45ED50): the alpha byte of every texel
bool CAwDynamicDxPicture::setAlpha(byte alpha) {
	if (!_texture)
		return false;

	uint32 *pixels = _texture->_pixels.data();
	const uint count = _texture->_pixels.size();

	for (uint i = 0; i < count; i++)
		pixels[i] = dxTexelSetAlpha(pixels[i], alpha);

	return true;
}

// ---- CFader ----

// CFader_ctor (461260)
CFader::CFader() {
}

// CFader_ctorFull (4612C0)
CFader::CFader(int width, int height, uint32 color, byte target, int step, int delay) : CAwDynamicDxPicture(width, height, color) {
	_targetAlpha = target;
	_step = step;
	_delay = delay;
	_curAlpha = color >> 24;
	_timer = 0;
}

// CFader_vf8 (461330)
int CFader::update(int ms) {
	if (_curAlpha != _targetAlpha) {
		if (_timer >= 0) {
			_timer -= ms;
		} else {
			_curAlpha = (byte)(_curAlpha + (byte)_step);
			setAlpha(_curAlpha);
			_timer = _delay;
		}
	}

	return _timer;
}

// ---- CDxPhase ----

// CDxPhase_ctor (45EE90)
CDxPhase::CDxPhase() {
}

// CDxPhase_copyCtor (45EF70)
CDxPhase::CDxPhase(const CDxPhase &src) : CSerializable(src) {
	_delay = src._delay;
	_file = src._file;
	_ofsX = src._ofsX;
	_ofsY = src._ofsY;
	_left = src._left;
	_top = src._top;
	_width = src._width;
	_height = src._height;
	_u0 = src._u0;
	_v0 = src._v0;
	_u1 = src._u1;
	_v1 = src._v1;
	_texture = src._texture;
	_dynAlpha = src._dynAlpha;
	_alpha = src._alpha;
	_alphaCopy = src._alphaCopy;
}

// CDxPhase_dtor (45EF10)
CDxPhase::~CDxPhase() {
	release();
}

// CDxPhase_vf5 (45F010)
int CDxPhase::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	Serializable_string(node, save, "m_sFile", _file);
	Serializable_int(node, save, "m_nDelay", _delay);

	// CDxPhase_vf5 (468330)
	if (g_ngi->_gameVersion >= 200605)
		Serializable_int(node, save, "m_bDynAlpha", _dynAlpha);

	if (flag) {
		if (save) {
			Serializable_savePoint(node, "m_ptOfs", _ofsX, _ofsY);
		} else {
			GameVar *point = findSubVar(node, "Point", "m_ptOfs");

			if (point) {
				_ofsX = point->getAttrAsInt("x");
				_ofsY = point->getAttrAsInt("y");
			}
		}
	}

	return _ofsY;
}

// CDxPhase_vf6 (45F700)
int CDxPhase::ensureTexture() {
	if (!_texture && !_file.empty()) {
		loadTexture(_file);

		// CDxPhase_vf6 (468A70): the copy that setAlpha takes the alpha from
		if (g_ngi->_gameVersion >= 200605 && _dynAlpha && _texture)
			_alphaCopy = DxTexturePtr(new DxTexture(*_texture));
	}

	return 1;
}

// CDxPhase_setAlpha (468AC0): the alpha of the copy times alpha, the colours of the texture stay
int CDxPhase::setAlpha(float alpha) {
	if (!_dynAlpha)
		return 0;

	// guard: the original reads the surface and the texture without a test
	if (_texture && _alphaCopy) {
		const uint count = MIN(_texture->_pixels.size(), _alphaCopy->_pixels.size());

		for (uint i = 0; i < count; i++) {
			const double value = (double)dxTexelAlpha(_alphaCopy->_pixels[i]) * alpha;

			_texture->_pixels[i] = dxTexelSetAlpha(_texture->_pixels[i], (uint32)(int64)(value + (value < 0.0 ? -0.5 : 0.5)));
		}
	}

	_alpha = alpha;

	return 1;
}

// CDxPhase_loadTexture (45F140): D3DX_DEFAULT size, the file size (no power of two device)
bool CDxPhase::loadTexture(const Common::String &file) {
	DxTexturePtr picture = dxCreateTextureFromFile(file);

	if (!picture)
		return false;

	_ofsX = 0;
	_ofsY = 0;

	const double fileWidth = (double)picture->_width;
	const double fileHeight = (double)picture->_height;

	_texture = picture;
	_v0 = 0.0f;
	_u0 = 0.0f;
	_u1 = (float)(fileWidth / (double)_texture->_width);
	_v1 = (float)(fileHeight / (double)_texture->_height);
	_width = (float)fileWidth;
	_height = (float)fileHeight;
	_left = (float)(fileWidth * -0.5);
	_top = (float)(fileHeight * -0.5);

	return true;
}

// CDxPhase_release (45F6E0)
void CDxPhase::release() {
	_texture.reset();
	_alphaCopy.reset();
}

// CDxPhase_draw (45F310)
void CDxPhase::draw(float x, float y) {
	if (!_texture)
		return;

	const float x0 = (float)((double)_left - 0.5 + x);
	const float x1 = (float)((double)_width + _left + x + 0.5);
	const float y0 = (float)((double)_top - 0.5 + y);
	const float y1 = (float)((double)_height + _top + y + 0.5);
	DxVertex vertices[4];

	dxQuad(vertices, x0, y0, x1, y1, _u0, _v0, _u1, _v1);
	dxDrawStrip(*_texture, vertices);
}

// CDxPhase_drawStretched (45F4E0)
void CDxPhase::drawStretched(const WinRect &rect, bool stretchX, bool stretchY) {
	if (!_texture)
		return;

	float x0;
	double x1;
	float y0;
	double y1;

	if (stretchX) {
		x0 = (float)rect.left;
		x1 = (double)rect.right;
	} else {
		const double middle = (double)((rect.left + rect.right) / 2);

		x0 = (float)(middle - 0.5 + _left);
		x1 = middle + 0.5 - _left;
	}

	if (stretchY) {
		y0 = (float)rect.top;
		y1 = (double)rect.bottom;
	} else {
		const float middle = (float)((double)((rect.top + rect.bottom) / 2) - 0.5);

		y0 = (float)((double)middle + _top);
		y1 = (double)middle - _top;
	}

	DxVertex vertices[4];

	dxQuad(vertices, x0, y0, (float)x1, (float)y1, _u0, _v0, _u1, _v1);
	dxDrawStrip(*_texture, vertices);
}

// ---- CDxMovement ----

// CDxMovement_ctor (45F7B0)
CDxMovement::CDxMovement() {
}

CDxMovement::~CDxMovement() {
	clearPhases();
}

// CDxMovement_vf5 (45F8A0)
int CDxMovement::serialize(GameVar *node, int save, int flag) {
	CStaticGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nLoopDelay", _loopDelay);

	if (flag && save) {
		Serializable_saveArray(node, "m_aPhases", _phases, flag);
	} else if (flag) {
		GameVar *array = findSubVar(node, "Array", "m_aPhases");

		if (array) {
			for (GameVar *child = array->_subVars; child; child = child->_nextVarObj) {
				CSerializable *phase = Serializable_createByName(child->_varName.c_str());

				if (!phase) {
					warning("CDxMovement::serialize: no class %s", child->_varName.c_str());
					continue;
				}

				phase->serialize(child, 0, flag);
				_phases.push_back(static_cast<CDxPhase *>(phase));
			}
		}
	}

	return 1;
}

// CDxMovement_vf6 (45FE80)
int CDxMovement::ensureTextures() {
	for (uint i = 0; i < _phases.size(); i++) {
		if (!_phases[i]->ensureTexture())
			return 0;
	}

	return 1;
}

// CDxMovement_clearPhases (45FB50)
void CDxMovement::clearPhases() {
	for (uint i = 0; i < _phases.size(); i++)
		delete _phases[i];

	_phases.clear();
}

// CDxMovement_draw (45FBA0)
void CDxMovement::draw(const WinPoint *offset) {
	if (!_phases.empty()) {
		// CDxMovement_draw (468F90)
		if (g_ngi->_gameVersion >= 200605 && _alpha != _phases[_curPhase]->_alpha)
			_phases[_curPhase]->setAlpha(_alpha);

		_phases[_curPhase]->draw((float)offset->x, (float)offset->y);
	}
}

// CDxMovement_drawStretched (45FBF0)
void CDxMovement::drawStretched(const WinRect &rect, bool stretchX, bool stretchY) {
	if (!_phases.empty()) {
		// CDxMovement_drawStretched (469010)
		if (g_ngi->_gameVersion >= 200605 && _alpha != _phases[_curPhase]->_alpha)
			_phases[_curPhase]->setAlpha(_alpha);

		_phases[_curPhase]->drawStretched(rect, stretchX, stretchY);
	}
}

// CDxMovement_setAlpha (469310)
int CDxMovement::setAlpha(float alpha) {
	_alpha = alpha;

	return 1;
}

// CDxMovement_advance (45FC40)
void CDxMovement::advance(int ms) {
	_timer -= ms;

	if (_timer <= 0) {
		_curPhase++;

		if (_curPhase >= (int)_phases.size())
			_curPhase = 0;

		_timer = _loopDelay * _phases[_curPhase]->_delay;
	}
}

// CDxMovement_copyFrom (45FC80)
void CDxMovement::copyFrom(const CDxMovement &src) {
	clearPhases();

	_curPhase = src._curPhase;
	_loopDelay = src._loopDelay;
	_timer = src._timer;

	for (uint i = 0; i < src._phases.size(); i++)
		_phases.push_back(new CDxPhase(*src._phases[i]));
}

// ---- CMovingPicture ----

// CMovingPicture_ctor (45FF50)
CMovingPicture::CMovingPicture() {
}

// CMovingPicture_ctorFrom (460000)
CMovingPicture::CMovingPicture(const CFloatPoint &speed, const Common::Point &position) {
	_speed._x = speed._x;
	_speed._y = speed._y;
	_posX = position.x;
	_posY = position.y;
}

CMovingPicture::~CMovingPicture() {
}

// CMovingPicture_vf5 (4601A0)
int CMovingPicture::serialize(GameVar *node, int save, int flag) {
	int result = CAwPicture::serialize(node, save, flag);

	if (flag && save) {
		Serializable_saveMember(node, "m_ptSpeed", &_speed, flag);
	} else if (flag) {
		GameVar *speed = findSubVar(node, "FloatPoint", "m_ptSpeed");

		if (speed)
			result = _speed.serialize(speed, 0, flag);
	}

	return result;
}

// CMovingPicture_vf8 (4600F0): moves by the speed of the elapsed time
int CMovingPicture::update(int ms) {
	const double elapsed = (double)(uint)ms;
	const WinPoint step = CFloatPoint(_speed._x * elapsed, _speed._y * elapsed).toIntPoint();
	WinPoint position;

	getPosition(&position);
	setPosition(step.x + position.x, step.y + position.y);

	return CAwPicture::update(ms);
}

// CMovingPicture_vf13 (460270)
int CMovingPicture::postLoad() {
	WinPoint position;

	getPosition(&position);
	_posX = position.x;
	_posY = position.y;

	return 1;
}

// CAwPicture_vf9 (45E260): the frames of the tiles, or of the picture
int CAwPicture::debugDraw(void *screen, WinPoint *offset) {
	if (_useDirectX) {
		for (uint i = 0; i < _tiles.size(); i++) {
			WinPoint pos;

			getPosition(&pos);

			const int x1 = (int)(int64)((double)pos.x + _tiles[i]._x + (double)offset->x);
			const int x2 = (int)(int64)((double)x1 + _tiles[i]._width);

			getPosition(&pos);

			const int y1 = (int)(int64)((double)pos.y + _tiles[i]._y + (double)offset->y);
			const int y2 = (int)(int64)((double)y1 + _tiles[i]._height);

			vrtLine(14474240, 1610571775, x1, y1, x2, y1);
			vrtLine(14474240, 1610571775, x2, y1, x2, y2);
			vrtLine(14474240, 1610571775, x2, y2, x1, y2);
			vrtLine(14474240, 1610571775, x1, y2, x1, y1);
		}
	} else if (_texture) {
		WinPoint pos;

		getPosition(&pos);

		const int x1 = offset->x + pos.x;
		const int y1 = offset->y + pos.y;
		const Dims size = _texture->getDimensions();
		const int x2 = offset->x + size.x + pos.x;
		const int y2 = offset->y + size.y + pos.y;

		vrtLine(14446180, 1610571775, x1, y1, x2, y1);
		vrtLine(14446180, 1610571775, x2, y1, x2, y2);
		vrtLine(14446180, 1610571775, x2, y2, x1, y2);
		vrtLine(14446180, 1610571775, x1, y2, x1, y1);
	}

	return 0;
}

// CAwDynamicDxPicture_vf9 (45EA20)
int CAwDynamicDxPicture::debugDraw(void *screen, WinPoint *offset) {
	return CVisibleObject::debugDraw(screen, offset);
}

Common::Point CAwPicture_getImageSize(CAwPicture *pic) {
	const Dims size = pic->_texture->getDimensions();

	return Common::Point(size.x, size.y);
}

void CAwPicture_setImagePos(CAwPicture *pic, int x, int y) {
	pic->_texture->_x = x;
	pic->_texture->_y = y;
}

bool CAwPicture_isPixelOpaque(CAwPicture *pic, int x, int y) {
	return pic->_texture->isPixelOpaqueAtPos(x, y);
}

// the end of CAwPickable_vf16 (45B2D0): the image (size / 2 + position) or the first D3D tile
bool CAwPicture_getCenter(CAwPicture *pic, const int *pos, int *center) {
	if (pic->_texture) {
		const Dims size = pic->_texture->getDimensions();

		center[0] = size.x / 2 + pos[0];
		center[1] = size.y / 2 + pos[1];

		return true;
	}

	if (pic->_tiles.empty())
		return false;

	const DxTile &tile = pic->_tiles[0];

	center[0] = (int)(int64)((double)pos[0] + tile._width * 0.5);
	center[1] = (int)(int64)((double)pos[1] + tile._height * 0.5);

	return true;
}

void CAwPicture_setFile(CAwPicture *pic, const Common::String &file) {
	pic->setFile(file);
}

CAwDynamicDxPicture *CAwDynamicDxPicture_ctorSized(int width, int height, uint32 color) {
	return new CAwDynamicDxPicture(width, height, color);
}

// the test of Logo_update (4500D0): the alpha has reached the target
bool CFader_isFinished(CFader *fader) {
	return fader->_curAlpha == fader->_targetAlpha;
}

// the width and height of the first phase of the animation (CAwAniPickable_vf16, 45B7E0)
void CDxAnimatedObject_getFrameSize(CDxAnimatedObject *dxAni, float *size) {
	const Common::Array<CDxPhase *> &phases = dxAni->_movement._phases;

	// guard: the original reads the first phase without a test
	if (phases.empty()) {
		size[0] = 0.0f;
		size[1] = 0.0f;

		return;
	}

	size[0] = phases[0]->_width;
	size[1] = phases[0]->_height;
}

} // End of namespace Lostpilots

} // End of namespace NGI
