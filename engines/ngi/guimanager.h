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

namespace Graphics { class ManagedSurface; }

namespace NGI {

class Scene;
class GameProject;
class ObjectIdList;
class PictureObject;

/** BUTTON_INIT of CGuiButton::CGuiButton: the pictures and sounds of a button made by code */
struct GuiButtonInit {
	int _texture = 0;
	int _selected = 0; // tex_selected
	int _pressed = 0; // tex_pressed
	int _disabled = 0; // tex_disable
	int _selectSound = 0;
	int _pressSound = 0;
	int _inactiveSound = 0;
};

class GuiElement {
public:
	GuiElement(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids);
	/** CGuiElement::CGuiElement(): an element made by code (CHintManager::ShowHint) */
	explicit GuiElement(Scene &scene);
	virtual ~GuiElement() {}
	virtual void load(GameProject &project);
	virtual void unload() { _picture = nullptr; }
	/** CGuiElement::Load and Unload (Android): returns the size, the base has none */
	virtual uint loadTexture() { return 0; }
	virtual uint unloadTexture() { return 0; }
	virtual bool update(uint32 elapsed) { return false; }
	virtual void onKeyDown(Common::KeyCode key) {}
	virtual void onKeyUp(Common::KeyCode key) {}
	virtual void onChar(uint16 ch) {}
	virtual bool onMouseRKeyDown(Common::Point pos) { return false; }
	virtual bool onMouseRKeyUp(Common::Point pos) { return false; }
	virtual void render(Graphics::ManagedSurface &target) const = 0;
	virtual bool hit(Common::Point pos) const { return false; }
	virtual bool onMouseMove(Common::Point pos) { return false; }
	virtual bool onMouseLKeyDown(Common::Point pos) { return false; }
	virtual bool onMouseLKeyUp(Common::Point pos) { return false; }

	virtual void activate() { _active = true; }
	void showAndActivate() { _visible = true; activate(); }
	void hideAndDeactivate() { _visible = _active = _selected = false; }
	// CGuiElement::Deactivate, Show and Hide (the flags separately)
	void deactivate() { _active = _selected = false; }
	void show() { _visible = true; }
	void hide() { _visible = _selected = false; }
	void setPos(Common::Point pos) { _pos = pos; }
	/** CGuiElement::RemoveThis: leaves the GUI manager of its scene and is deleted */
	void removeThis();

	Common::String _id;
	Common::Point _pos, _size;
	int _z, _cursor;
	bool _active, _visible, _selected = false, _pressed = false;

protected:
	Scene &_scene;
	bool _scrolling, _hasX, _hasY;
	Common::Point _fitShift; // fitTo: the widescreen margin of the edge the element sticks to
	int _sourceScene, _pictureId;
	PictureObject *_picture = nullptr;
	Common::Point screenPos() const;
};

// CGuiProgressBar: the picture "vis" with a part cut out so that the fraction "perc" is left
class GuiProgressBar : public GuiElement {
public:
	GuiProgressBar(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids);
	void load(GameProject &project) override;
	void unload() override;
	uint loadTexture() override;
	uint unloadTexture() override;
	void render(Graphics::ManagedSurface &target) const override;
	/** CArcadeInterface::Update sets the fraction to this (0..1) */
	void setFraction(float perc) { _fraction = perc; }

private:
	int _visId;
	PictureObject *_vis = nullptr;
	float _fraction;
	float _center;
	bool _horizontal;
	bool _lowBegin;
};

class BitmapFont;

// CGuiText: a line (aligned to x) or, with "separate", text wrapped into the box w x h
class GuiText : public GuiElement {
public:
	GuiText(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids);
	/** CGuiText::CGuiText(): left, top, no font, the text wrapped into the box (+88) */
	explicit GuiText(Scene &scene);
	void render(Graphics::ManagedSurface &target) const override;
	/** CGuiText::SetText: the id of a text of the game, or a string that is shown as it is */
	void setText(const Common::String &id);
	/** CGuiText::SetFont, SetAlign (vtable 47), SetVerticalAlign (48) */
	void setFont(const BitmapFont *font) { _font = font; }
	void setAlign(int align) { _align = align; }
	void setVerticalAlign(int align) { _verticalAlign = align; }
	void setSize(float width, float height) {
		_width = width;
		_height = height;
	}

private:
	Common::String _text;
	const BitmapFont *_font;
	float _width;
	float _height;
	int _align;
	int _verticalAlign;
	bool _separate;
};

class GuiManager {
public:
	explicit GuiManager(Scene &scene) : _scene(scene) {}
	~GuiManager();
	void createElement(const Common::String &type, const Common::StringMap &attrs, const ObjectIdList &ids);
	/** CGuiButton::CGuiButton(BUTTON_INIT): the caller sets the id and adds it */
	GuiElement *createButton(const GuiButtonInit &init);
	// Takes ownership until removeElement() or destruction.
	void addGuiElement(GuiElement *element);
	void removeElement(GuiElement *element);
	GuiElement *getElement(const Common::String &id) const;
	void load(GameProject &project);
	void render(Graphics::ManagedSurface &target);
	bool onMouseMove(Common::Point pos);
	bool onMouseLKeyDown(Common::Point pos);
	bool onMouseLKeyUp(Common::Point pos);
	bool onMouseRKeyDown(Common::Point pos);
	bool onMouseRKeyUp(Common::Point pos);
	void onKeyDown(Common::KeyCode key);
	void onKeyUp(Common::KeyCode key);
	void onChar(uint16 ch);
	bool update(uint32 elapsed);
	void unload();
	/** CGuiManager::Load and Unload: the sum of the elements */
	uint loadTextures();
	uint unloadTextures();
	bool hit(Common::Point pos) const;
	int getCursorType(Common::Point pos) const;
	bool isCursorObjectRender(Common::Point pos) const;
	void deselectAll();
	void unpressAll();
	void onHide();
private:
	Scene &_scene;
	Common::Array<GuiElement *> _renderables;
	Common::StableMap<Common::String, GuiElement *> _elements;
	typedef bool (GuiElement::*MouseHandler)(Common::Point);
	bool dispatchMouse(MouseHandler handler, Common::Point pos);
	void sortRenderables();
};

} // End of namespace NGI
#endif
