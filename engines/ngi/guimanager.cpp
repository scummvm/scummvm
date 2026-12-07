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
#include "ngi/guitextfield.h"
#include "ngi/ngi.h"
#include "ngi/inventory.h"
#include "ngi/pathmanager.h"
#include "ngi/scene.h"

namespace NGI {

// CIDList::FindId of an attribute (0 and a log line for an unknown name)
static int attrId(const XmlNode &node, const char *key) {
	return static_cast<int>(g_ngi->_gameProject->_objectIds.find(node.attrStr(key, "")));
}

// the id of an attribute that is only read when it is there (the sounds), else 0
static int optionalId(const XmlNode &node, const char *key) {
	return node.checkAttr(key) ? attrId(node, key) : 0;
}

// the scene of the "scene" attribute, else the scene of the element
static int sourceSceneId(const Scene &scene, const XmlNode &node) {
	return node.checkAttr("scene") ? attrId(node, "scene") : scene._sceneId;
}

// fitTo of CGuiElement (101C44), CGuiPicture (102220), CGuiButton (102470), no vertical margin
static void applyFitTo(const XmlNode &node, float &x, float &y) {
	const float marginX = static_cast<float>(g_ngi->_wideOfs);
	const float marginY = 0.0f;
	Common::StringTokenizer fitTo(node.attrStr("fitTo", ""), " ");
	while (!fitTo.empty()) {
		const Common::String side = fitTo.nextToken();
		if (side == "left")
			x = x - marginX;
		if (side == "right")
			x = x + marginX;
		if (side == "top")
			y = y - marginY;
		if (side == "bottom")
			y = y + marginY;
	}
}

// FindPicture (F7A2C); the scene that is being made is not registered yet
PictureObject *GuiElement::findPicture(int sceneId, int pictureId) const {
	Scene *source = sceneId == _scene._sceneId ? &_scene : g_ngi->findScene(sceneId);
	return source ? source->findPictureObjectById(pictureId, 0) : nullptr;
}

// CRender::CreateTexture of the path of a picture (CGuiPicture 102220, CGuiButton 102470)
static Texture *textureOf(const PictureObject *picture) {
	return picture ? createTexture(picture->_picture->getFileName()) : nullptr;
}

// CGuiElement::CGuiElement (101C44)
GuiElement::GuiElement(Scene &scene, const XmlNode &node) :
		_scene(scene) {
	float x = node.attrFloat("x", 0.0f);
	float y = node.attrFloat("y", 0.0f);
	_z = static_cast<int>(node.attrFloat("z", 0.0f));
	_size = Common::Point(static_cast<int>(node.attrFloat("w", 0.0f)), static_cast<int>(node.attrFloat("h", 0.0f)));
	applyFitTo(node, x, y);
	_pos = Common::Point(static_cast<int>(x), static_cast<int>(y));
	_hitAlpha = node.attrInt("hitAlpha", 128);
	_cursor = 1;
	if (node.checkAttr("cursor"))
		_cursor = node.attrInt("cursor", 0);
	_id = node.attrStr("id", "error");
	_active = node.attrBool("active", true);
	_visible = node.attrBool("visible", false);
	_filter = node.attrInt("filter", 0);
	_scrolling = node.attrBool("scrolling", false);
}

GuiElement::GuiElement(Scene &scene) :
		_scene(scene) {
	_id = "error";
	_cursor = 1;
	_z = 0;
	_active = false;
	_visible = false;
	_scrolling = false;
}

Common::Point GuiElement::screenPos() const {
	return screenPos(Vector2{ _scene._x, _scene._y });
}

Common::Point GuiElement::screenPos(const Vector2 &scroll) const {
	return _scrolling ? _pos - Common::Point(static_cast<int>(scroll.x), static_cast<int>(scroll.y)) : _pos;
}

// CGuiPicture::CGuiPicture (102220)
GuiPicture::GuiPicture(Scene &scene, const XmlNode &node) :
		GuiElement(scene, node) {
	const int sceneId = sourceSceneId(scene, node);
	const PictureObject *picture = findPicture(sceneId, attrId(node, "texture"));
	_texture = textureOf(picture);
	float x = node.attrFloat("x", picture ? picture->_x : 0.0f);
	float y = node.attrFloat("y", picture ? picture->_y : 0.0f);
	applyFitTo(node, x, y);
	_pos = Common::Point(static_cast<int>(x), static_cast<int>(y));
}

// CGuiPicture::~CGuiPicture (101034)
GuiPicture::~GuiPicture() {
	GuiPicture::unloadTexture();
}

// CGuiPicture::Load and Unload: the size of the element is the one of the texture that was loaded
uint GuiPicture::loadTexture() {
	if (!_texture)
		return 0;
	const uint size = _texture->loadTexture();
	_size = _texture->getDimensions();
	return size;
}

uint GuiPicture::unloadTexture() {
	return _texture ? _texture->unloadTexture() : 0;
}

void GuiPicture::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (_visible && _texture)
		_texture->blitTo(target, screenPos(scroll));
}

