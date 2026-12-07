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

#include "common/tokenizer.h"

#include "ngi/guimanager.h"
#include "ngi/debugger.h"
#include "ngi/font.h"
#include "ngi/ngi.h"
#include "ngi/inventory.h"
#include "ngi/scene.h"

namespace NGI {

static int resourceId(const Common::StringMap &attrs, const char *key, const ObjectIdList &ids) {
	uint32 id;
	return ids.findId(attrs.getValOrDefault(key), id) ? static_cast<int16>(id) : 0;
}

static bool guiFlag(const Common::StringMap &attrs, const char *key, bool fallback) {
	const Common::String value = attrs.getValOrDefault(key, fallback ? "1" : "0");
	return value == "1" || value == "true" || value == "yes";
}

// CGame::FindScene for the element pictures: scene 0 is the inventory, not in the project
static Scene *guiSourceScene(GameProject &project, int sceneId) {
	return sceneId == 0 && g_ngi->_inventory ? static_cast<Scene *>(g_ngi->_inventory) : project.findScene(sceneId);
}

GuiElement::GuiElement(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids) :
		_scene(scene) {
	_id = attrs.getValOrDefault("id", "error");
	_pos = Common::Point(atoi(attrs.getValOrDefault("x").c_str()), atoi(attrs.getValOrDefault("y").c_str()));
	_hasX = attrs.contains("x");
	_hasY = attrs.contains("y");
	// CGuiElement "fitTo": sticks the element to a screen edge, the widescreen margin moves it
	Common::StringTokenizer fitTo(attrs.getValOrDefault("fitTo"), " ");
	while (!fitTo.empty()) {
		const Common::String side = fitTo.nextToken();
		if (side == "left")
			_fitShift.x -= g_ngi->_wideOfs;
		else if (side == "right")
			_fitShift.x += g_ngi->_wideOfs;
	}
	if (_hasX)
		_pos.x += _fitShift.x;
	if (_hasY)
		_pos.y += _fitShift.y;
	_hitAlpha = atoi(attrs.getValOrDefault("hitAlpha", "128").c_str());
	_cursor = atoi(attrs.getValOrDefault("cursor", "1").c_str());
	_z = atoi(attrs.getValOrDefault("z").c_str());
	_active = guiFlag(attrs, "active", true);
	_visible = guiFlag(attrs, "visible", false);
	_scrolling = guiFlag(attrs, "scrolling", false);
	_sourceScene = attrs.contains("scene") ? resourceId(attrs, "scene", ids) : scene._sceneId;
	_pictureId = resourceId(attrs, "texture", ids);
}

GuiElement::GuiElement(Scene &scene) :
		_scene(scene) {
	_id = "error";
	_cursor = 1;
	_z = 0;
	_active = false;
	_visible = false;
	_scrolling = false;
	_hasX = true;
	_hasY = true;
	_sourceScene = scene._sceneId;
	_pictureId = 0;
}

void GuiElement::load(GameProject &project) {
	Scene *source = guiSourceScene(project, _sourceScene);
	_picture = source && _pictureId ? source->findPictureObjectById(_pictureId, 0) : nullptr;
	if (_picture) {
		if (!_hasX)
			_pos.x = _picture->_x + _fitShift.x;
		if (!_hasY)
			_pos.y = _picture->_y + _fitShift.y;
		_size = _picture->getFullSize();
	}
}

Common::Point GuiElement::screenPos() const {
	return screenPos(Vector2{ _scene._x, _scene._y });
}

Common::Point GuiElement::screenPos(const Vector2 &scroll) const {
	return _scrolling ? _pos - Common::Point(static_cast<int>(scroll.x), static_cast<int>(scroll.y)) : _pos;
}

class GuiPicture : public GuiElement {
public:
	GuiPicture(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids) : GuiElement(scene, attrs, ids) {}
	// CGuiPicture::Load and Unload: the size of the element is the one of the texture that was loaded
	uint loadTexture() override {
		const uint size = _picture ? _picture->load() : 0;
		if (_picture)
			_size = _picture->getFullSize();
		return size;
	}
	uint unloadTexture() override { return _picture ? _picture->unload() : 0; }
	void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const override {
		if (_visible && _picture)
			_picture->_picture->blitTo(target, screenPos(scroll));
	}
};

GuiProgressBar::GuiProgressBar(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids) :
		GuiElement(scene, attrs, ids) {
	_visId = resourceId(attrs, "vis", ids);
	_fraction = atof(attrs.getValOrDefault("perc", "1.0").c_str());
	_center = atof(attrs.getValOrDefault("cent", "0.5").c_str());
	_horizontal = guiFlag(attrs, "horiz", true);
	_lowBegin = guiFlag(attrs, "lb", true);
}

void GuiProgressBar::load(GameProject &project) {
	GuiElement::load(project);
	Scene *source = guiSourceScene(project, _sourceScene);
	_vis = source && _visId ? source->findPictureObjectById(_visId, 0) : nullptr;
	if (_vis) {
		if (!_hasX)
			_pos.x = _vis->_x;
		if (!_hasY)
			_pos.y = _vis->_y;
		_size = _vis->getFullSize();
	}
}

// CGuiProgressBar::Load and Unload: the picture of the bar
uint GuiProgressBar::loadTexture() {
	return _vis ? _vis->load() : 0;
}

uint GuiProgressBar::unloadTexture() {
	return _vis ? _vis->unload() : 0;
}

void GuiProgressBar::unload() {
	GuiElement::unload();
	_vis = nullptr;
}

void GuiProgressBar::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (!_visible || !_vis || !_vis->_picture)
		return;

