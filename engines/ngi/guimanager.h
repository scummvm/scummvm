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

#ifndef NGI_GUIMANAGER_H
#define NGI_GUIMANAGER_H

#include "common/array.h"
#include "common/events.h"
#include "common/hash-str.h"
#include "common/rect.h"
#include "common/stablemap.h"

#include "ngi/vector2.h"
#include "ngi/xmlnode.h"

namespace Graphics { class ManagedSurface; }

namespace NGI {

class Scene;
class PictureObject;
class Texture;

/** BUTTON_INIT of CGuiButton::CGuiButton (101858): pictures, sounds and dialog parts of a button */
struct GuiButtonInit {
	int _texture = 0;
	int _selected = 0; // tex_selected
	int _pressed = 0; // tex_pressed
	int _disabled = 0; // tex_disable
	int _selectSound = 0;
	int _pressSound = 0;
	int _inactiveSound = 0;
	int _talkPressed = 0; // a7, tk_pressed
	int _talkSelected = 0; // a8, tk_selected
	int _helpPart = 0; // a12, help
	int _helpDelay = 1500; // a13, delay
	int _talkSelectedDelay = 1000; // a21, tk_selected_delay
};

class GuiElement {
	friend struct LoadDump;
	friend struct XmlCheck;

public:
	/** CGuiElement::CGuiElement (101C44) */
	GuiElement(Scene &scene, const XmlNode &node);
	/** CGuiElement::CGuiElement(): an element made by code (CHintManager::ShowHint) */
	explicit GuiElement(Scene &scene);
	virtual ~GuiElement() {}
	virtual void unload() {}
	/** D6516: the texts the element keeps are the ones of the language of the game */
	virtual void relocalize() {}
	/** CGuiElement::Load and Unload (Android): returns the size, the base has none */
	virtual uint loadTexture() { return 0; }
	virtual uint unloadTexture() { return 0; }
	virtual bool update(uint32 elapsed) { return false; }
	virtual void onKeyDown(uint32 key) {}
	virtual void onKeyUp(uint32 key) {}
	virtual void onChar(char ch) {}
	/** CGuiElement::Render, FF7D8: takes the scroll of the scene */
	virtual void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {}
	// CGuiElement::Hit (FF95C) and OnMouse* (FF92A .. FF93A): x, y in the scene, then its scroll
	virtual bool hit(float x, float y, float scrollX, float scrollY) const { return false; }
	virtual bool onMouseLKeyDown(uint32 id, float x, float y, float scrollX, float scrollY) { return false; }
	virtual bool onMouseRKeyDown(uint32 id, float x, float y, float scrollX, float scrollY) { return false; }
	virtual bool onMouseLKeyUp(uint32 id, float x, float y, float scrollX, float scrollY) { return false; }
	virtual bool onMouseRKeyUp(uint32 id, float x, float y, float scrollX, float scrollY) { return false; }
	virtual bool onMouseMove(uint32 id, float x, float y, float scrollX, float scrollY) { return false; }
	/** CGuiElement::SetTexture (FF93E): only a picture has one */
	virtual void setTexture(uint pictureId) {}

