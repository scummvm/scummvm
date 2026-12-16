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
#include "ngi/input.h"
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

// fitTo of CGuiElement (101C44), CGuiPicture (102220), CGuiButton (102470): +8+24 and +12+28
static void applyFitTo(const XmlNode &node, float &x, float &y) {
	const float marginX = g_ngi->_render._marginX + g_ngi->_render._offsetX;
	const float marginY = g_ngi->_render._marginY + g_ngi->_render._offsetY;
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

// CRender::DrawTexQuad takes floats: a quad starts at the first pixel centre on or inside it
static Common::Point pixelPos(float x, float y) {
	return Common::Point(static_cast<int>(ceilf(x - 0.5f)), static_cast<int>(ceilf(y - 0.5f)));
}

static Vector2 textureSize(const Texture *texture) {
	const Dims dims = texture->getDimensions();
	return Vector2{ static_cast<float>(dims.x), static_cast<float>(dims.y) };
}

// CRender::CreateTexture of the path of a picture (CGuiPicture 102220, CGuiButton 102470)
static Texture *textureOf(const PictureObject *picture) {
	return picture ? createTexture(picture->_picture->getFileName()) : nullptr;
}

// CGuiElement::CGuiElement (101C44)
GuiElement::GuiElement(Scene &scene, const XmlNode &node) :
		_scene(scene) {
	_pos.x = node.attrFloat("x", 0.0f);
	_pos.y = node.attrFloat("y", 0.0f);
	_z = node.attrFloat("z", 0.0f);
	_size.x = node.attrFloat("w", 0.0f);
	_size.y = node.attrFloat("h", 0.0f);
	applyFitTo(node, _pos.x, _pos.y);
	_hitAlpha = node.attrInt("hitAlpha", 128);
	_cursor = 1;
	if (node.checkAttr("cursor"))
		_cursor = node.attrInt("cursor", 0);
	_id = node.attrStr("id", "error");
	setActive(node.attrBool("active", true));
	setVisible(node.attrBool("visible", false));
	_filter = node.attrInt("filter", 0);
	_scrolling = node.attrBool("scrolling", false);
}

GuiElement::GuiElement(Scene &scene) :
		_scene(scene) {
	_id = "error";
	_cursor = 1;
	_z = 0;
	setActive(false);
	setVisible(false);
	_scrolling = false;
}

Vector2 GuiElement::screenPos(const Vector2 &scroll) const {
	return _scrolling ? Vector2{ _pos.x - scroll.x, _pos.y - scroll.y } : _pos;
}

// CGuiPicture::CGuiPicture (102220)
GuiPicture::GuiPicture(Scene &scene, const XmlNode &node) :
		GuiElement(scene, node) {
	const int sceneId = sourceSceneId(scene, node);
	const PictureObject *picture = findPicture(sceneId, attrId(node, "texture"));
	_texture = textureOf(picture);
	_pos.x = node.attrFloat("x", picture ? picture->_x : 0.0f);
	_pos.y = node.attrFloat("y", picture ? picture->_y : 0.0f);
	applyFitTo(node, _pos.x, _pos.y);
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
	_size = textureSize(_texture);
	return size;
}

uint GuiPicture::unloadTexture() {
	return _texture ? _texture->unloadTexture() : 0;
}

// CGuiPicture::Render (101072)
void GuiPicture::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (isVisible() && _texture) {
		const Vector2 pos = screenPos(scroll);
		_texture->blitTo(target, pixelPos(pos.x, pos.y));
	}
}

// CGuiPicture::SetTexture (1017C0): only CGuiTextButton::Load calls the slot, on a button
void GuiPicture::setTexture(uint pictureId) {
	const PictureObject *picture = _scene.findPictureObjectById(pictureId, 0);
	unloadTexture();
	_texture = textureOf(picture);
	loadTexture();
}