	// two parts, [0, cut start] and [cut end, 1]: one keeps its place, the other moves by the cut
	const float start = _fraction * _center;
	const float end = 1.0f - _fraction * (1.0f - _center);
	const Common::Point size = _vis->getFullSize();
	const int cut = _horizontal ? static_cast<int>(end * size.x) - static_cast<int>(start * size.x)
		: static_cast<int>(end * size.y) - static_cast<int>(start * size.y);

	RenderParams first;
	RenderParams second;
	if (_horizontal) {
		first.right = start;
		second.left = end;
	} else {
		first.bottom = start;
		second.top = end;
	}

	const Common::Point pos = screenPos(scroll);
	const Common::Point shift = _horizontal ? Common::Point(cut, 0) : Common::Point(0, cut);
	// horizontal + lowBegin or vertical + not lowBegin: the first part stays, the second moves back
	if (_horizontal == _lowBegin) {
		_vis->_picture->blitTo(target, pos, first);
		_vis->_picture->blitTo(target, pos - shift, second);
	} else {
		_vis->_picture->blitTo(target, pos, second);
		_vis->_picture->blitTo(target, pos + shift, first);
	}
}

GuiButton::GuiButton(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids) :
		GuiElement(scene, attrs, ids) {
	_pictureIds[kDisabled] = resourceId(attrs, "tex_disable", ids);
	_pictureIds[kPressed] = resourceId(attrs, "tex_pressed", ids);
	_pictureIds[kSelected] = resourceId(attrs, "tex_selected", ids);
	_useOffsets = attrs.getValOrDefault("offset") != "0";
	_pressSound = resourceId(attrs, "press", ids);
	_inactiveSound = resourceId(attrs, "deactive_press", ids);
	_selectSound = resourceId(attrs, "select", ids);
}

// CGuiButton::CGuiButton(BUTTON_INIT) (101858): the position is the one of the first picture
GuiButton::GuiButton(Scene &scene, const GuiButtonInit &init) :
		GuiElement(scene) {
	_pictureId = init._texture;
	_pictureIds[kDisabled] = init._disabled;
	_pictureIds[kPressed] = init._pressed;
	_pictureIds[kSelected] = init._selected;
	_useOffsets = true;
	_pressSound = init._pressSound;
	_inactiveSound = init._inactiveSound;
	_selectSound = init._selectSound;
	_hasX = false;
	_hasY = false;
}

void GuiButton::load(GameProject &project) {
	GuiElement::load(project);
	Scene *source = guiSourceScene(project, _sourceScene);
	PictureObject *first = _picture;
	for (int i = 0; source && i < kNumStates; ++i) {
		if (_pictureIds[i])
			_pictures[i] = source->findPictureObjectById(_pictureIds[i], 0);
		if (!first)
			first = _pictures[i];
	}
	if (first) {
		if (!_hasX)
			_pos.x = first->_x;
		if (!_hasY)
			_pos.y = first->_y;
		_size = first->getFullSize();
	}
	for (int i = kPressed; _useOffsets && i < kNumStates; ++i) {
		if (_pictures[i])
			_offsets[i] = Common::Point(_pictures[i]->_x, _pictures[i]->_y) - _pos;
	}
}