	/** CGuiElement +8: the flags word, 1 active, 2 visible, 4 selected, 8 pressed */
	enum { kFlagActive = 1, kFlagVisible = 2, kFlagSelected = 4, kFlagPressed = 8 };
	// CGuiElement::Activate (FF8B0), Deactivate (FF8BA), Show (FF8EC), Hide (FF8F6): slots 18/19/25/26
	virtual void activate() { _flags |= kFlagActive; }
	virtual void deactivate() { _flags &= ~(kFlagActive | kFlagSelected); }
	virtual void show() { _flags |= kFlagVisible; }
	virtual void hide() { _flags &= ~(kFlagVisible | kFlagSelected); }
	// CGuiElement::Select (FF8C4), Deselect (FF8CE), Press (FF8D8), Unpress (FF8E2)
	virtual void select() { _flags |= kFlagSelected; }
	virtual void deselect() { _flags &= ~kFlagSelected; }
	virtual void press() { _flags |= kFlagPressed; }
	virtual void unpress() { _flags &= ~kFlagPressed; }
	// CGuiElement::ShowAndActivate (FF888), HideAndDeactivate (FF89C)
	virtual void showAndActivate() { show(); activate(); }
	virtual void hideAndDeactivate() { hide(); deactivate(); }
	// CGuiElement::IsActive (FF918), IsVisible (FF900), IsSelected (FF908), IsPressed (FF910)
	bool isActive() const { return (_flags & kFlagActive) != 0; }
	bool isVisible() const { return (_flags & kFlagVisible) != 0; }
	bool isSelected() const { return (_flags & kFlagSelected) != 0; }
	bool isPressed() const { return (_flags & kFlagPressed) != 0; }
	// CGuiElement::SetActive (1002E8), SetVisible (1002FA); setSelected, setPressed: helpers
	void setSelected(bool selected) { if (selected) select(); else deselect(); }
	void setPressed(bool pressed) { if (pressed) press(); else unpress(); }
	virtual void setActive(bool active) { if (active) activate(); else deactivate(); }
	virtual void setVisible(bool visible) { if (visible) show(); else hide(); }
	// CGuiElement::SetPos (FF7E8, FF7FC), SetX (FF802), SetY (FF806), GetXY (FF80A), GetSize (FF814)
	virtual void setPos(const Vector2 &pos) { _pos = pos; }
	virtual void setPos(float x, float y) {
		_pos.x = x;
		_pos.y = y;
	}
	virtual void setX(float x) { _pos.x = x; }
	virtual void setY(float y) { _pos.y = y; }
	virtual Vector2 getXY() const { return _pos; }
	virtual Vector2 getSize() const { return _size; }
	/** CGuiElement::SetCenter and GetCenter: FF81E, FF852 */
	virtual void setCenter(const Vector2 &center) {
		_pos.x = center.x - _size.x * 0.5f;
		_pos.y = center.y - _size.y * 0.5f;
	}
	virtual Vector2 getCenter() const { return Vector2{ _pos.x + _size.x * 0.5f, _size.y * 0.5f + _pos.y }; }
	/** CGuiElement::GetZ (FF884) */
	virtual float getZ() const { return _z; }
	/** CGuiElement::RemoveThis: leaves the GUI manager of its scene and is deleted */
	virtual void removeThis();

	Common::String _id; // +4
	Vector2 _pos = Vector2(); // +20
	float _z; // +28
	Vector2 _size = Vector2(); // +32
	int _cursor; // +16
	int _hitAlpha = 128; // +40: the alpha from which a pixel counts as hit (hitAlpha)
	int _filter = 0; // +44
	uint32 _flags = 0;

protected:
	Scene &_scene;
	bool _scrolling;
	/** FindPicture (F7A2C): FindScene, then CScene::FindPictureObject (121FFE) */
	PictureObject *findPicture(int sceneId, int pictureId) const;
	/** The position on the screen: a scrolling element moves with the scene */
	Vector2 screenPos(const Vector2 &scroll) const;
};

// CGuiProgressBar: the picture "vis" with a part cut out so that the fraction "perc" is left
class GuiProgressBar : public GuiElement {
	friend struct XmlCheck;

public:
	/** CGuiProgressBar::CGuiProgressBar (1020C8) */
	GuiProgressBar(Scene &scene, const XmlNode &node);
	void unload() override;
	uint loadTexture() override;
	uint unloadTexture() override;
	void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const override;
	/** CArcadeInterface::Update sets the fraction to this (0..1) */
	void setFraction(float perc) { _fraction = perc; }

private:
	PictureObject *_vis = nullptr;
	float _fraction;
	float _center;
	bool _horizontal;
	bool _lowBegin;
};

// CGuiButton: the pictures of the states and the sounds of a button
class GuiButton : public GuiElement {
	friend struct XmlCheck;

public:
	/** CGuiButton::CGuiButton (102470) */
	GuiButton(Scene &scene, const XmlNode &node);
	GuiButton(Scene &scene, const GuiButtonInit &init);
	~GuiButton() override;
	uint loadTexture() override;
	uint unloadTexture() override;
	void activate() override;
	void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const override;
	bool hit(float x, float y, float scrollX, float scrollY) const override;
	bool update(uint32 elapsed) override;
	bool onMouseMove(uint32 id, float x, float y, float scrollX, float scrollY) override;
	bool onMouseLKeyDown(uint32 id, float x, float y, float scrollX, float scrollY) override;
	bool onMouseLKeyUp(uint32 id, float x, float y, float scrollX, float scrollY) override;

protected:
	enum State { kPressed, kSelected, kDisabled, kNumStates };
	/** +52, +60, +56, +64: the textures of the cache, not owned */
	Texture *_texture = nullptr;
	Texture *_textures[kNumStates] = {};
	Vector2 _offsets[kNumStates] = {}; // +112 pressed, +104 selected
	int _pressSound = 0; // +80
	int _inactiveSound = 0; // +84
	int _selectSound = 0; // +76
	int _helpPart = 0; // +88: help, the dialog part said after _helpDelay of the cursor on the button
	int _helpDelay = 1500; // +92
	int _helpTimer = 0; // +96
	bool _helpShown = false; // +100
	int _talkPressed = 0; // +68: tk_pressed, the dialog part of a press
	int _talkSelected = 0; // +72: tk_selected, said when _talkTimer runs out
	int _talkSelectedDelay = 1000; // +120
	int _talkTimer = -1; // +124
};

// CGuiPicture: a picture of a scene
class GuiPicture : public GuiElement {
	friend struct XmlCheck;

public:
	/** CGuiPicture::CGuiPicture (102220) */
	GuiPicture(Scene &scene, const XmlNode &node);
	~GuiPicture() override;
	uint loadTexture() override;
	uint unloadTexture() override;
	void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const override;
	/** CGuiPicture::SetTexture (1017C0): the picture of this id of the scene of the element */
	void setTexture(uint pictureId) override;
	/** CGuiPicture::SetTexture (10180A): the picture of a scene */
	void setTexture(uint sceneId, uint pictureId);

private:
	Texture *_texture; // +52: the texture of the path of the picture (RenderResources), not owned
};

// CGuiSlider (0x58 bytes): a knob on the line (startX, startY) to (endX, endY), float position
class GuiSlider : public GuiElement {
	friend struct XmlCheck;

public:
	/** CGuiSlider::CGuiSlider (101EC4) */
	GuiSlider(Scene &scene, const XmlNode &node);
	~GuiSlider() override;
	uint loadTexture() override;
	uint unloadTexture() override;
	void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const override;
	bool hit(float x, float y, float scrollX, float scrollY) const override;
	bool onMouseMove(uint32 id, float x, float y, float scrollX, float scrollY) override;
	bool onMouseLKeyDown(uint32 id, float x, float y, float scrollX, float scrollY) override;
	bool onMouseLKeyUp(uint32 id, float x, float y, float scrollX, float scrollY) override;