// CGuiPicture::SetTexture (10180A): no caller in the original
void GuiPicture::setTexture(uint sceneId, uint pictureId) {
	const PictureObject *picture = findPicture(sceneId, pictureId);
	unloadTexture();
	_texture = textureOf(picture);
	loadTexture();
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
			_pos.x = _vis->_x;
		if (!node.checkAttr("y"))
			_pos.y = _vis->_y;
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

void GuiProgressBar::render(Graphics::ManagedSurface &, const Vector2 &scroll) const {
	if (!isVisible() || !_vis || !_vis->_picture)
		return;

	// the picture moves to the element: one part, a shift by the middle one, the other part
	const float x = _vis->_x;
	const float y = _vis->_y;
	const Vector2 windowStart = _vis->getWindowStart();
	const Vector2 windowEnd = _vis->getWindowEnd();
	_vis->_x = _pos.x;
	_vis->_y = _pos.y;
	const float viewX = _scrolling ? scroll.x : 0.0f;
	const float viewY = _scrolling ? scroll.y : 0.0f;

	const float start = _fraction * _center;
	const float end = 1.0f - _fraction * (1.0f - _center);
	if (_horizontal) {
		if (_lowBegin) {
			_vis->setWindow(0.0f, 0.0f, start, 1.0f);
			_vis->renderScrolled(viewX, viewY);
			_vis->setWindow(start, 0.0f, end, 1.0f);
			const float cut = _vis->getSizeF().x;
			_vis->setWindow(end, 0.0f, 1.0f, 1.0f);
			_vis->renderScrolled(viewX + cut, viewY);
		} else {
			_vis->setWindow(end, 0.0f, 1.0f, 1.0f);
			_vis->renderScrolled(viewX, viewY);
			_vis->setWindow(start, 0.0f, end, 1.0f);
			const float cut = _vis->getSizeF().x;
			_vis->setWindow(0.0f, 0.0f, start, 1.0f);
			_vis->renderScrolled(viewX - cut, viewY);
		}
	} else {
		if (!_lowBegin) {
			_vis->setWindow(0.0f, 0.0f, 1.0f, start);
			_vis->renderScrolled(viewX, viewY);
			_vis->setWindow(0.0f, start, 1.0f, end);
			const float cut = _vis->getSizeF().y;
			_vis->setWindow(0.0f, end, 1.0f, 1.0f);
			_vis->renderScrolled(viewX, viewY + cut);
		} else {
			_vis->setWindow(0.0f, end, 1.0f, 1.0f);
			_vis->renderScrolled(viewX, viewY);
			_vis->setWindow(0.0f, start, 1.0f, end);
			const float cut = _vis->getSizeF().y;
			_vis->setWindow(0.0f, 0.0f, 1.0f, start);
			_vis->renderScrolled(viewX, viewY - cut);
		}
	}

	_vis->setWindow(windowStart.x, windowStart.y, windowEnd.x, windowEnd.y);
	_vis->_x = x;
	_vis->_y = y;
}

// CGuiButton::CGuiButton (102470)
GuiButton::GuiButton(Scene &scene, const XmlNode &node) :
		GuiElement(scene, node) {
	const int sceneId = sourceSceneId(scene, node);
	const int textureId = attrId(node, "texture");
	const int pressedId = attrId(node, "tex_pressed");
	const int selectedId = attrId(node, "tex_selected");
	const int disabledId = attrId(node, "tex_disable");
	const PictureObject *picture = findPicture(sceneId, textureId);
	const PictureObject *pressed = findPicture(sceneId, pressedId);
	const PictureObject *selected = findPicture(sceneId, selectedId);
	const PictureObject *disabled = findPicture(sceneId, disabledId);
	_texture = textureOf(picture);
	_textures[kPressed] = textureOf(pressed);
	_textures[kSelected] = textureOf(selected);
	_textures[kDisabled] = textureOf(disabled);

	_pressSound = optionalId(node, "press");
	_inactiveSound = optionalId(node, "deactive_press");
	_selectSound = optionalId(node, "select");
	_helpPart = optionalId(node, "help");
	if (node.checkAttr("delay"))
		_helpDelay = node.attrInt("delay", 0);

	// the position is the one of the first picture that has an id
	const PictureObject *first = nullptr;
	if (textureId != 0)
		first = picture;
	else if (disabledId != 0)
		first = disabled;
	else if (pressedId != 0)
		first = pressed;
	else if (selectedId != 0)
		first = selected;
	_pos.x = node.attrFloat("x", first ? first->_x : 0.0f);
	_pos.y = node.attrFloat("y", first ? first->_y : 0.0f);
	applyFitTo(node, _pos.x, _pos.y);

	if (selected)
		_offsets[kSelected] = Vector2{ selected->_x - _pos.x, selected->_y - _pos.y };
	if (pressed)
		_offsets[kPressed] = Vector2{ pressed->_x - _pos.x, pressed->_y - _pos.y };

	// help and tk_*: no data of any build has them
	_talkPressed = optionalId(node, "tk_pressed");
	_talkSelected = optionalId(node, "tk_selected");
	_talkSelectedDelay = node.attrInt("tk_selected_delay", 1000);
	if (!strcmp(node.attrStr("offset", ""), "0"))
		_offsets[kPressed] = _offsets[kSelected] = Vector2();
}

// CGuiButton::CGuiButton(BUTTON_INIT) (101858): the position is the one of the first picture
GuiButton::GuiButton(Scene &scene, const GuiButtonInit &init) :
		GuiElement(scene) {
	const int sceneId = scene._sceneId;
	const PictureObject *picture = findPicture(sceneId, init._texture);
	const PictureObject *pressed = findPicture(sceneId, init._pressed);
	const PictureObject *selected = findPicture(sceneId, init._selected);
	const PictureObject *disabled = findPicture(sceneId, init._disabled);
	_texture = textureOf(picture);
	_textures[kPressed] = textureOf(pressed);
	_textures[kSelected] = textureOf(selected);
	_textures[kDisabled] = textureOf(disabled);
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
		first = picture;
	else if (init._disabled != 0)
		first = disabled;
	else if (init._pressed != 0)
		first = pressed;
	else if (init._selected != 0)
		first = selected;
	_pos = first ? Vector2{ first->_x, first->_y } : Vector2();

	if (selected)
		_offsets[kSelected] = Vector2{ selected->_x - _pos.x, selected->_y - _pos.y };
	if (pressed)
		_offsets[kPressed] = Vector2{ pressed->_x - _pos.x, pressed->_y - _pos.y };
}

// CGuiButton::~CGuiButton (1011F4)
GuiButton::~GuiButton() {
	GuiButton::unloadTexture();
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
	_size = sized ? textureSize(sized) : Vector2();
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

// CGuiButton::Activate (FFC3C): a move at the scene point of the cursor, with no scroll
void GuiButton::activate() {
	GuiElement::activate();
	const CursorController *cursor = g_ngi->_inputController;
	onMouseMove(0, cursor->_hotSceneX, cursor->_hotSceneY, 0.0f, 0.0f);
}

void GuiButton::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (!isVisible())
		return;
	const int state = !isActive() ? kDisabled : isPressed() ? kPressed : isSelected() ? kSelected : kNumStates;
	const Vector2 pos = screenPos(scroll);
	if (state != kNumStates && _textures[state])
		_textures[state]->blitTo(target, pixelPos(pos.x + _offsets[state].x, pos.y + _offsets[state].y));
	else if (_texture)
		_texture->blitTo(target, pixelPos(pos.x, pos.y));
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
	_align = BitmapFont::kAlignLeft;
	_verticalAlign = BitmapFont::kVerticalTop;
	_separate = true;
}

void GuiText::relocalize() {
	const bool whole = _shownText == _text;
	_text = g_ngi->retranslate(_text);
	_shownText = whole ? _text : g_ngi->retranslate(_shownText);
}

void GuiTextButton::relocalize() {
	for (Line &line : _lines)
		line.text = g_ngi->retranslate(line.text);
}

void GuiManager::relocalize() {
	for (auto &element : _elements)
		element.second->relocalize();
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
		return _font->getWrappedTextSize(_text, _size.x);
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
			if (width <= _size.x)
				break;
			_shownText.deleteLastChar();
		}
	}
	return width;
}