void GuiButton::unload() {
	GuiElement::unload();
	for (PictureObject *&picture : _pictures)
		picture = nullptr;
}

// CGuiButton::Load and Unload (1010F0): the picture and the pictures of the states
uint GuiButton::loadTexture() {
	uint size = _picture ? _picture->load() : 0;
	for (PictureObject *picture : _pictures) {
		if (picture)
			size += picture->load();
	}
	// the size of the first texture present: picture, disabled, pressed, selected
	PictureObject *sized = _picture ? _picture : _pictures[kDisabled] ? _pictures[kDisabled] : _pictures[kPressed] ? _pictures[kPressed] : _pictures[kSelected];
	_size = sized ? sized->getFullSize() : Common::Point();
	return size;
}

uint GuiButton::unloadTexture() {
	uint size = _picture ? _picture->unload() : 0;
	for (PictureObject *picture : _pictures) {
		if (picture)
			size += picture->unload();
	}
	return size;
}

void GuiButton::activate() {
	GuiElement::activate();
	onMouseMove(g_system->getEventManager()->getMousePos() - Common::Point(g_ngi->_wideOfs, 0));
}

void GuiButton::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (!_visible)
		return;
	int state = !_active ? kDisabled : _pressed ? kPressed : _selected ? kSelected : kNumStates;
	if (state != kNumStates && _pictures[state])
		_pictures[state]->_picture->blitTo(target, screenPos(scroll) + _offsets[state]);
	else if (_picture)
		_picture->_picture->blitTo(target, screenPos(scroll));
}

static int guiAlign(const Common::String &name, int fallback) {
	if (name == "LEFT")
		return BitmapFont::kAlignLeft;
	if (name == "RIGHT")
		return BitmapFont::kAlignRight;
	if (name == "CENTER")
		return BitmapFont::kAlignCenter;
	if (name == "JUSTIFY")
		return BitmapFont::kAlignJustify;
	return fallback;
}

// CGuiText (103554), CGuiTextButton (103B3C): color_r/g/b/a (text only), then "color" (a r g b)
static XmlColor guiColor(const Common::StringMap &attrs, bool components) {
	XmlColor color;
	if (components) {
		const int r = atoi(attrs.getValOrDefault("color_r", "-1").c_str());
		const int g = atoi(attrs.getValOrDefault("color_g", "-1").c_str());
		const int b = atoi(attrs.getValOrDefault("color_b", "-1").c_str());
		const int a = atoi(attrs.getValOrDefault("color_a", "255").c_str());
		if (r != -1 && g != -1 && b != -1) {
			color.r = r / 255.0f;
			color.g = g / 255.0f;
			color.b = b / 255.0f;
			color.a = a / 255.0f;
		}
	}
	if (attrs.contains("color")) {
		XmlNode node("element");
		node.appendAttr("color", attrs.getValOrDefault("color"));
		color = node.attrColor("color", color.r, color.g, color.b, color.a);
	}
	return color;
}

GuiText::GuiText(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids) :
		GuiElement(scene, attrs, ids) {
	_font = g_ngi->getFont(attrs.getValOrDefault("font", "dlg.xml"));
	_text = g_ngi->getText(attrs.getValOrDefault("text"));
	_shownText = _text;
	_width = atof(attrs.getValOrDefault("w").c_str());
	_height = atof(attrs.getValOrDefault("h").c_str());
	_separate = guiFlag(attrs, "separate", false);
	_align = guiAlign(attrs.getValOrDefault("align", "LEFT"), BitmapFont::kAlignLeft);
	const Common::String vertical = attrs.getValOrDefault("vertical_align", "TOP");
	_verticalAlign = vertical == "CENTER" ? BitmapFont::kVerticalCenter : vertical == "BOTTOM" ? BitmapFont::kVerticalBottom : BitmapFont::kVerticalTop;
	_color = guiColor(attrs, true);
}

GuiText::GuiText(Scene &scene) :
		GuiElement(scene) {
	_font = nullptr;
	_width = 0;
	_height = 0;
	_align = BitmapFont::kAlignLeft;
	_verticalAlign = BitmapFont::kVerticalTop;
	_separate = true;
}

// CGuiText::SetText (1031DC)
void GuiText::setText(const Common::String &id) {
	_text = g_ngi->getText(id);
	_shownText = _text;
}

// CGuiText::AddText (FFBB4)
void GuiText::addText(const Common::String &text) {
	_text += text;
	_shownText = _text;
}

