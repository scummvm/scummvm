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

#ifndef DIRECTOR_SPRITE_H
#define DIRECTOR_SPRITE_H

#include "director/spriteinfo.h"

namespace Director {

class Frame;
class BitmapCastMember;
class ColorObject;
class ShapeCastMember;
class TextCastMember;

/* Director in a Nutshell, page 15:
The following properties of a sprite are auto-puppeted whenever the property is
set: backColor, blend, editable, foreColor, beight, ink, loc, locH, locV, member,
moveable, rect, and width Auto-puppeting of individual properties has no effect
on the puppet of sprite property. */
enum AutoPuppetProperty {
	kAPNone = 0,
	kAPCast,
	kAPBackColor,
	kAPBbox,
	kAPBlend,
	kAPEditable,
	kAPForeColor,
	kAPHeight,
	kAPInk,
	kAPLoc,
	kAPLocH,
	kAPLocV,
	kAPMember,
	kAPMoveable,
	kAPRect,
	kAPWidth,
	kAPThickness,
	kAPRotation,
	kAPSkew,
	kAPPattern,
	kAPStretch,
	kAPTrails,
};

enum ThicknessFlags {
	kTThickness = 0x0F,
	kTHasBlend  = 0x10,
	kTFlipH     = 0x20,
	kTFlipV     = 0x40,
	kTFlip      = (kTFlipH | kTFlipV),
	kTTweened   = 0x80,
};

// Director treats changes of sprites between score frames as deltas.
// Only the delta is applied to what's on the screen.
// If a sprite has the puppet flag, or a field has been autopuppeted,
// then that will block the sprite/fields from being updated by the score.
// In addition, the program can turn off the puppet flag at any time, which
// will revert the sprite to whatever was in the score.

// In order to keep a single frame read and copying pass, when reading the frame
// data we keep track of what fields have changed, so that the frame can be
// stored as a full copy but applied as a delta.

enum {
	kEmptyColorD2 = 128 // Color index of a zero in the score of D2 and D3
};

// In _colorcode, D7+
enum {
	kForeColorIsRGB = 0x10,
	kBackColorIsRGB = 0x20
};

enum SpriteCopyBackMask {
	kSCBNoMask = -1,
	kSCBScriptId = 0x00001,
	kSCBSpriteType = 0x00002,
	kSCBEnabled = 0x00004,
	kSCBForeColor = 0x00008,
	kSCBBackColor = 0x00010,
	kSCBThickness = 0x00020,
	kSCBInk = 0x00040,
	kSCBPattern = 0x00080,
	kSCBCastId = 0x00100,
	kSCBStartPoint = 0x00200,
	kSCBHeight = 0x00400,
	kSCBWidth = 0x00800,
	kSCBMoveable = 0x01000,
	kSCBBlendAmount = 0x02000,
	kSCBSpriteListIdx = 0x04000,
	kSCBFlags = 0x08000,
	kSCBAngle = 0x10000,
};

class Sprite {
public:
	Sprite(Frame *frame = nullptr);
	Sprite(const Sprite &sprite);
	Sprite& operator=(const Sprite &sprite);
	bool operator==(const Sprite &sprite);
	~Sprite();

	Frame *getFrame() const { return _frame; }
	Score *getScore() const { return _score; }

	void reset();

	bool getEditable();
	bool isAutoTab() const;

	bool respondsToMouse();
	bool respondsToRollover();	// D6+
	static bool hasMouseHandler(const ScriptContext *script, bool isRollover);	// D6+
	bool isActive();
	bool shouldHilite();
	bool isButton();	// Also text members which are buttons by the type of the sprite, not for VideoWorks
	bool checkSpriteType();

	uint16 getPattern();
	// The original has one field for the member and the pattern of a shape without a member
	void setType(SpriteType type);
	CastMemberID getMemberOrPattern() const;

	void setCast(CastMemberID memberID, bool replaceDims = true);
	void setTypeOfCast();

	void setPuppet(bool puppet);

	// D7+, colors are palette indexes or RGB
	void updateForeColor();
	void updateBackColor();
	int getColorIndex(bool isBack) const;
	Datum getColor(bool isBack) const;
	void setColor(bool isBack, const ColorObject &color);
	bool isQDShape() const;
	Graphics::Surface *getQDMatte();
	void createQDMatte();
	MacShape *getShape();
	uint32 getForeColor();
	bool hasTintInk() const { return _ink == kInkTypeLighten || _ink == kInkTypeDarken; }
	uint32 getBackColor();
	void setAutoPuppet(AutoPuppetProperty property, bool value);
	bool getAutoPuppet(AutoPuppetProperty property);
	void replaceSpan(Sprite *nextSprite);
	bool keepsPosition(const Sprite *nextSprite);
	void updateOwnPosition();