// CGuiProgressBar::CGuiProgressBar (1020C8)
GuiProgressBar::GuiProgressBar(Scene &scene, const XmlNode &node) :
		GuiElement(scene, node) {
	Scene *source = &scene;
	if (*node.attrStr("scene", "") != '\0') {
		const int sceneId = attrId(node, "scene");
		if (sceneId != scene._sceneId)
			source = g_ngi->findScene(sceneId);
	}
	_vis = source ? source->findPictureObjectById(attrId(node, "vis"), 0) : nullptr;
	_fraction = node.attrFloat("perc", 1.0f);
	_center = node.attrFloat("cent", 0.5f);
	_horizontal = node.attrBool("horiz", true);
	_lowBegin = node.attrBool("lb", true);
	if (_vis) {
		if (!node.checkAttr("x"))
			_pos.x = static_cast<int>(_vis->_x);
		if (!node.checkAttr("y"))
			_pos.y = static_cast<int>(_vis->_y);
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

// CGuiButton::CGuiButton (102470)
GuiButton::GuiButton(Scene &scene, const XmlNode &node) :
		GuiElement(scene, node) {
	const int sceneId = sourceSceneId(scene, node);
	const int textureId = attrId(node, "texture");
	const int pressedId = attrId(node, "tex_pressed");
	const int selectedId = attrId(node, "tex_selected");
	const int disabledId = attrId(node, "tex_disable");
	_picture = findPicture(sceneId, textureId);
	_pictures[kPressed] = findPicture(sceneId, pressedId);
	_pictures[kSelected] = findPicture(sceneId, selectedId);
	_pictures[kDisabled] = findPicture(sceneId, disabledId);
	_texture = textureOf(_picture);
	_textures[kPressed] = textureOf(_pictures[kPressed]);
	_textures[kSelected] = textureOf(_pictures[kSelected]);
	_textures[kDisabled] = textureOf(_pictures[kDisabled]);

	_pressSound = optionalId(node, "press");
	_inactiveSound = optionalId(node, "deactive_press");
	_selectSound = optionalId(node, "select");
	_helpPart = optionalId(node, "help");
	if (node.checkAttr("delay"))
		_helpDelay = node.attrInt("delay", 0);

	// the position is the one of the first picture that has an id
	const PictureObject *first = nullptr;
	if (textureId != 0)
		first = _picture;
	else if (disabledId != 0)
		first = _pictures[kDisabled];
	else if (pressedId != 0)
		first = _pictures[kPressed];
	else if (selectedId != 0)
		first = _pictures[kSelected];
	float x = node.attrFloat("x", first ? first->_x : 0.0f);
	float y = node.attrFloat("y", first ? first->_y : 0.0f);
	applyFitTo(node, x, y);
	_pos = Common::Point(static_cast<int>(x), static_cast<int>(y));

	const PictureObject *selected = _pictures[kSelected];
	if (selected)
		_offsets[kSelected] = Common::Point(static_cast<int>(selected->_x - x), static_cast<int>(selected->_y - y));
	const PictureObject *pressed = _pictures[kPressed];
	if (pressed)
		_offsets[kPressed] = Common::Point(static_cast<int>(pressed->_x - x), static_cast<int>(pressed->_y - y));

	_talkPressed = optionalId(node, "tk_pressed");
	_talkSelected = optionalId(node, "tk_selected");
	_talkSelectedDelay = node.attrInt("tk_selected_delay", 1000);
	if (!strcmp(node.attrStr("offset", ""), "0"))
		_offsets[kPressed] = _offsets[kSelected] = Common::Point();
	if (_helpPart || _talkPressed || _talkSelected)
		warning("STUB/untested: CGuiButton help and talk keys (help, tk_pressed, tk_selected: no data has them) (%s)", _id.c_str());
}

// CGuiButton::CGuiButton(BUTTON_INIT) (101858): the position is the one of the first picture
GuiButton::GuiButton(Scene &scene, const GuiButtonInit &init) :
		GuiElement(scene) {
	const int sceneId = scene._sceneId;
	_picture = findPicture(sceneId, init._texture);
	_pictures[kPressed] = findPicture(sceneId, init._pressed);
	_pictures[kSelected] = findPicture(sceneId, init._selected);
	_pictures[kDisabled] = findPicture(sceneId, init._disabled);
	_texture = textureOf(_picture);
	_textures[kPressed] = textureOf(_pictures[kPressed]);
	_textures[kSelected] = textureOf(_pictures[kSelected]);
	_textures[kDisabled] = textureOf(_pictures[kDisabled]);
	_pressSound = init._pressSound;
	_inactiveSound = init._inactiveSound;
	_selectSound = init._selectSound;
	_helpPart = init._helpPart;
	_helpDelay = init._helpDelay;
	_talkPressed = init._talkPressed;
	_talkSelected = init._talkSelected;
	_talkSelectedDelay = init._talkSelectedDelay;

	const PictureObject *first = nullptr;
	if (init._texture != 0)
		first = _picture;
	else if (init._disabled != 0)
		first = _pictures[kDisabled];
	else if (init._pressed != 0)
		first = _pictures[kPressed];
	else if (init._selected != 0)
		first = _pictures[kSelected];
	_pos = first ? Common::Point(static_cast<int>(first->_x), static_cast<int>(first->_y)) : Common::Point();

	const float x = first ? first->_x : 0.0f;
	const float y = first ? first->_y : 0.0f;
	const PictureObject *selected = _pictures[kSelected];
	if (selected)
		_offsets[kSelected] = Common::Point(static_cast<int>(selected->_x - x), static_cast<int>(selected->_y - y));
	const PictureObject *pressed = _pictures[kPressed];
	if (pressed)
		_offsets[kPressed] = Common::Point(static_cast<int>(pressed->_x - x), static_cast<int>(pressed->_y - y));
}

// CGuiButton::~CGuiButton (1011F4)
GuiButton::~GuiButton() {
	GuiButton::unloadTexture();
}

void GuiButton::unload() {
	GuiElement::unload();
	_picture = nullptr;
	for (PictureObject *&picture : _pictures)
		picture = nullptr;
}

// CGuiButton::Load and Unload (1010F0, 10118A): the textures of the picture and of the states
uint GuiButton::loadTexture() {
	uint size = _texture ? _texture->loadTexture() : 0;
	for (Texture *texture : _textures) {
		if (texture)
			size += texture->loadTexture();
	}
	// the size of the first texture present: picture, disabled, pressed, selected
	const Texture *sized = _texture ? _texture : _textures[kDisabled] ? _textures[kDisabled] : _textures[kPressed] ? _textures[kPressed] : _textures[kSelected];
	_size = sized ? sized->getDimensions() : Common::Point();
	return size;
}

uint GuiButton::unloadTexture() {
	uint size = _texture ? _texture->unloadTexture() : 0;
	for (Texture *texture : _textures) {
		if (texture)
			size += texture->unloadTexture();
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
	if (state != kNumStates && _textures[state])
		_textures[state]->blitTo(target, screenPos(scroll) + _offsets[state]);
	else if (_texture)
		_texture->blitTo(target, screenPos(scroll));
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

// CGuiText::CGuiText (103554)
GuiText::GuiText(Scene &scene, const XmlNode &node) :
		GuiElement(scene, node) {
	_font = g_ngi->getFont(node.attrStr("font", "dlg.xml"));
	GuiText::setText(g_ngi->getText(node.attrStr("text", "")));
	_width = node.attrFloat("w", 0.0f);
	_height = node.attrFloat("h", 0.0f);
	_separate = node.attrBool("separate", false);
	_color = XmlColor();
	const int r = node.attrInt("color_r", -1);
	const int g = node.attrInt("color_g", -1);
	const int b = node.attrInt("color_b", -1);
	const int a = node.attrInt("color_a", 255);
	if (r != -1 && g != -1 && b != -1) {
		_color.r = r / 255.0f;
		_color.g = g / 255.0f;
		_color.b = b / 255.0f;
		_color.a = a / 255.0f;
	}
	if (node.checkAttr("color"))
		_color = node.attrColor("color", _color.r, _color.g, _color.b, _color.a);
	_align = guiAlign(node.attrStr("align", "LEFT"), BitmapFont::kAlignLeft);
	const Common::String vertical = node.attrStr("vertical_align", "TOP");
	_verticalAlign = vertical == "CENTER" ? BitmapFont::kVerticalCenter : vertical == "BOTTOM" ? BitmapFont::kVerticalBottom : BitmapFont::kVerticalTop;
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

// CGuiText::SetText(int) (FFE30) and SetText(float, int) (FFE6C)
void GuiText::setText(int number) {
	_text = Common::String::format("%d", number);
	_shownText = _text;
}

void GuiText::setText(float number, int digits) {
	_text = Common::String::format("%.*f", digits, number);
	_shownText = _text;
}

// CGuiText::GetTextSize (101BEC)
Vector2 GuiText::getTextSize() const {
	Vector2 size;
	size.x = 0;
	size.y = 0;
	if (_text.empty())
		return size;
	if (_separate)
		return _font->getWrappedTextSize(_text, _width);
	_font->getTextSize(_text, size.x, size.y);
	return size;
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

// CGuiTextButton::CGuiTextButton (103B3C)
GuiTextButton::GuiTextButton(Scene &scene, const XmlNode &node) :
		GuiButton(scene, node) {
	_textureId = attrId(node, "texture");
	for (char digit = '0'; digit <= '9'; ++digit) {
		const Common::String key = Common::String("text") + digit;
		if (!node.checkAttr(key.c_str()))
			continue;
		Line line;
		line.text = g_ngi->getText(node.attrStr(key.c_str(), ""));
		line.y = node.attrInt((Common::String("txt") + digit + "_y").c_str(), -1);
		_lines.push_back(line);
	}
	// no font in the XML gives the font of CDebugger
	const Common::String font = node.attrStr("font", "");
	_font = font.empty() ? g_ngi->debugger().getFont() : g_ngi->getFont(font);
	if (node.checkAttr("color"))
		_color = node.attrColor("color", 0.0f, 0.0f, 0.0f, 0.0f);
	_align = guiAlign(node.attrStr("align", "CENTER"), BitmapFont::kAlignCenter);
}

// CGuiTextButton::Load (101170): SetBgr of the texture, then CGuiButton::Load
uint GuiTextButton::loadTexture() {
	setBgr(_textureId);
	return GuiButton::loadTexture();
}

// CGuiTextButton::Unload (1011DA)
uint GuiTextButton::unloadTexture() {
	return _unloads ? GuiButton::unloadTexture() : 0;
}

// CGuiTextButton::SetBgr (102C5C); the scene of the element is always there
uint GuiTextButton::setBgr(int pictureId) {
	if (_textureId == pictureId && _texture)
		return 0;
	unloadTexture();
	_textureId = pictureId;
	if (const PictureObject *picture = _scene.findPictureObjectById(pictureId, 0)) {
		_texture = picture->_picture;
		_unloads = false;
	}
	if (!_texture)
		return 0;
	_size = _texture->getDimensions();
	return _texture->getSizeInMemory();
}

// CGuiTextButton::AddText (103F44) and SetText (103FAC)
void GuiTextButton::addText(const Common::String &id, float y) {
	Line line;
	line.text = g_ngi->getText(id);
	line.y = static_cast<int>(y);
	_lines.push_back(line);
}

void GuiTextButton::setText(const Common::String &id, float y) {
	_lines.clear();
	addText(id, y);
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

// CGuiButton::Update (102BC0)
bool GuiButton::update(uint32 elapsed) {
	if (!_scene.isQueuesProcessed(false) && !_scene.isTalked(0) && _selected && _active && !_helpShown && _helpPart) {
		_helpTimer += elapsed;
		if (static_cast<uint>(_helpDelay) < static_cast<uint>(_helpTimer)) {
			_helpTimer = 0;
			_helpShown = true;
			_scene.dialogSay(_helpPart);
		}
	}
	if (_talkTimer > 0) {
		_talkTimer -= elapsed;
		if (_talkTimer <= 0) {
			_talkTimer = -1;
			if (_talkSelected && !g_ngi->getCurrentScene()->isTalked(0))
				g_ngi->getCurrentScene()->dialogSay(_talkSelected);
		}
	}
	return false;
}

// CGuiButton::OnMouseMove (102D04)
bool GuiButton::onMouseMove(Common::Point pos) {
	const bool inside = hit(pos);
	if (!inside) {
		if (_active) {
			if (_selected)
				_scene.onGuiEvent(_id, "deselect");
		} else if (_selected) {
			_scene.onGuiEvent(_id, "deselect_unactive");
		}
		_helpShown = false;
		_selected = false;
		return false;
	}
	if (_active) {
		if (!_selected) {
			if (_selectSound && !g_ngi->_soundManager.isPlayed(_selectSound, 0))
				g_ngi->_soundManager.play(_selectSound, 0, -1.0f, -1.0f, 0);
			_scene.onGuiEvent(_id, "select");
			_talkTimer = _talkSelectedDelay;
		}
	} else if (!_selected) {
		_scene.onGuiEvent(_id, "select_unactive");
		_talkTimer = _talkSelectedDelay;
	}
	_selected = true;
	return _active;
}

// CGuiButton::OnMouseLKeyDown (102EAC)
bool GuiButton::onMouseLKeyDown(Common::Point pos) {
	if (!_selected || !_visible)
		return false;
	if (!_active) {
		if (_inactiveSound)
			g_ngi->_soundManager.play(_inactiveSound, 0, -1.0f, -1.0f, 0);
		_scene.onGuiEvent(_id, "press_unactive");
		return false;
	}
	_helpTimer = 0;
	_helpShown = false;
	if (_pressSound)
		g_ngi->_soundManager.play(_pressSound, 0, -1.0f, -1.0f, 0);
	if (_helpPart)
		_scene.dialogStop(_helpPart);
	_scene.onGuiEvent(_id, "press");
	_pressed = true;
	if (_talkPressed) {
		Scene *current = g_ngi->getCurrentScene();
		if (current->isTalked(_talkSelected) || _talkSelected == 0 || !current->isTalked(0))
			current->dialogSay(_talkPressed);
	}
	return true;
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
GuiSlider::GuiSlider(Scene &scene, const XmlNode &node) :
		GuiElement(scene, node) {
	_x = static_cast<float>(_pos.x);
	_y = static_cast<float>(_pos.y);
	const int textureId = attrId(node, "texture");
	const int sceneId = sourceSceneId(scene, node);
	_pressSound = optionalId(node, "press");
	_selectSound = optionalId(node, "select");
	_startX = node.attrFloat("startX", 0.0f);
	_startY = node.attrFloat("startY", 0.0f);
	_endX = node.attrFloat("endX", 0.0f);
	_endY = node.attrFloat("endY", 0.0f);
	_texture = nullptr;
	if (textureId)
		_texture = createTexture(PathManager::makePicturePath(sceneId, textureId, false));
}

// CGuiSlider::~CGuiSlider (1014D4)
GuiSlider::~GuiSlider() {
	GuiSlider::unloadTexture();
}

// CGuiSlider::Load (10149E) and Unload (1014C4): the size is the one of the texture
uint GuiSlider::loadTexture() {
	if (!_texture)
		return 0;
	const uint size = _texture->loadTexture();
	_size = _texture->getDimensions();
	return size;
}

uint GuiSlider::unloadTexture() {
	return _texture ? _texture->unloadTexture() : 0;
}

// CGuiSlider::Render (101512)
void GuiSlider::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (!_visible || !_texture)
		return;
	float x = _x;
	float y = _y;
	if (_scrolling) {
		x -= scroll.x;
		y -= scroll.y;
	}
	_texture->blitTo(target, Common::Point((int)floorf(x + 0.5f), (int)floorf(y + 0.5f)));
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
	if (!_texture)
		return false;
	return _texture->hitAlpha(localX, localY, static_cast<uint>(_hitAlpha));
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
GuiCheckbox::GuiCheckbox(Scene &scene, const XmlNode &node) :
		GuiButton(scene, node) {
	_checked = node.attrBool("checked", false);
	_checkSound = optionalId(node, "check");
	_uncheckSound = _checkSound;
	if (node.checkAttr("uncheck"))
		_uncheckSound = attrId(node, "uncheck");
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
	return new GuiButton(_scene, init);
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

// CGuiManager::CGuiManager (1042C0): the first element of an id stays, the list follows the ids
GuiManager::GuiManager(Scene &scene, const XmlNode &node) : _scene(scene) {
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		const Common::String &name = child.name();
		GuiElement *element;
		if (name == "PICTURE")
			element = new GuiPicture(scene, child);
		else if (name == "BUTTON")
			element = new GuiButton(scene, child);
		else if (name == "TEXTBUTTON")
			element = new GuiTextButton(scene, child);
		else if (name == "SLIDER")
			element = new GuiSlider(scene, child);
		else if (name == "TEXT")
			element = new GuiText(scene, child);
		else if (name == "TEXTFIELD")
			element = new GuiTextField(scene, child);
		else if (name == "PROGRESSBAR")
			element = new GuiProgressBar(scene, child);
		else if (name == "CHECKBOX")
			element = new GuiCheckbox(scene, child);
		else
			element = scene.createCustomGui(child);
		if (!element)
			continue;

		if (_elements.find(element->_id) == _elements.end())
			_elements[element->_id] = element;
		else
			delete element;
	}

	for (const auto &entry : _elements)
		_renderables.push_back(entry.second);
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