// CGuiText::VerifyText (FFEB8)
float GuiText::verifyText() {
	float width = 0;
	float height = 0;

	_shownText = _text;
	if (!_separate) {
		while (true) {
			_font->getTextSize(_shownText, width, height);
			if (width <= _width)
				break;
			_shownText.deleteLastChar();
		}
	}
	return width;
}

void GuiText::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (!_visible || !_font)
		return;
	const Common::Point pos = screenPos(scroll);
	if (_separate)
		_font->print(target, _shownText, pos.x, pos.y, _width, _height, _align, _verticalAlign, _color, static_cast<float>(_z));
	else
		_font->printAligned(target, _shownText, pos.x, pos.y, _align, _width, _color, static_cast<float>(_z));
}

// CGuiTextButton: up to ten lines of text (text0..text9), centered by default
class GuiTextButton : public GuiButton {
public:
	GuiTextButton(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids);
	void render(Graphics::ManagedSurface &target, const Vector2 &scroll) const override;

private:
	struct Line {
		Common::String text;
		int y;
	};
	Common::Array<Line> _lines;
	const BitmapFont *_font;
	int _align;
	XmlColor _color; // +156
};

GuiTextButton::GuiTextButton(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids) :
		GuiButton(scene, attrs, ids) {
	for (char digit = '0'; digit <= '9'; ++digit) {
		const Common::String key = Common::String("text") + digit;
		if (!attrs.contains(key))
			continue;
		Line line;
		line.text = g_ngi->getText(attrs.getValOrDefault(key));
		line.y = atoi(attrs.getValOrDefault(Common::String("txt") + digit + "_y", "-1").c_str());
		_lines.push_back(line);
	}
	// CGuiTextButton: no font in the XML gives the font of CDebugger
	const Common::String font = attrs.getValOrDefault("font");
	_font = font.empty() ? g_ngi->debugger().getFont() : g_ngi->getFont(font);
	_align = guiAlign(attrs.getValOrDefault("align", "CENTER"), BitmapFont::kAlignCenter);
	_color = guiColor(attrs, false);
}

void GuiTextButton::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	GuiButton::render(target, scroll);
	if (!_visible || !_font)
		return;
	const Common::Point pos = screenPos(scroll);
	for (uint i = 0; i < _lines.size(); ++i) {
		const float y = _lines[i].y == -1 ? (float)((i + 1) * _size.y) / (_lines.size() + 1) : _lines[i].y;
		_font->printAligned(target, _lines[i].text, pos.x + _size.x * 0.5f, pos.y + y, _align, 0, _color, 0);
	}
}

bool GuiButton::hit(Common::Point pos) const {
	pos -= screenPos();
	return _visible && pos.x > 0 && pos.y > 0 && pos.x < _size.x && pos.y < _size.y;
}

bool GuiButton::onMouseMove(Common::Point pos) {
	bool inside = hit(pos);
	if (inside != _selected) {
		if (inside && _active && _selectSound)
			g_ngi->playSound(_selectSound, 0);
		const char *event = inside ? (_active ? "select" : "select_unactive") : (_active ? "deselect" : "deselect_unactive");
		_scene.onGuiEvent(_id, event);
		_selected = inside;
	}
	return inside && _active;
}

bool GuiButton::onMouseLKeyDown(Common::Point pos) {
	if (!_visible || !_selected)
		return false;
	int sound = _active ? _pressSound : _inactiveSound;
	if (sound)
		g_ngi->playSound(sound, 0);
	const bool handled = _active;
	_scene.onGuiEvent(_id, handled ? "press" : "press_unactive");
	if (handled)
		_pressed = true;
	return handled;
}

bool GuiButton::onMouseLKeyUp(Common::Point pos) {
	bool handled = _visible && _selected && _active;
	if (_visible && _selected) {
		if (_active)
			_selected = false;
		_scene.onGuiEvent(_id, handled ? "unpress" : "unpress_unactive");
	}
	_pressed = false;
	return handled;
}