void GuiText::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (!isVisible() || !_font)
		return;
	const Vector2 pos = screenPos(scroll);
	if (_separate)
		_font->print(target, _shownText, pos.x, pos.y, _size.x, _size.y, _align, _verticalAlign, _color, _z);
	else
		_font->printAligned(target, _shownText, pos.x, pos.y, _align, _size.x, _color, _z);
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

// CGuiTextButton::Load (101170): SetTexture (no-op here), then CGuiButton::Load
uint GuiTextButton::loadTexture() {
	setTexture(_textureId);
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
	_size = textureSize(_texture);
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
	if (!isVisible() || !_font)
		return;
	for (uint i = 0; i < _lines.size(); ++i) {
		float x = _size.x * 0.5f + _pos.x;
		float y = _lines[i].y == -1 ? (static_cast<float>(i + 1) * _size.y) / static_cast<float>(_lines.size() + 1) : static_cast<float>(_lines[i].y);
		y += _pos.y;
		if (_scrolling) {
			x -= scroll.x;
			y -= scroll.y;
		}
		_font->printAligned(target, _lines[i].text, x, y, _align, 0, _color, 0);
	}
}

// CGuiButton::Hit (FF97A)
bool GuiButton::hit(float x, float y, float scrollX, float scrollY) const {
	if (!_scrolling) {
		x -= scrollX;
		y -= scrollY;
	}
	if (!isVisible())
		return false;
	const float localX = x - _pos.x;
	if (!(localX > 0.0f))
		return false;
	const float localY = y - _pos.y;
	if (!(localY > 0.0f))
		return false;
	return localX < _size.x && localY < _size.y;
}

