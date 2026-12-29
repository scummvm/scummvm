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

#include "graphics/macgui/macwidget.h"

#include "director/director.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/castmember/bitmap.h"
#include "director/castmember/castmember.h"
#include "director/castmember/digitalvideo.h"
#include "director/castmember/movie.h"
#include "director/castmember/shape.h"
#include "director/castmember/text.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras-cast/textxtra.h"

namespace Director {

Sprite::Sprite(Frame *frame) {
	_frame = frame;
	_score = _frame ? _frame->getScore() : nullptr;
	_movie = _score ? _score->getMovie() : nullptr;

	_matte = nullptr;
	_puppet = false;
	_autoPuppet = kAPNone; // Based on Director in a Nutshell, page 15
	_cast = nullptr;
	reset();
}

void Sprite::reset() {
	_copyBackMask = static_cast<uint32>(kSCBNoMask);
	_scriptId = CastMemberID(0, 0);
	_colorcode = 0;
	_blendAmount = 0;
	_unk3 = 0;

	_enabled = false;
	_castId = CastMemberID(0, 0);
	_pattern = 0;

	_spriteType = kInactiveSprite;
	_isTypeOfCast = false;
	_lingoType = kInactiveSprite;
	_inkData = 0;
	_ink = kInkTypeCopy;
	_trails = false;

	if (_matte)
		delete _matte;
	_matte = nullptr;
	if (_cast) {
		_cast->decRefCount();
		_cast = nullptr;
	}

	_thickness = 0;
	_width = 0;
	_height = 0;
	_scoreWidth = 0;
	_scoreHeight = 0;
	_hasSetDims = false;
	_hasTextDims = false;
	_textMemberHeight = 0;
	_moveable = false;
	_hasOwnPosition = false;
	_isDragged = false;
	_editable = false;
	_immediate = false;

	// Before D4, the score has -128 for index 0, so an empty channel is not white
	_backColor = _foreColor = g_director->getVersion() < 400 ? g_director->transformColor(kEmptyColorD2) : g_director->_wm->_colorWhite;

	_volume = 0;
	_stretch = false;

	_spriteListIdx = 0; // D6+

	// D7+
	_flags = 0;
	_fgColorR = _fgColorG = _fgColorB = 0;
	_bgColorR = _bgColorG = _bgColorB = 0;
	_angleRot = 0;
	_angleSkew = 0;
	_hasQuad = false;
	memset(_quad, 0, sizeof(_quad));
}

Sprite& Sprite::operator=(const Sprite &sprite) {
	if (this == &sprite) {
		return *this;
	}

	_copyBackMask = sprite._copyBackMask;
	_frame = sprite._frame;
	_score = sprite._score;
	_movie = sprite._movie;

	_scriptId = sprite._scriptId;
	_colorcode = sprite._colorcode;
	_blendAmount = sprite._blendAmount;
	_unk3 = sprite._unk3;

	_enabled = sprite._enabled;
	_castId = sprite._castId;
	_pattern = sprite._pattern;

	_spriteType = sprite._spriteType;
	_isTypeOfCast = sprite._isTypeOfCast;
	_lingoType = sprite._lingoType;
	_inkData = sprite._inkData;
	_ink = sprite._ink;
	_trails = sprite._trails;

	if (sprite._cast)
		sprite._cast->incRefCount();
	if (_cast)
		_cast->decRefCount();
	_cast = sprite._cast;

	if (_matte)
		delete _matte;
	_matte = nullptr;

	_thickness = sprite._thickness;
	_startPoint = sprite._startPoint;
	_width = sprite._width;
	_setDims = sprite._setDims;
	_hasSetDims = sprite._hasSetDims;
	_textDims = sprite._textDims;
	_hasTextDims = sprite._hasTextDims;
	_textMemberHeight = sprite._textMemberHeight;
	_height = sprite._height;
	_scoreWidth = sprite._scoreWidth;
	_scoreHeight = sprite._scoreHeight;
	_moveable = sprite._moveable;
	_hasOwnPosition = sprite._hasOwnPosition;
	_isDragged = sprite._isDragged;
	_scorePoint = sprite._scorePoint;
	_editable = sprite._editable;
	_puppet = sprite._puppet;
	_autoPuppet = sprite._autoPuppet;
	_immediate = sprite._immediate;
	_backColor = sprite._backColor;
	_foreColor = sprite._foreColor;

	_volume = sprite._volume;
	_stretch = sprite._stretch;

	_spriteInfo = sprite._spriteInfo;
	_spriteListIdx = sprite._spriteListIdx;

	_flags = sprite._flags;
	_fgColorR = sprite._fgColorR;
	_fgColorG = sprite._fgColorG;
	_fgColorB = sprite._fgColorB;
	_bgColorR = sprite._bgColorR;
	_bgColorG = sprite._bgColorG;
	_bgColorB = sprite._bgColorB;
	_angleRot = sprite._angleRot;
	_angleSkew = sprite._angleSkew;
	_hasQuad = sprite._hasQuad;
	memcpy(_quad, sprite._quad, sizeof(_quad));

	_behaviors = sprite._behaviors;

	return *this;
}

bool Sprite::operator==(const Sprite &sprite) {
	return _spriteType == sprite._spriteType &&
		_castId == sprite._castId &&
		_startPoint == sprite._startPoint &&
		_width == sprite._width &&
		_height == sprite._height &&
		_ink == sprite._ink &&
		_foreColor == sprite._foreColor &&
		_backColor == sprite._backColor &&
		_blendAmount == sprite._blendAmount &&
		_ink == sprite._ink &&
		(_thickness | kTTweened) == (sprite._thickness | kTTweened);
}

Sprite::Sprite(const Sprite &sprite) {
	_matte = nullptr;
	_cast = nullptr;
	*this = sprite;
}

Sprite::~Sprite() {
	if (_cast) {
		_cast->decRefCount();
		_cast = nullptr;
	}

	if (_matte) {
		delete _matte;
		_matte = nullptr;
	}
}

bool Sprite::isQDShape() const {
	return _spriteType == kRectangleSprite ||
		_spriteType == kRoundedRectangleSprite ||
		_spriteType == kOvalSprite ||
		_spriteType == kLineTopBottomSprite ||
		_spriteType == kLineBottomTopSprite ||
		_spriteType == kOutlinedRectangleSprite ||
		_spriteType == kOutlinedRoundedRectangleSprite ||
		_spriteType == kOutlinedOvalSprite ||
		_spriteType == kThickLineSprite;
}

void Sprite::createQDMatte() {
	const uint32 white = g_director->_wm->_colorWhite;
	Graphics::ManagedSurface shape;
	shape.create(_width, _height, g_director->_pixelformat);
	shape.clear(white);

	// It has the corners of the outline and no pattern
	const Common::Rect area(_width, _height);
	const uint32 black = g_director->_wm->_colorBlack;
	Graphics::MacPlotData plotFill(&shape, nullptr, &g_director->getPatterns(), 1, 0, 0, {1, 1}, black);
	Graphics::Primitives &primitives = g_director->_wm->getDrawPrimitives();
	switch (_spriteType) {
	case kOutlinedRoundedRectangleSprite:
	case kRoundedRectangleSprite:
		primitives.drawRoundRect1(area, 12, black, true, &plotFill);
		break;
	case kOutlinedOvalSprite:
	case kOvalSprite:
		primitives.drawEllipse(0, 0, _width, _height, black, true, &plotFill);
		break;
	default:
		primitives.drawFilledRect1(area, black, &plotFill);
	}

	_matte = new Graphics::ManagedSurface(_width, _height, Graphics::PixelFormat::createFormatCLUT8());
	for (int y = 0; y < _height; y++) {
		for (int x = 0; x < _width; x++)
			_matte->setPixel(x, y, shape.getPixel(x, y) == white ? 0 : 0xff);
	}
}

Graphics::Surface *Sprite::getQDMatte() {
	if (!isQDShape() || _ink != kInkTypeMatte)
		return nullptr;
	if (!_matte)
		createQDMatte();
	return _matte->surfacePtr();
}

MacShape *Sprite::getShape() {
	if (!isQDShape() && (_cast && _cast->_type != kCastShape))
		return nullptr;

	MacShape *shape = new MacShape();

	shape->ink = _ink;
	shape->spriteType = _spriteType;
	shape->foreColor = _foreColor;
	shape->backColor = _backColor;

	if (hasTintInk()) {
		// Black on white, Channel::getPlotData() tints them on Windows
		shape->ink = kInkTypeMatte;
		shape->foreColor = g_director->getColorBlack();
		shape->backColor = g_director->getColorWhite();
	}

	shape->lineSize = _thickness & kTThickness;
	shape->pattern = getPattern();
	shape->tile = nullptr;
	shape->tileRect = nullptr;

	if (shape->pattern > 56 && shape->pattern <= 64) {
		shape->tile = g_director->getTile(shape->pattern - 57);
		shape->tileRect = &g_director->getTileRect(shape->pattern - 57);
	}

	// Without a pattern of this number the pen stays black
	if (shape->pattern > 64 && g_director->getPlatform() == Common::kPlatformMacintosh && g_director->getVersion() < 700)
		shape->pattern = 1;

	if (g_director->getVersion() >= 300 && shape->spriteType == kCastMemberSprite) {
		if (!_cast) {
			// Lingo can take the member away, nothing is drawn then
			delete shape;
			return nullptr;
		}

		ShapeCastMember *sc = (ShapeCastMember *)_cast;
		switch (sc->_shapeType) {
		case kShapeRectangle:
			shape->spriteType = sc->_fillType ? kRectangleSprite : kOutlinedRectangleSprite;
			break;
		case kShapeRoundRect:
			shape->spriteType = sc->_fillType ? kRoundedRectangleSprite : kOutlinedRoundedRectangleSprite;
			break;
		case kShapeOval:
			shape->spriteType = sc->_fillType ? kOvalSprite : kOutlinedOvalSprite;
			break;
		case kShapeLine:
			shape->spriteType = sc->_lineDirection == 6 ? kLineBottomTopSprite : kLineTopBottomSprite;
			break;
		default:
			break;
		}
	}

	// for outlined shapes, line thickness of 1 means invisible.
	shape->lineSize -= 1;

	return shape;
}

uint32 Sprite::getBackColor() {
	if (!_cast)
		return _backColor;

	switch (_cast->_type) {
	case kCastText:
	case kCastButton: {
		return _cast->getBackColor();
	}
	default:
		return _backColor;
	}
}

uint32 Sprite::getForeColor() {
	if (!_cast)
		return _foreColor;

	switch (_cast->_type) {
	case kCastText:
	case kCastButton: {
		return _cast->getForeColor();
	}
	default:
		return _foreColor;
	}
}

bool Sprite::getEditable() {
	if (!_cast)
		return _editable;

	return _editable || _cast->isEditable();
}

// Tab leaves such a field, and its text is marked when it gets the keys
bool Sprite::isAutoTab() const {
	return _editable || (_cast && _cast->_type == kCastText && static_cast<TextCastMember *>(_cast)->isAutoTab());
}

// Clicks and the pointer go through sprites without handlers for them
bool Sprite::hasMouseHandler(const ScriptContext *script, bool isRollover) {
	if (!script)
		return false;
	// Before Director 7 empty scripts keep the clicks away from the sprites below
	if (!isRollover && g_director->getVersion() < 700 && script->_eventHandlers.empty() && script->_functionHandlers.empty())
		return true;

	static const LEvent clicks[] = { kEventMouseDown, kEventMouseUp, kEventRightMouseDown, kEventRightMouseUp };
	static const LEvent rollovers[] = { kEventMouseEnter, kEventMouseLeave, kEventMouseWithin };
	for (int i = 0; i < (isRollover ? ARRAYSIZE(rollovers) : ARRAYSIZE(clicks)); i++)
		if (script->_eventHandlers.contains(isRollover ? rollovers[i] : clicks[i]))
			return true;
	return false;
}

bool Sprite::respondsToRollover() {
	if (_cast && _cast->_type == kCastMovie && ((MovieCastMember *)_cast)->_enableScripts)
		return true;
	return hasMouseHandler(_movie->getScriptContext(kCastScript, _castId), true);
}

bool Sprite::respondsToMouse() {
	if (_moveable)
		return true;

	if (isButton())
		return true;

	// A movie cast member is interactive only when its scripts are enabled:
	// its embedded movie may then have mouse handlers to route clicks into.
	if (_cast && _cast->_type == kCastMovie && (((MovieCastMember *)_cast)->_enableScripts || g_director->getVersion() < 600))
		return ((MovieCastMember *)_cast)->_enableScripts;

	const TextXtraCastMember *text = dynamic_cast<TextXtraCastMember *>(_cast);
	if (text && (!text->_links.empty() || getEditable() || text->hasScrollBar()))
		return true;

	if (g_director->getVersion() >= 600)
		return hasMouseHandler(_movie->getScriptContext(kCastScript, _castId), false);

	ScriptContext *spriteScript = _movie->getScriptContext(kScoreScript, _scriptId);
	if (spriteScript && (spriteScript->_eventHandlers.contains(kEventGeneric)
					|| spriteScript->_eventHandlers.contains(kEventMouseDown)
					|| spriteScript->_eventHandlers.contains(kEventMouseUp)))
		return true;

	ScriptContext *castScript = _movie->getScriptContext(kCastScript, _castId);
	if (castScript && (castScript->_eventHandlers.contains(kEventMouseDown)
					|| castScript->_eventHandlers.contains(kEventMouseUp)))
		return true;

	return false;
}

bool Sprite::isActive() {
	if (_moveable)
		return true;

	if (isButton())
		return true;

	return (_movie->getScriptContext(kScoreScript, _scriptId) != nullptr)
		|| (_movie->getScriptContext(kCastScript, _castId) != nullptr);
}

bool Sprite::isButton() {
	if (!_cast)
		return false;
	return _cast->_type == kCastButton || (_cast->_type == kCastText && isButtonSprite(_spriteType) && g_director->getVersion() >= 100);
}

bool Sprite::shouldHilite() {
	if (!isActive())
		return false;

	if (_movie->getInvertStyleVW() == 2)
		return false;

	if (_moveable)
		return false;

	if (_puppet)
		return false;

	if (_cast) {
		// Restrict to bitmap cast members.
		// Buttons also hilite on click, but they have their own check.
		if (_cast->_type != kCastBitmap)
			return false;

		if (g_director->getVersion() >= 300) {
			// The Auto Hilite flag was introduced in D3.

			CastMemberInfo *castInfo = _cast->getInfo();
			if (castInfo)
				return castInfo->autoHilite;

			// If there's no cast info, fall back to the old matte check.
			// In D4 or above, there should always be a cast info,
			// but in D3, it is not present unless you set a cast member's
			// name, script, etc.
		}
	} else {
		// QuickDraw shapes may also hilite on click, but lines only in VideoWorks.
		if (!isQDShape())
			return false;
		if (g_director->getVersion() >= 100 && (_spriteType == kLineTopBottomSprite || _spriteType == kLineBottomTopSprite || _spriteType == kThickLineSprite))
			return false;
	}

	return _ink == kInkTypeMatte;
}

uint16 Sprite::getPattern() {
	if (!_cast) {
		if (isQDShape())
			return _pattern;
	} else if (_cast->_type == kCastShape) {
		return ((ShapeCastMember *)_cast)->_pattern;
	}

	return 0;
}

void Sprite::setType(SpriteType type) {
	const CastMemberID id = getMemberOrPattern();
	_spriteType = type;

	if (isQDShape()) {
		_pattern = id.member;
		_castId = CastMemberID(0, 0);
	} else {
		_pattern = 0;
		_castId = id;
	}
}

CastMemberID Sprite::getMemberOrPattern() const {
	if (!isQDShape())
		return _castId;
	return _pattern ? CastMemberID(_pattern, DEFAULT_CAST_LIB) : CastMemberID(0, 0);
}

void Sprite::setAutoPuppet(AutoPuppetProperty property, bool value) {
	// Skip this if we're not in D6 or above (auto-puppet is introduced in D6)
	if (_puppet || g_director->getVersion() < 600)
		return;

	if (value)
		_autoPuppet |= (1 << property);
	else
		_autoPuppet &= ~(1 << property);
}

bool Sprite::getAutoPuppet(AutoPuppetProperty property) {
	return (_autoPuppet & (1 << property)) != 0;
}

// Switching the stretch off does not forget the size that was set before
void Sprite::restoreSetDims() {
	if (!_hasSetDims)
		return;

	_width = _setDims.width();
	_height = _setDims.height();
	_hasSetDims = false;
}

void Sprite::setWidth(int w) {
	restoreSetDims();
	_width = MAX<int>(w, 0);
	_stretch = true;

	// Based on Director in a Nutshell, page 15
	setAutoPuppet(kAPWidth, true);
	setAutoPuppet(kAPStretch, true);
}

void Sprite::setHeight(int h) {
	restoreSetDims();
	_height = MAX<int>(h, 0);
	_stretch = true;

	// Based on Director in a Nutshell, page 15
	setAutoPuppet(kAPHeight, true);
	setAutoPuppet(kAPStretch, true);
}

bool Sprite::placeMask(Common::Rect &bbox, Common::Rect &picture, Common::Rect &mask) const {
	const int version = g_director->getVersion();
	if (_ink != kInkTypeMask || !_cast || _cast->_type != kCastBitmap ||
			g_director->getPlatform() != Common::kPlatformMacintosh || version < 100 || version >= 500)
		return false;

	Movie *movie = _movie ? _movie : g_director->getCurrentMovie();
	CastMember *member = movie ? movie->getCastMember(CastMemberID(_castId.member + 1, _castId.castLib)) : nullptr;
	if (!member || member->_type != kCastBitmap || ((BitmapCastMember *)member)->_bitsPerPixel != 1)
		return false;

	// The registration points lie on each other
	picture = _cast->getBbox();
	mask = member->getBbox();
	if (picture.isEmpty() || mask.isEmpty())
		return false;

	bbox = picture;
	bbox.extend(mask);

	const Common::Point origin(bbox.left, bbox.top);
	picture.translate(-origin.x, -origin.y);
	mask.translate(-origin.x, -origin.y);

	if (_stretch) {
		const int w = bbox.width(), h = bbox.height();
		for (Common::Rect *r : { &picture, &mask }) {
			r->left = (r->left * _width + w / 2) / w;
			r->right = (r->right * _width + w / 2) / w;
			r->top = (r->top * _height + h / 2) / h;
			r->bottom = (r->bottom * _height + h / 2) / h;
		}

		bbox = _cast->getBbox(_width, _height);
	}

	return true;
}

Common::Rect Sprite::getBbox(bool unstretched) {
	if (_cast && _hasTextDims && (_cast->_type == kCastText || _cast->_type == kCastButton)) {
		Common::Rect dims(_textDims);
		dims.translate(_startPoint.x, _startPoint.y);
		return dims;
	}

	if (isDistorted()) {
		double quad[8];
		getQuad(quad);
		return getQuadBounds(quad);
	}
	return getUndistortedBbox();
}

Common::Rect Sprite::getUndistortedBbox() const {
	Common::Rect result(_width, _height);

	// Since D7 the size in the score counts only with the stretch, and there is no member to take it from
	if (g_director->getVersion() >= 700 && !_stretch && isQDShape())
		result = Common::Rect();

	// If this is a cast member, use the cast member's getBbox function
	// so we start with a rect containing the correct registration offset.
	if (_cast)
		result = _cast->getBbox(_width, _height);

	Common::Rect picture, mask;
	placeMask(result, picture, mask);

	// The origin of the rect should be at the registration offset,
	// e.g. for bitmap sprites this defaults to the centre.
	// Now we move the rect to the correct spot.
	Common::Point startPos = _startPoint;
	result.translate(startPos.x, startPos.y);
	return result;

}

// Flips are half turns, so they are around the registration point too
void Sprite::getAngles(int &rotation, int &skew) const {
	rotation = _angleRot + (_thickness & kTFlipH ? 18000 : 0);
	skew = _angleSkew + (_thickness & kTFlipH ? 18000 : 0) + (_thickness & kTFlipV ? 18000 : 0);
}

bool Sprite::isDistorted() const {
	if (g_director->getVersion() < 700 || !_cast || (_cast->_type != kCastBitmap && !_cast->canBeTurned()))
		return false;

	int rotation, skew;
	getAngles(rotation, skew);
	return _hasQuad || rotation % 36000 || skew % 36000;
}

static void turnRect(const Common::Rect &rect, const Common::Point &center, int rotation, int skew, double *quad) {
	// Half a turn is a bit less than pi in Director, which decides how the bounds are rounded
	const double scale = 5729.577951308233;
	const double turn = rotation / scale, turnY = turn + skew / scale;
	for (int i = 0; i < 4; i++) {
		const int x = (i == 1 || i == 2 ? rect.right : rect.left) - center.x, y = (i >= 2 ? rect.bottom : rect.top) - center.y;
		quad[i * 2] = x * cos(turn) - y * sin(turnY) + center.x;
		quad[i * 2 + 1] = x * sin(turn) + y * cos(turnY) + center.y;
	}
}

void Sprite::getQuad(double *quad) const {
	if (_hasQuad) {
		memcpy(quad, _quad, sizeof(_quad));
		return;
	}

	turnRect(getUndistortedBbox(), _startPoint, quad);
}

void Sprite::turnRect(const Common::Rect &rect, const Common::Point &center, double *quad) const {
	int rotation = 0, skew = 0;
	if (isDistorted())
		getAngles(rotation, skew);
	Director::turnRect(rect, center, rotation, skew, quad);
}

void Sprite::setQuad(const double *quad) {
	memcpy(_quad, quad, sizeof(_quad));
	_hasQuad = true;
}

Common::Rect Sprite::getQuadBounds(const double *quad) {
	double left = quad[0], top = quad[1], right = left, bottom = top;
	for (int i = 2; i < 8; i += 2) {
		left = MIN(left, quad[i]);
		right = MAX(right, quad[i]);
		top = MIN(top, quad[i + 1]);
		bottom = MAX(bottom, quad[i + 1]);
	}

	return Common::Rect((int16)CLIP(floor(left), -32000.0, 32000.0), (int16)CLIP(floor(top), -32000.0, 32000.0),
		(int16)CLIP(ceil(right), -32000.0, 32000.0), (int16)CLIP(ceil(bottom), -32000.0, 32000.0));
}

static double getAngle(double x, double y, double &length) {
	length = sqrt(x * x + y * y);
	return atan2(y, x) * 180 / M_PI;
}

// The angle with the full turns of the old one
static int keepTurns(double angle, int oldAngle) {
	const double turns = (oldAngle / 100.0 - angle) / 360;
	return (int)((angle + (int)(turns + (turns < 0 ? -0.5 : 0.5)) * 360) * 100);
}

// The box around a turned sprite was set. Its corners keep their places in the box, so
// the angles change as well.
void Sprite::scaleToBbox(const Common::Rect &rect) {
	const Common::Point offset = _cast->getRegistrationOffset();
	const Common::Rect &picture = _cast->getInitialRect();
	const int w = MAX<int>(picture.width(), 1), h = MAX<int>(picture.height(), 1);
	const int x = _thickness & kTFlipH ? picture.width() - offset.x : offset.x, y = _thickness & kTFlipV ? picture.height() - offset.y : offset.y;
	Common::Rect box(_width, _height);
	box.translate(_startPoint.x - x * _width / w, _startPoint.y - y * _height / h);

	double quad[8];
	Director::turnRect(box, _startPoint, _angleRot, _angleSkew, quad);
	box = getQuadBounds(quad);
	const int boxW = MAX<int>(box.width(), 1), boxH = MAX<int>(box.height(), 1);
	const double scaleX = (double)rect.width() / boxW, scaleY = (double)rect.height() / boxH;

	double newWidth, newHeight;
	const double rotation = getAngle((quad[4] - quad[6]) * scaleX, (quad[5] - quad[7]) * scaleY, newWidth);
	const double side = getAngle((quad[0] - quad[6]) * scaleX, (quad[1] - quad[7]) * scaleY, newHeight);
	_angleSkew = keepTurns(90 - (rotation - side), _angleSkew);

	_angleRot = keepTurns(rotation, _angleRot);
	_width = (int)(newWidth + 0.5);
	_height = (int)(newHeight + 0.5);
	_startPoint.x = rect.left + (int)floor((_startPoint.x - box.left) * scaleX + 0.5);
	_startPoint.y = rect.top + (int)floor((_startPoint.y - box.top) * scaleY + 0.5);
}

void Sprite::setBbox(int l, int t, int r, int b) {
	// Based on Director in a Nutshell, page 15
	setAutoPuppet(kAPLoc, true);
	setAutoPuppet(kAPWidth, true);
	setAutoPuppet(kAPHeight, true);
	setAutoPuppet(kAPStretch, true);

	_hasSetDims = false;
	_stretch = true;
	if (_width && _height && isDistorted() && (_angleRot || _angleSkew || _thickness & kTFlip)) {
		scaleToBbox(Common::Rect(l, t, MAX(l, r), MAX(t, b)));
		return;
	}

	_width = r - l;
	_height = b - t;

	Common::Rect source(_width, _height);
	if (_cast) {
		source = _cast->getBbox(_width, _height);
	}
	_startPoint.x = (int16)(l - source.left);
	_startPoint.y = (int16)(t - source.top);

	if (_width <= 0 || _height <= 0)
		_width = _height = 0;
}

Common::Point Sprite::getPosition() {
	return _startPoint;
}

void Sprite::setPosition(int x, int y) {
	for (int i = 0; _hasQuad && i < 8; i += 2) {
		_quad[i] += x - _startPoint.x;
		_quad[i + 1] += y - _startPoint.y;
	}
	_startPoint = Common::Point(x, y);

	// Based on Director in a Nutshell, page 15
	setAutoPuppet(kAPLoc, true);
}

bool Sprite::checkSpriteType() {
	// check whether the sprite type match the cast type
	// if it doesn't match, then we treat it as transparent
	// this happens in warlock-mac data/stambul/c up
	const bool isPicture = _cast->_sourceType == kCastPicture && g_director->getVersion() < 500;
	if (_spriteType == kBitmapSprite && (isPicture || !(_cast->_type == kCastBitmap || _cast->_type == kCastFilmLoop))) {
		if (debugChannelSet(4, kDebugImages))
			warning("Sprite::checkSpriteType: Didn't render sprite due to the sprite type mismatch with cast type");
		return false;
	}

	// Types of the score in D4
	if (!_isTypeOfCast && g_director->getVersion() >= 400 && (_spriteType == kTextSprite || isButtonSprite(_spriteType)))
		return _cast->_type == kCastText || _cast->_type == kCastButton;

	return true;
}

void Sprite::setScoreWidth(int16 width) {
	_scoreWidth = width;
	const bool isRemoved = _scoreWidth <= 0 || _scoreHeight <= 0;
	_width = isRemoved ? 0 : _scoreWidth;
	_height = isRemoved ? 0 : _scoreHeight;
}

void Sprite::setScoreHeight(int16 height) {
	_scoreHeight = height;
	setScoreWidth(_scoreWidth);
}

void Sprite::setTypeOfCast() {
	_isTypeOfCast = true;

	// Set the sprite type to be more specific ONLY for bitmap or text.
	// Others just use the generic kCastMemberSprite in D4.
	switch (_cast->_type) {
	case kCastBitmap:
		if (_cast->_sourceType != kCastPicture)
			_spriteType = kBitmapSprite;
		break;
	case kCastText:
		_spriteType = kTextSprite;
		break;
	case kCastButton:
		{
			TextCastMember *text = (TextCastMember *)_cast;
			switch (text->_buttonType) {
			case kTypeButton:
				_spriteType = kButtonSprite;
				break;
			case kTypeCheckBox:
				_spriteType = kCheckboxSprite;
				break;
			case kTypeRadio:
				_spriteType = kRadioButtonSprite;
				break;
			default:
				break;
			}
			break;
		}
	default:
		break;
	}
}

void Sprite::setCast(CastMemberID memberID, bool replaceDims) {
	/**
	 * There are two things we need to take into account here:
	 *   1. The cast member's type
	 *   2. The sprite's type
	 * If the two types do not align, the sprite should not render.
	 *
	 * Before D4, you needed to manually set a sprite's type along
	 * with its castNum.
	 *
	 * Starting in D4, setting a sprite's castNum also set its type
	 * to an appropriate default. In D4 itself not if the type is 0,
	 * so a puppet in an empty channel stays invisible.
	 */

	// D4 still draws by the type in the score, D5 does not
	const bool keepsType = g_director->getVersion() < 500 && memberID == _castId && !_isTypeOfCast &&
		(_spriteType == kBitmapSprite || _spriteType == kTextSprite || isButtonSprite(_spriteType));
	const bool isOff = g_director->getVersion() < 500 && _spriteType == kInactiveSprite;

	// Since D5 only an existing member changes the type
	const bool isNew = memberID != _castId;
	if (g_director->getVersion() >= 500 && _isTypeOfCast) {
		_spriteType = _lingoType;
		_isTypeOfCast = false;
	}

	_castId = memberID;
	if (_cast) {
		_cast->decRefCount();
	}

	_cast = _movie->getCastMember(_castId);

	//As QDShapes don't have an associated cast, we must not change their _SpriteType.
	if (_cast)
		_lingoType = isNew ? kCastMemberSprite : _spriteType;
	if (g_director->getVersion() >= 400 && !isQDShape() && _castId.member && !keepsType && !isOff && (_cast || g_director->getVersion() < 500))
		_spriteType = kCastMemberSprite;

	if (_cast) {
		_cast->incRefCount();
		if (g_director->getVersion() >= 400 && !keepsType && !isOff)
			setTypeOfCast();

		if (replaceDims) {
			Common::Rect dims = _cast->getInitialRect();
			switch (_cast->_type) {
			case kCastShape:
			case kCastText:
				break;
			case kCastDigitalVideo:
				((DigitalVideoCastMember *)_cast)->getSpriteSize(_width, _height);
				break;
			case kCastBitmap:
			default:
				_width = dims.width();
				_height = dims.height();
				break;
			}
		}

	} else {
		if (_castId.member != 0 && debugChannelSet(4, kDebugImages))
			warning("Sprite::setCast(): %s is null", memberID.asString().c_str());
	}
}


Common::String Sprite::formatInfo() {
	return Common::String::format("castId: %s, [inkData: 0x%02x [ink: %s, trails: %d, stretch: %d, line: %d], %dx%d@%d,%d type: %d (%s) fg: %08x bg: %08x], script: %s, colorcode: 0x%x, blendAmount: 0x%x, unk3: 0x%x, puppet: %d, moveable: %d",
		_castId.asString().c_str(), _inkData,
		inkType2str(_ink), _trails, _stretch, _thickness,
		_width, _height, _startPoint.x, _startPoint.y,
		_spriteType, spriteType2str(_spriteType), _foreColor, _backColor,
		_scriptId.asString().c_str(), _colorcode, _blendAmount, _unk3,
		_puppet, _moveable);
}

void Sprite::setPuppet(bool puppet) {
	_puppet = puppet;

	// Before D4, it becomes black on white, except for the colors set before
	if (puppet && g_director->getVersion() < 400) {
		const uint32 empty = g_director->transformColor(kEmptyColorD2);
		if (_foreColor == empty)
			_foreColor = g_director->transformColor(255);
		if (_backColor == empty)
			_backColor = g_director->transformColor(0);
	}
}

void Sprite::updateForeColor() {
	_foreColor = _colorcode & kForeColorIsRGB ? g_director->_wm->findBestColor(_fgColorR, _fgColorG, _fgColorB) : g_director->transformColor(_fgColorR);
}

void Sprite::updateBackColor() {
	_backColor = _colorcode & kBackColorIsRGB ? g_director->_wm->findBestColor(_bgColorR, _bgColorG, _bgColorB) : g_director->transformColor(_bgColorR);
}

int Sprite::getColorIndex(bool isBack) const {
	const uint32 color = isBack ? _backColor : _foreColor;
	const byte index = isBack ? _bgColorR : _fgColorR;
	if (_colorcode & (isBack ? kBackColorIsRGB : kForeColorIsRGB) && g_director->getVersion() >= 700)
		return isBack ? g_director->findColorIndex(_bgColorR, _bgColorG, _bgColorB) : g_director->findColorIndex(_fgColorR, _fgColorG, _fgColorB);

	// Several indexes may have the same color
	if (g_director->transformColor(index) == color)
		return index;

	return g_director->getColorIndex(color);
}

Datum Sprite::getColor(bool isBack) const {
	if (isBack)
		return Datum(_colorcode & kBackColorIsRGB ? new ColorObject(_bgColorR, _bgColorG, _bgColorB) : new ColorObject(_bgColorR));
	return Datum(_colorcode & kForeColorIsRGB ? new ColorObject(_fgColorR, _fgColorG, _fgColorB) : new ColorObject(_fgColorR));
}

void Sprite::setColor(bool isBack, const ColorObject &color) {
	byte r = color.getPaletteIndex(), g = 0, b = 0;
	const bool isRGB = color.getPaletteIndex() < 0;
	if (isRGB)
		color.getRGB(r, g, b);

	const byte flag = isBack ? kBackColorIsRGB : kForeColorIsRGB;
	_colorcode = isRGB ? _colorcode | flag : _colorcode & ~flag;

	if (isBack) {
		_bgColorR = r;
		_bgColorG = g;
		_bgColorB = b;
		updateBackColor();
	} else {
		_fgColorR = r;
		_fgColorG = g;
		_fgColorB = b;
		updateForeColor();
	}
}

// Whether the position of a moveable sprite takes precedence over the score
bool Sprite::keepsPosition(const Sprite *nextSprite) {
	// Also while the channel is empty
	if (g_director->getVersion() >= 700)
		return _hasOwnPosition && (nextSprite->_spriteType == kInactiveSprite || (getAutoPuppet(kAPMoveable) ? _moveable : nextSprite->_moveable));
	if (!_moveable || !(nextSprite->_moveable || getAutoPuppet(kAPMoveable)))
		return false;

	// VideoWorks looks at the score only when the sprite becomes moveable
	if (g_director->getVersion() < 100)
		return true;

	// Up to D6.5 only dragged sprites keep it, until the score has another position
	return _isDragged && nextSprite->_startPoint == _scorePoint;
}

// Called for each frame which is played. An empty channel changes nothing, a sprite without a member does
void Sprite::updateOwnPosition() {
	if (_spriteType != kInactiveSprite)
		_hasOwnPosition = _moveable && (_castId.member || isQDShape());
}

// The span and its behaviors belong to the score, also for puppets
void Sprite::replaceSpan(Sprite *nextSprite) {
	// The quad set by Lingo ends with the sprite
	if (nextSprite->_spriteListIdx != _spriteListIdx && (nextSprite->_copyBackMask & kSCBSpriteListIdx))
		_hasQuad = false;
	_behaviors = nextSprite->_behaviors;
	_spriteInfo = nextSprite->_spriteInfo;
	if (nextSprite->_copyBackMask & kSCBSpriteListIdx)
		_spriteListIdx = nextSprite->_spriteListIdx;
}

void Sprite::replaceFrom(Sprite *nextSprite) {
	if (!nextSprite)
		return;

	if (nextSprite->_copyBackMask & kSCBScriptId)
		_scriptId = nextSprite->_scriptId;
	replaceSpan(nextSprite);

	if (_puppet) {
		// Whole sprite is in puppet mode.
		// The only thing we want to copy over is the script ID.
		return;
	}

	bool immediate = _immediate;

	// Copy over all the sprite fields from one to another.
	// For D6+, exclude individual fields with autopuppet switched on
	if (nextSprite->_copyBackMask & kSCBSpriteType) {
		_spriteType = nextSprite->_spriteType;
		_isTypeOfCast = nextSprite->_isTypeOfCast;
		_lingoType = nextSprite->_lingoType;

		// The score only says whether there is a sprite, the member can be another one than there
		if (getAutoPuppet(kAPCast) && _spriteType != kInactiveSprite && _cast) {
			_spriteType = _lingoType = kCastMemberSprite;
			setTypeOfCast();
		}
	}

	if (nextSprite->_copyBackMask & kSCBEnabled)
		_enabled = nextSprite->_enabled;

	if (!getAutoPuppet(kAPInk) && (nextSprite->_copyBackMask & kSCBInk)) {
		_inkData = nextSprite->_inkData;
		_ink = nextSprite->_ink;
	}

	if (!getAutoPuppet(kAPTrails) && (nextSprite->_copyBackMask & kSCBInk))
		_trails = nextSprite->_trails;
	if (!getAutoPuppet(kAPStretch) && (nextSprite->_copyBackMask & kSCBInk))
		_stretch = nextSprite->_stretch;
	if (!getAutoPuppet(kAPForeColor) && (nextSprite->_copyBackMask & kSCBForeColor)) {
		_foreColor = nextSprite->_foreColor;
		_fgColorR = nextSprite->_fgColorR;
		_fgColorB = nextSprite->_fgColorB;
		_fgColorG = nextSprite->_fgColorG;
		_colorcode = (_colorcode & ~kForeColorIsRGB) | (nextSprite->_colorcode & kForeColorIsRGB);
	}
	if (!getAutoPuppet(kAPBackColor) && (nextSprite->_copyBackMask & kSCBBackColor)) {
		_backColor = nextSprite->_backColor;
		_bgColorR = nextSprite->_bgColorR;
		_bgColorB = nextSprite->_bgColorB;
		_bgColorG = nextSprite->_bgColorG;
		_colorcode = (_colorcode & ~kBackColorIsRGB) | (nextSprite->_colorcode & kBackColorIsRGB);
	}
	if (!getAutoPuppet(kAPCast)) {
		if (nextSprite->_copyBackMask & kSCBCastId) {
			_castId = nextSprite->_castId;
			if (_cast)
				_cast->decRefCount();
			_cast = nextSprite->_cast;
			if (_cast)
				_cast->incRefCount();
		}
	}

	// shortcut: locH and locV set by Lingo belong together here, the original keeps them apart
	if (!getAutoPuppet(kAPLoc) && !keepsPosition(nextSprite) && (nextSprite->_copyBackMask & kSCBStartPoint)) {
		_startPoint = _scorePoint = nextSprite->_startPoint;
		_isDragged = false;
	}

	// Without the stretch, a member set by Lingo has its own size
	const bool hasOwnSize = getAutoPuppet(kAPCast) && !_stretch && _cast && _cast->_type != kCastShape && _cast->_type != kCastText;

	// height and width seem to be copied back if the cast ID changes (e.g. intro of sabotenman)
	if (!getAutoPuppet(kAPHeight) && !hasOwnSize && ((nextSprite->_copyBackMask & kSCBCastId) || (nextSprite->_copyBackMask & kSCBHeight))) {
		_height = nextSprite->_height;
		_hasSetDims = false;
	}

	if (!getAutoPuppet(kAPWidth) && !hasOwnSize && ((nextSprite->_copyBackMask & kSCBCastId) || (nextSprite->_copyBackMask & kSCBWidth))) {
		_width = nextSprite->_width;
		_hasSetDims = false;
	}
	if (!getAutoPuppet(kAPMoveable) && (nextSprite->_copyBackMask & kSCBMoveable)) {
		// These belong to the colors, which may be puppets
		const byte colorFlags = kForeColorIsRGB | kBackColorIsRGB;
		_colorcode = (nextSprite->_colorcode & ~colorFlags) | (_colorcode & colorFlags);
		_moveable = nextSprite->_moveable;
	}

	if (!getAutoPuppet(kAPBlend) && (nextSprite->_copyBackMask & kSCBBlendAmount))
		_blendAmount = nextSprite->_blendAmount;
	if (!getAutoPuppet(kAPThickness) && (nextSprite->_copyBackMask & kSCBThickness))
		_thickness = nextSprite->_thickness;
	if (!getAutoPuppet(kAPRotation) && (nextSprite->_copyBackMask & kSCBAngle))
		_angleRot = nextSprite->_angleRot;
	if (!getAutoPuppet(kAPSkew) && (nextSprite->_copyBackMask & kSCBAngle))
		_angleSkew = nextSprite->_angleSkew;
	if (!getAutoPuppet(kAPPattern) && !getAutoPuppet(kAPCast) && (nextSprite->_copyBackMask & kSCBPattern))
		_pattern = nextSprite->_pattern;

	// Persist the immediate flag
	_immediate = immediate;

	if (!getAutoPuppet(kAPEditable))
		_editable = nextSprite->_editable;
}


} // End of namespace Director