// CGuiSlider::CGuiSlider (101EC4)
GuiSlider::GuiSlider(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids) :
		GuiElement(scene, attrs, ids) {
	_x = (float)atof(attrs.getValOrDefault("x").c_str()) + _fitShift.x;
	_y = (float)atof(attrs.getValOrDefault("y").c_str()) + _fitShift.y;
	_pressSound = resourceId(attrs, "press", ids);
	_selectSound = resourceId(attrs, "select", ids);
	_startX = (float)atof(attrs.getValOrDefault("startX").c_str());
	_startY = (float)atof(attrs.getValOrDefault("startY").c_str());
	_endX = (float)atof(attrs.getValOrDefault("endX").c_str());
	_endY = (float)atof(attrs.getValOrDefault("endY").c_str());
}

// CGuiSlider::Load (10149E) and Unload (1014C4): the size is the one of the texture
uint GuiSlider::loadTexture() {
	const uint size = _picture ? _picture->load() : 0;
	if (_picture)
		_size = _picture->getFullSize();
	return size;
}

uint GuiSlider::unloadTexture() {
	return _picture ? _picture->unload() : 0;
}

// CGuiSlider::Render (101512)
void GuiSlider::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (!_visible || !_picture)
		return;
	float x = _x;
	float y = _y;
	if (_scrolling) {
		x -= scroll.x;
		y -= scroll.y;
	}
	_picture->_picture->blitTo(target, Common::Point((int)floorf(x + 0.5f), (int)floorf(y + 0.5f)));
}

// CGuiSlider::Hit (FFDC4): a scene point; the knob is hit where its texture is opaque enough
bool GuiSlider::hitScene(float x, float y) const {
	if (!_scrolling) {
		x -= _scene._x;
		y -= _scene._y;
	}
	if (!_visible)
		return false;
	const float localX = x - _x;
	if (!(localX > 0.0f))
		return false;
	const float localY = y - _y;
	if (!(localY > 0.0f))
		return false;
	if (!_picture)
		return false;
	Texture *texture = _picture->_picture;
	const int oldX = texture->_x;
	const int oldY = texture->_y;
	texture->_x = 0;
	texture->_y = 0;
	const bool result = texture->hit((int)localX, (int)localY, _hitAlpha);
	texture->_x = oldX;
	texture->_y = oldY;
	return result;
}

bool GuiSlider::hit(Common::Point pos) const {
	return hitScene((float)(pos.x + _scene._x), (float)(pos.y + _scene._y));
}

// CGuiSlider::Move (100988)
void GuiSlider::move(float x, float y) {
	if (!_selected)
		return;
	_x = x - _pressOffsetX;
	_y = y - _pressOffsetY;
	if (_x < _startX)
		_x = _startX;
	else if (_x > _endX)
		_x = _endX;
	if (_y < _startY)
		_y = _startY;
	else if (_y > _endY)
		_y = _endY;
	_scene.onGuiEvent(_id, "slider_move");
}

// CGuiSlider::OnMouseMove (1030A0)
bool GuiSlider::onMouseMove(Common::Point pos) {
	if (!_active)
		return false;
	const float x = (float)(pos.x + _scene._x);
	const float y = (float)(pos.y + _scene._y);
	if (_pressed)
		move(x, y);
	const bool inside = hitScene(x, y);
	if (inside) {
		if (!_selected && _selectSound)
			g_ngi->playSound(_selectSound, 0);
		_selected = true;
	} else if (!_pressed) {
		_selected = false;
	}
	return inside;
}

// CGuiSlider::OnMouseLKeyDown (103004)
bool GuiSlider::onMouseLKeyDown(Common::Point pos) {
	if (!_selected)
		return false;
	if (_pressSound)
		g_ngi->playSound(_pressSound, 0);
	_scene.onGuiEvent(_id, "press");
	_pressOffsetX = (float)(pos.x + _scene._x) - _x;
	_pressOffsetY = (float)(pos.y + _scene._y) - _y;
	_pressed = true;
	return true;
}

// CGuiSlider::OnMouseLKeyUp (FFD58)
bool GuiSlider::onMouseLKeyUp(Common::Point pos) {
	if (!_pressed)
		return false;
	_scene.onGuiEvent(_id, "unpress");
	_pressOffsetX = 0;
	_pressOffsetY = 0;
	_pressed = false;
	return true;
}

// CGuiSlider::SetY (FF940)
void GuiSlider::setY(float y) {
	_y = y;
	_startY = y;
	_endY = y;
}

// CGuiSlider::SetPos (100A38)
void GuiSlider::setPos(float pos) {
	_x = _startX + pos * (_endX - _startX);
	_y = _startY + pos * (_endY - _startY);
}