// CGuiButton::Update (102BC0)
bool GuiButton::update(uint32 elapsed) {
	if (!_scene.isQueuesProcessed(false) && !_scene.isTalked(0) && isSelected() && isActive() && !_helpShown && _helpPart) {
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
bool GuiButton::onMouseMove(uint32 id, float x, float y, float scrollX, float scrollY) {
	const bool inside = hit(x, y, scrollX, scrollY);
	if (!inside) {
		if (isActive()) {
			if (isSelected())
				_scene.onGuiEvent(_id, "deselect");
		} else if (isSelected()) {
			_scene.onGuiEvent(_id, "deselect_unactive");
		}
		_helpShown = false;
		setSelected(false);
		return false;
	}
	if (isActive()) {
		if (!isSelected()) {
			if (_selectSound && !g_ngi->_soundManager.isPlayed(_selectSound, 0))
				g_ngi->_soundManager.play(_selectSound, 0, -1.0f, -1.0f, 0);
			_scene.onGuiEvent(_id, "select");
			_talkTimer = _talkSelectedDelay;
		}
	} else if (!isSelected()) {
		_scene.onGuiEvent(_id, "select_unactive");
		_talkTimer = _talkSelectedDelay;
	}
	setSelected(true);
	return isActive();
}

// CGuiButton::OnMouseLKeyDown (102EAC)
bool GuiButton::onMouseLKeyDown(uint32 id, float x, float y, float scrollX, float scrollY) {
	if (!isSelected() || !isVisible())
		return false;
	if (!isActive()) {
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
	setPressed(true);
	if (_talkPressed) {
		Scene *current = g_ngi->getCurrentScene();
		if (current->isTalked(_talkSelected) || _talkSelected == 0 || !current->isTalked(0))
			current->dialogSay(_talkPressed);
	}
	return true;
}

// CGuiButton::OnMouseLKeyUp (FFC90)
bool GuiButton::onMouseLKeyUp(uint32 id, float x, float y, float scrollX, float scrollY) {
	bool handled = isVisible() && isSelected() && isActive();
	if (isVisible() && isSelected()) {
		if (isActive())
			setSelected(false);
		_scene.onGuiEvent(_id, handled ? "unpress" : "unpress_unactive");
	}
	setPressed(false);
	return handled;
}

// CGuiSlider::CGuiSlider (101EC4)
GuiSlider::GuiSlider(Scene &scene, const XmlNode &node) :
		GuiElement(scene, node) {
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
	_size = textureSize(_texture);
	return size;
}

uint GuiSlider::unloadTexture() {
	return _texture ? _texture->unloadTexture() : 0;
}

// CGuiSlider::Render (101512)
void GuiSlider::render(Graphics::ManagedSurface &target, const Vector2 &scroll) const {
	if (!isVisible() || !_texture)
		return;
	const Vector2 pos = screenPos(scroll);
	_texture->blitTo(target, pixelPos(pos.x, pos.y));
}

// CGuiSlider::Hit (FFDC4): the knob is hit where its texture is opaque enough
bool GuiSlider::hit(float x, float y, float scrollX, float scrollY) const {
	if (!_scrolling) {
		x -= scrollX;
		y -= scrollY;
	}
	if (!isVisible())
		return false;
	const float localX = x - _pos.x;
	if (!(localX > 0.0f))
		return false;
	const float localY = y - _pos.y;
	if (!(localY > 0.0f))
		return false;
	if (!_texture)
		return false;
	return _texture->hitAlpha(localX, localY, static_cast<uint>(_hitAlpha));
}

// CGuiSlider::Move (100988)
void GuiSlider::move(float x, float y) {
	if (!isSelected())
		return;
	_pos.x = x - _pressOffsetX;
	_pos.y = y - _pressOffsetY;
	if (_pos.x < _startX)
		_pos.x = _startX;
	else if (_pos.x > _endX)
		_pos.x = _endX;
	if (_pos.y < _startY)
		_pos.y = _startY;
	else if (_pos.y > _endY)
		_pos.y = _endY;
	_scene.onGuiEvent(_id, "slider_move");
}

// CGuiSlider::OnMouseMove (1030A0)
bool GuiSlider::onMouseMove(uint32 id, float x, float y, float scrollX, float scrollY) {
	if (!isActive())
		return false;
	if (isPressed())
		move(x, y);
	const bool inside = hit(x, y, scrollX, scrollY);
	if (inside) {
		if (!isSelected() && _selectSound)
			g_ngi->_soundManager.play(_selectSound, 0, -1.0f, -1.0f, 0);
		setSelected(true);
	} else if (!isPressed()) {
		setSelected(false);
	}
	return inside;
}

// CGuiSlider::OnMouseLKeyDown (103004)
bool GuiSlider::onMouseLKeyDown(uint32 id, float x, float y, float scrollX, float scrollY) {
	if (!isSelected())
		return false;
	if (_pressSound)
		g_ngi->_soundManager.play(_pressSound, 0, -1.0f, -1.0f, 0);
	_scene.onGuiEvent(_id, "press");
	_pressOffsetX = x - _pos.x;
	_pressOffsetY = y - _pos.y;
	setPressed(true);
	return true;
}

// CGuiSlider::OnMouseLKeyUp (FFD58)
bool GuiSlider::onMouseLKeyUp(uint32 id, float x, float y, float scrollX, float scrollY) {
	if (!isPressed())
		return false;
	_scene.onGuiEvent(_id, "unpress");
	_pressOffsetX = 0;
	_pressOffsetY = 0;
	setPressed(false);
	return true;
}

// CGuiSlider::SetY (FF940)
void GuiSlider::setY(float y) {
	_pos.y = y;
	_startY = y;
	_endY = y;
}

// CGuiSlider::SetPos (100A38)
void GuiSlider::setPos(float pos) {
	_pos.x = _startX + pos * (_endX - _startX);
	_pos.y = _startY + pos * (_endY - _startY);
}

// CGuiSlider::GetPos (100A78)
float GuiSlider::getPos() const {
	const float lineX = _endX - _startX;
	const float lineY = _endY - _startY;
	const float length = (float)sqrt((double)(lineX * lineX + lineY * lineY));
	const float knobX = _startX - _pos.x;
	const float knobY = _startY - _pos.y;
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
	if (!isVisible())
		return;
	const Vector2 origin = screenPos(scroll);
	const Common::Point pos = pixelPos(origin.x, origin.y);
	if (_textures[kDisabled])
		_textures[kDisabled]->blitTo(target, pos);
	Texture *state = _checked ? _textures[kPressed] : _texture;
	if (state)
		state->blitTo(target, pos);
}

// CGuiCheckbox::Hit (100384)
bool GuiCheckbox::hit(float x, float y, float scrollX, float scrollY) const {
	if (!_scrolling) {
		x -= scrollX;
		y -= scrollY;
	}
	const float localX = x - _pos.x;
	if (!(localX > 0.0f))
		return false;
	const float localY = y - _pos.y;
	if (!(localY > 0.0f))
		return false;
	if (!(localX < _size.x && localY < _size.y))
		return false;
	return isVisible();
}

// CGuiCheckbox::OnMouseLKeyUp (103110)
bool GuiCheckbox::onMouseLKeyUp(uint32 id, float x, float y, float scrollX, float scrollY) {
	if (!isSelected() || !isVisible() || !isActive())
		return false;
	const bool wasChecked = _checked;
	_checked = !_checked;
	if (!wasChecked && _checkSound)
		g_ngi->_soundManager.play(_checkSound, 0, -1.0f, -1.0f, 0);
	// the original plays the check sound again, not the uncheck one
	if (!_checked && _uncheckSound)
		g_ngi->_soundManager.play(_checkSound, 0, -1.0f, -1.0f, 0);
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

// CGuiManager::~CGuiManager (103A60)
GuiManager::~GuiManager() {
	for (const auto &entry : _elements)
		delete entry.second;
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

// CGuiManager::SortRenderables (1004F8): a bubble sort, the largest z first
void GuiManager::sortRenderables() {
	bool swapped;
	do {
		swapped = false;
		for (uint i = 1; i < _renderables.size(); ++i) {
			if (_renderables[i - 1]->getZ() < _renderables[i]->getZ()) {
				SWAP(_renderables[i - 1], _renderables[i]);
				swapped = true;
			}
		}
	} while (swapped);
}

// CGuiManager::Render (1007EE): the scroll of the scene goes to every element
void GuiManager::render(Graphics::ManagedSurface &target, const Vector2 &scroll) {
	sortRenderables();
	for (GuiElement *element : _renderables)
		element->render(target, scroll);
}

// CGuiManager::OnMouseMove (100760): the elements below the one that is hit are deselected
bool GuiManager::onMouseMove(uint32 id, float x, float y, float scrollX, float scrollY) {
	for (uint i = _renderables.size(); i > 0; --i) {
		if (_renderables[i - 1]->onMouseMove(id, x, y, scrollX, scrollY)) {
			while (--i)
				_renderables[i - 1]->deselect();
			return true;
		}
	}
	return false;
}

bool GuiManager::dispatchMouse(MouseHandler handler, uint32 id, float x, float y, float scrollX, float scrollY) {
	for (uint i = _renderables.size(); i > 0; --i) {
		if ((_renderables[i - 1]->*handler)(id, x, y, scrollX, scrollY))
			return true;
	}
	return false;
}

bool GuiManager::onMouseLKeyDown(uint32 id, float x, float y, float scrollX, float scrollY) {
	return dispatchMouse(&GuiElement::onMouseLKeyDown, id, x, y, scrollX, scrollY);
}

bool GuiManager::onMouseLKeyUp(uint32 id, float x, float y, float scrollX, float scrollY) {
	return dispatchMouse(&GuiElement::onMouseLKeyUp, id, x, y, scrollX, scrollY);
}

bool GuiManager::onMouseRKeyDown(uint32 id, float x, float y, float scrollX, float scrollY) {
	return dispatchMouse(&GuiElement::onMouseRKeyDown, id, x, y, scrollX, scrollY);
}

bool GuiManager::onMouseRKeyUp(uint32 id, float x, float y, float scrollX, float scrollY) {
	return dispatchMouse(&GuiElement::onMouseRKeyUp, id, x, y, scrollX, scrollY);
}

void GuiManager::onKeyDown(uint32 key) {
	for (const auto &entry : _elements)
		entry.second->onKeyDown(key);
}

void GuiManager::onKeyUp(uint32 key) {
	for (const auto &entry : _elements)
		entry.second->onKeyUp(key);
}

void GuiManager::onChar(char ch) {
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

// CGuiManager::Hit (100948)
bool GuiManager::hit(float x, float y, float scrollX, float scrollY) const {
	for (const auto &entry : _elements) {
		if (entry.second->hit(x, y, scrollX, scrollY))
			return true;
	}
	return false;
}

// CGuiManager::GetCursorType (10081E)
int GuiManager::getCursorType(float x, float y, float scrollX, float scrollY) const {
	int cursor = -1;
	for (const auto &entry : _elements) {
		const GuiElement &e = *entry.second;
		if (e.isSelected() && e.isVisible() && e.hit(x, y, scrollX, scrollY))
			cursor = MAX(cursor, e._cursor);
	}
	return cursor;
}

// CGuiManager::IsCursorObjectRender (100894)
bool GuiManager::isCursorObjectRender(float x, float y, float scrollX, float scrollY) const {
	for (const auto &entry : _elements) {
		const GuiElement &e = *entry.second;
		if (e.isSelected() && e.isVisible() && e.hit(x, y, scrollX, scrollY))
			return false;
	}
	return true;
}

void GuiManager::deselectAll() {
	for (const auto &entry : _elements)
		entry.second->deselect();
}

void GuiManager::unpressAll() {
	for (const auto &entry : _elements)
		entry.second->unpress();
}

void GuiManager::onHide() {
	deselectAll();
	unpressAll();
}

} // End of namespace NGI