	/** CGuiSlider::SetY (FF940): the knob and both ends of the line are at this y */
	void setY(float y) override;
	/** The place on the line, 0 at the start and 1 at the end (SetPos 100A38, GetPos 100A78) */
	using GuiElement::setPos;
	void setPos(float pos);
	float getPos() const;
	float getLogPos() const;
	float getExpPos() const;
	/** (a ^ pos - 1) / (a - 1) and its inverse (GetPowPos 100B98, SetPowPos 100BC6) */
	float getPowPos(float a) const;
	float setPowPos(float a, float value);

private:
	void move(float x, float y);

	Texture *_texture; // +52: the texture of the path (RenderResources), not owned
	int _selectSound; // +56
	int _pressSound; // +60
	float _pressOffsetX = 0; // +64
	float _pressOffsetY = 0; // +68
	float _startX; // +72
	float _startY; // +76
	float _endX; // +80
	float _endY; // +84
};

// CGuiCheckbox (0x88 bytes): a button that is checked or not
class GuiCheckbox : public GuiButton {
	friend struct XmlCheck;

public:
	/** CGuiCheckbox::CGuiCheckbox (102AD8) */
	GuiCheckbox(Scene &scene, const XmlNode &node);
	void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const override;
	bool hit(float x, float y, float scrollX, float scrollY) const override;
	bool onMouseLKeyUp(uint32 id, float x, float y, float scrollX, float scrollY) override;