// CGuiSlider::GetPos (100A78)
float GuiSlider::getPos() const {
	const float lineX = _endX - _startX;
	const float lineY = _endY - _startY;
	const float length = (float)sqrt((double)(lineX * lineX + lineY * lineY));
	const float knobX = _startX - _x;
	const float knobY = _startY - _y;
	const float distance = (float)sqrt((double)(knobX * knobX + knobY * knobY));
	return distance / length;
}

// CGuiSlider::GetLogPos (100B30)
float GuiSlider::getLogPos() const {
	return (float)(log((double)getPos() + 0.000001) / 13.815510557964274 + 1.0);
}

// CGuiSlider::GetExpPos (100B78)
float GuiSlider::getExpPos() const {
	return (expf(getPos()) - 1.0f) / 1.7182817f;
}

// CGuiSlider::GetPowPos (100B98)
float GuiSlider::getPowPos(float a) const {
	return (powf(a, getPos()) - 1.0f) / (a - 1.0f);
}

// CGuiSlider::SetPowPos (100BC6)
float GuiSlider::setPowPos(float a, float value) {
	setPos(logf(value * (a - 1.0f) + 1.0f) / logf(a));
	return getPowPos(a);
}

// CGuiCheckbox::CGuiCheckbox (102AD8)
GuiCheckbox::GuiCheckbox(Scene &scene, const Common::StringMap &attrs, const ObjectIdList &ids) :
		GuiButton(scene, attrs, ids) {
	_checked = guiFlag(attrs, "checked", false);
	_checkSound = resourceId(attrs, "check", ids);
	_uncheckSound = _checkSound;
	if (attrs.contains("uncheck"))
		_uncheckSound = resourceId(attrs, "uncheck", ids);
}

// CGuiCheckbox::Render (1016E0): the disabled picture, then the checked or the empty one
void GuiCheckbox::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (!_visible)
		return;
	const Common::Point pos = screenPos(scroll);
	if (_pictures[kDisabled])
		_pictures[kDisabled]->_picture->blitTo(target, pos);
	PictureObject *state = _checked ? _pictures[kPressed] : _picture;
	if (state)
		state->_picture->blitTo(target, pos);
}

// CGuiCheckbox::OnMouseLKeyUp (103110)
bool GuiCheckbox::onMouseLKeyUp(Common::Point pos) {
	if (!_selected || !_visible || !_active)
		return false;
	const bool wasChecked = _checked;
	_checked = !_checked;
	if (!wasChecked && _checkSound)
		g_ngi->playSound(_checkSound, 0);
	// the original plays the check sound again, not the uncheck one
	if (!_checked && _uncheckSound)
		g_ngi->playSound(_checkSound, 0);
	_scene.onGuiEvent(_id, "unpress");
	return true;
}

GuiElement *GuiManager::createButton(const GuiButtonInit &init) {
	GuiButton *button = new GuiButton(_scene, init);
	button->load(*g_ngi->_gameProject);
	return button;
}

// CGuiElement::RemoveThis (104218)
void GuiElement::removeThis() {
	_scene._guiManager->removeElement(this);
	delete this;
}

GuiManager::~GuiManager() {
	for (GuiElement *element : _renderables)
		delete element;
}

void GuiManager::createElement(const Common::String &type, const Common::StringMap &attrs, const ObjectIdList &ids) {
	if (type == "BUTTON")
		addGuiElement(new GuiButton(_scene, attrs, ids));
	else if (type == "PICTURE")
		addGuiElement(new GuiPicture(_scene, attrs, ids));
	else if (type == "PROGRESSBAR")
		addGuiElement(new GuiProgressBar(_scene, attrs, ids));
	else if (type == "TEXT")
		addGuiElement(new GuiText(_scene, attrs, ids));
	else if (type == "TEXTBUTTON")
		addGuiElement(new GuiTextButton(_scene, attrs, ids));
	else if (type == "SLIDER")
		addGuiElement(new GuiSlider(_scene, attrs, ids));
	else if (type == "CHECKBOX")
		addGuiElement(new GuiCheckbox(_scene, attrs, ids));
	else
		debugC(2, kDebugXML, "GUI element %s (%s) not implemented", type.c_str(), attrs.getValOrDefault("id").c_str());
}

void GuiManager::addGuiElement(GuiElement *element) {
	if (_elements.find(element->_id) == _elements.end())
		_elements[element->_id] = element;
	_renderables.push_back(element);
}