	inline int getWidth() { return _width; }
	void setWidth(int w);
	inline int getHeight() { return _height; }
	void setScoreWidth(int16 width);
	void setScoreHeight(int16 height);
	void setHeight(int h);
	void restoreSetDims();

	Common::Rect getBbox(bool unstretched);
	// Ink Mask on the Mac before Director 5: the sprite covers the picture and its mask.
	// The places of both are relative to bbox. Returns false if nothing is to be placed.
	bool placeMask(Common::Rect &bbox, Common::Rect &picture, Common::Rect &mask) const;

	// The corners of bitmaps are moved by the rotation, the skew, flips and Lingo.
	// They are in the order left top, right top, right bottom, left bottom.
	bool isDistorted() const;
	void getQuad(double *quad) const;
	void getAngles(int &rotation, int &skew) const;	// In 1/100 degrees, with the flips
	void setQuad(const double *quad);
	// The corners of a rectangle turned like this sprite
	void turnRect(const Common::Rect &rect, const Common::Point &center, double *quad) const;
	Common::Rect getUndistortedBbox() const;
	static Common::Rect getQuadBounds(const double *quad);
	void setBbox(int l, int t, int r, int b);

	Common::Point getPosition();
	void setPosition(int x, int y);

	Common::String formatInfo();

	void replaceFrom(Sprite *nextSprite);

	Frame *_frame;
	Score *_score;
	Movie *_movie;

	Graphics::ManagedSurface *_matte; // The area of a QuickDraw shape, 0xff inside

	uint32 _copyBackMask;

	CastMemberID _scriptId;
	byte _colorcode; // x40 editable, 0x80 moveable
	byte _blendAmount;
	uint32 _unk3;

	bool _enabled;
	SpriteType _spriteType;
	bool _isTypeOfCast;	// The type comes from the member, not from the score
	SpriteType _lingoType;	// In this case, the type for Lingo since D5: that of the score, or 16 after a change
	byte _inkData;
	InkType _ink;
	bool _trails;

	CastMemberID _castId;
	uint16 _pattern;
	CastMember *_cast;

	byte _thickness;

	// These fields are used for tracking the position, width and height of the sprite,
	// as received from the score frame data.
	// Don't change these; instead adjust the equivalent properties in Channel.
	Common::Point _startPoint;
	int16 _width;
	int16 _height;
	int16 _scoreWidth;	// As read from the score, which only stores what has changed. Removed sprites leave one of them
	int16 _scoreHeight;
	Common::Rect _setDims;	// The size set by Lingo or the score while the stretch is off, _width and _height are those of the member then
	bool _hasSetDims;	// It can be 0 x 0
	Common::Rect _textDims;	// The drawn size of fields and buttons in D4+, _width and _height do not change it
	bool _hasTextDims;	// It can be 0 x 0
	int _textMemberHeight;	// Of the cast member at that time

	bool _moveable;
	bool _hasOwnPosition;	// D7+: a moveable sprite was played here, its position replaces the one of the score
	bool _isDragged;
	Common::Point _scorePoint; // The last position from the score
	bool _editable;
	bool _puppet;
	uint32 _autoPuppet; // autopuppet, based upon Director in a Nutshell, page 15
	bool _immediate;
	uint32 _backColor;
	uint32 _foreColor;

	byte _volume;
	bool _stretch;

	uint32 _spriteListIdx;	 // D6+
	SpriteInfo _spriteInfo; // D6+

	// D7+
	byte _flags;
	// Colors as they are in the score, _foreColor and _backColor follow them.
	// R is the palette index, unless _colorcode tells that it is an RGB color.
	byte _fgColorR, _fgColorG, _fgColorB;
	byte _bgColorR, _bgColorG, _bgColorB;
	int32 _angleRot;	// In hundredths of a degree
	int32 _angleSkew;
	bool _hasQuad;		// Set by Lingo, the size and the angles have no effect then
	double _quad[8];

private:
	void scaleToBbox(const Common::Rect &rect);

public:

	Common::Array<BehaviorElement> _behaviors; // D6+
};

} // End of namespace Director

#endif