	void setChecked(bool checked) { _checked = checked; }
	bool getChecked() const { return _checked; }

private:
	bool _checked; // +128
	int _checkSound; // +132
	int _uncheckSound; // +136
};

class BitmapFont;

// CGuiText: a line (aligned to x) or, with "separate", text wrapped into the box w x h
class GuiText : public GuiElement {
	friend struct XmlCheck;

public:
	/** CGuiText::CGuiText (103554) */
	GuiText(Scene &scene, const XmlNode &node);
	/** CGuiText::CGuiText(): left, top, no font, the text wrapped into the box (+88) */
	explicit GuiText(Scene &scene);
	void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const override;
	/** CGuiText::SetText (1031DC): the id of a text of the game, or a string that is shown as it is */
	virtual void setText(const Common::String &id);
	/** CGuiText::SetText FFE30 and FFE6C: a number as text, a float with the digits */
	void setText(int number);
	void setText(float number, int digits);
	/** CGuiText::AddText (FFBB4) */
	virtual void addText(const Common::String &text);
	/** CGuiText::SetFont (FFA00), SetAlign (vtable 47), SetVerticalAlign (48) */
	virtual void setFont(const BitmapFont *font) { _font = font; }
	void setAlign(int align) { _align = align; }
	void setVerticalAlign(int align) { _verticalAlign = align; }
	/** CGuiText::VerifyText (FFEB8): cuts the shown text to the width (not for "separate") */
	virtual float verifyText();
	void setSize(float width, float height) {
		_size.x = width;
		_size.y = height;
	}
	/** CGuiText::GetTextSize (101BEC): the size of the text, wrapped when "separate" */
	Vector2 getTextSize() const;
	void relocalize() override;

protected:
	Common::String _text; // +52
	Common::String _shownText; // +56
	const BitmapFont *_font;
	int _align;
	int _verticalAlign;
	bool _separate;
	XmlColor _color; // +72
};

// CGuiTextButton: up to ten lines of text (text0..text9), centered by default
class GuiTextButton : public GuiButton {
	friend struct XmlCheck;

public:
	/** CGuiTextButton::CGuiTextButton (103B3C) */
	GuiTextButton(Scene &scene, const XmlNode &node);
	/** CGuiTextButton::Load (101170) and Unload (1011DA) */
	uint loadTexture() override;
	uint unloadTexture() override;
	void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const override;
	/** CGuiTextButton::SetBgr (102C5C): the picture of the button is the one of this id */
	uint setBgr(int pictureId);
	/** CGuiTextButton::AddText (103F44) and SetText (103FAC): the text of an id and its y */
	void addText(const Common::String &id, float y);
	void setText(const Common::String &id, float y);
	void relocalize() override;

private:
	struct Line {
		Common::String text;
		int y;
	};
	Common::Array<Line> _lines;
	const BitmapFont *_font;
	int _align;
	XmlColor _color; // +156
	int _textureId; // +172: texture
	bool _unloads = false; // +180: set by SetBgr, Unload does nothing without it
};

class GuiManager {
	friend struct LoadDump;
	friend struct XmlCheck;

public:
	/** CGuiManager::CGuiManager (1042C0): the elements of the GUIMNGR node */
	GuiManager(Scene &scene, const XmlNode &node);
	~GuiManager();
	/** CGuiButton::CGuiButton(BUTTON_INIT): the caller sets the id and adds it */
	GuiElement *createButton(const GuiButtonInit &init);
	// Takes ownership until removeElement() or destruction.
	void addGuiElement(GuiElement *element);
	void removeElement(GuiElement *element);
	GuiElement *getElement(const Common::String &id) const;
	void render(Graphics::ManagedSurface &target, const Vector2 &scroll);
	// CGuiManager::OnMouse* (100620 .. 100760): x, y in the scene, then its scroll
	bool onMouseMove(uint32 id, float x, float y, float scrollX, float scrollY);
	bool onMouseLKeyDown(uint32 id, float x, float y, float scrollX, float scrollY);
	bool onMouseLKeyUp(uint32 id, float x, float y, float scrollX, float scrollY);
	bool onMouseRKeyDown(uint32 id, float x, float y, float scrollX, float scrollY);
	bool onMouseRKeyUp(uint32 id, float x, float y, float scrollX, float scrollY);
	/** CGuiManager::OnKeyDown and OnKeyUp: the Android key code goes to every element */
	void onKeyDown(uint32 key);
	void onKeyUp(uint32 key);
	void onChar(char ch);
	bool update(uint32 elapsed);
	void unload();
	/** CGuiManager::Load and Unload: the sum of the elements */
	uint loadTextures();
	uint unloadTextures();
	bool hit(float x, float y, float scrollX, float scrollY) const;
	int getCursorType(float x, float y, float scrollX, float scrollY) const;
	bool isCursorObjectRender(float x, float y, float scrollX, float scrollY) const;
	void deselectAll();
	void unpressAll();
	void onHide();
	/** D6516: the elements take the texts of the language of the game */
	void relocalize();
private:
	Scene &_scene;
	Common::Array<GuiElement *> _renderables;
	Common::StableMap<Common::String, GuiElement *> _elements;
	typedef bool (GuiElement::*MouseHandler)(uint32, float, float, float, float);
	bool dispatchMouse(MouseHandler handler, uint32 id, float x, float y, float scrollX, float scrollY);
	void sortRenderables();
};

} // End of namespace NGI
#endif