GuiElement *GuiManager::getElement(const Common::String &id) const {
	auto it = _elements.find(id);
	return it == _elements.end() ? nullptr : it->second;
}

void GuiManager::removeElement(GuiElement *element) {
	_elements.erase(element->_id);
	for (uint i = 0; i < _renderables.size(); ++i) {
		if (_renderables[i] == element) {
			_renderables.remove_at(i);
			break;
		}
	}
}

void GuiManager::load(GameProject &project) {
	for (const auto &entry : _elements)
		entry.second->load(project);
	sortRenderables();
}

void GuiManager::sortRenderables() {
	// Equal z values retain their XML order.
	for (uint i = 1; i < _renderables.size(); ++i) {
		for (uint j = i; j && _renderables[j - 1]->_z < _renderables[j]->_z; --j)
			SWAP(_renderables[j - 1], _renderables[j]);
	}
}

// CGuiManager::Render (1007EE): the scroll of the scene goes to every element
void GuiManager::render(Graphics::ManagedSurface &target, const Vector2 &scroll) {
	sortRenderables();
	for (GuiElement *element : _renderables)
		element->render(target, scroll);
}

bool GuiManager::onMouseMove(Common::Point pos) {
	for (uint i = _renderables.size(); i > 0; --i) {
		if (_renderables[i - 1]->onMouseMove(pos)) {
			while (--i)
				_renderables[i - 1]->_selected = false;
			return true;
		}
	}
	return false;
}

bool GuiManager::dispatchMouse(MouseHandler handler, Common::Point pos) {
	for (uint i = _renderables.size(); i > 0; --i) {
		if ((_renderables[i - 1]->*handler)(pos))
			return true;
	}
	return false;
}

bool GuiManager::onMouseLKeyDown(Common::Point pos) {
	return dispatchMouse(&GuiElement::onMouseLKeyDown, pos);
}

bool GuiManager::onMouseLKeyUp(Common::Point pos) {
	return dispatchMouse(&GuiElement::onMouseLKeyUp, pos);
}

bool GuiManager::onMouseRKeyDown(Common::Point pos) {
	return dispatchMouse(&GuiElement::onMouseRKeyDown, pos);
}

bool GuiManager::onMouseRKeyUp(Common::Point pos) {
	return dispatchMouse(&GuiElement::onMouseRKeyUp, pos);
}

void GuiManager::onKeyDown(uint32 key) {
	for (const auto &entry : _elements)
		entry.second->onKeyDown(key);
}

void GuiManager::onKeyUp(uint32 key) {
	for (const auto &entry : _elements)
		entry.second->onKeyUp(key);
}

void GuiManager::onChar(uint16 ch) {
	for (const auto &entry : _elements)
		entry.second->onChar(ch);
}

void GuiManager::unload() {
	for (const auto &entry : _elements)
		entry.second->unload();
}

// CGuiManager::Load (100558)
uint GuiManager::loadTextures() {
	uint size = 0;
	for (const auto &entry : _elements)
		size += entry.second->loadTexture();
	return size;
}

// CGuiManager::Unload (100580)
uint GuiManager::unloadTextures() {
	uint size = 0;
	for (const auto &entry : _elements)
		size += entry.second->unloadTexture();
	return size;
}

bool GuiManager::update(uint32 elapsed) {
	bool changed = false;
	for (const auto &entry : _elements)
		changed |= entry.second->update(elapsed);
	return changed;
}

bool GuiManager::hit(Common::Point pos) const {
	for (const auto &entry : _elements) {
		if (entry.second->hit(pos))
			return true;
	}
	return false;
}

int GuiManager::getCursorType(Common::Point pos) const {
	int cursor = -1;
	for (const auto &entry : _elements) {
		const GuiElement &e = *entry.second;
		if (e._visible && e._selected && e.hit(pos))
			cursor = MAX(cursor, e._cursor);
	}
	return cursor;
}

bool GuiManager::isCursorObjectRender(Common::Point pos) const {
	for (const auto &entry : _elements) {
		const GuiElement &e = *entry.second;
		if (e._visible && e._selected && e.hit(pos))
			return false;
	}
	return true;
}

void GuiManager::deselectAll() {
	for (const auto &entry : _elements)
		entry.second->_selected = false;
}

void GuiManager::unpressAll() {
	for (const auto &entry : _elements)
		entry.second->_pressed = false;
}

void GuiManager::onHide() {
	deselectAll();
	unpressAll();
}

} // End of namespace NGI
