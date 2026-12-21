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

#ifndef NGI_INPUT_H
#define NGI_INPUT_H

#include "ngi/render.h"
#include "ngi/vector2.h"

namespace NGI {

class Texture;
class VisibleObject;
class Scene;
class XmlNode;

void setInputDisabled(bool state);

/** CCursor: the archive (Windows) members first, then the XML CURSOR (201509) */
class Cursor {
public:
	int pictureId = 0;
	Texture *picture = nullptr;
	int ofsX = 0;
	int ofsY = 0;
	int itemPictureOffsX = 0;
	int itemPictureOffsY = 0;
	int width = 0;
	int height = 0;

	Cursor() {}
	/** CCursor::CCursor (F5150) */
	explicit Cursor(const XmlNode &node);

	/** CCursor::Init (F5258): finds the picture, starts the movement of "move" */
	void init();
	/** CCursor::Render (F52FC) */
	void render(float x, float y);
	/** CCursor::Load (F5498) and Unload (F54A8) */
	uint load();
	uint unload();
	/** CCursor::Update (F54B8): true when the frame of the moving picture changed */
	bool update(uint32 elapsed);

	int _type = 0; // +0
	VisibleObject *_object = nullptr; // +4: the picture
	float _offsetX = 0; // +8
	float _offsetY = 0; // +12
	int _frame = -1; // +16: the frame of the movement, -1 without one
	Common::String _sceneName; // +20
	Common::String _objectName; // +24
	Common::String _move; // +28
};

typedef Common::Array<Cursor *> CursorsArray;

class CursorController : public RenderableObject {
	//CObject obj;
	int _flag;
	int _inputFlags;
	int _cursorHandle;
	int _hCursor;
	int _field_14;
	int _cursorId;
	int _cursorIndex;
	Common::Rect _cursorBounds;
	Texture *_cursorItemPicture;

public:
	// Android CCursorController: the cursor in several spaces and the held object (offsets below)
	float _sceneX = 0; // +48: the cursor in scene coordinates
	float _sceneY = 0; // +52
	float _screenX = 0; // +56: in screen coordinates (the 800 x 600 game area)
	float _screenY = 0; // +60
	float _hotScreenX = 0; // +64: the hot spot on screen (center of the held object)
	float _hotScreenY = 0; // +68
	float _hotSceneX = 0; // +72: the scene position of the hot spot: where the hit tests are made
	float _hotSceneY = 0; // +76
	bool _objectVisible = true; // +84: the object is drawn
	VisibleObject *_object = nullptr; // +88: the object that the cursor holds (an inventory item)
	float _objectOffsetX = 0; // +92
	float _objectOffsetY = 0; // +96
	float _scaleX = 1.0f; // +120: CRender scale and offset of the screen (AdjustCursor)
	float _scaleY = 1.0f; // +124
	float _offsetX = 0; // +128
	float _offsetY = 0; // +132
	/** +36 */
	CursorsArray _cursorsArray;
	Common::Array<VisibleObject *> _hitObjects; // +12: objects under the cursor, lowest z first
	int _cursorType = 0; // +80
	bool _pointerShown = true; // +116
	Common::String _text; // +100: the text on the cursor
	float _textOfsX = 0; // +104
	float _textOfsY = 0; // +108
	const class BitmapFont *_textFont = nullptr; // +112

 public:
	CursorController();
	~CursorController();

	void setInputDisabled(bool state);
	void addCursor(Cursor *cursor);
	void setCursorMode(bool mode);

	void render(int x, int y);
	/** CCursorController::Render: the held object, the pointer picture and the cursor text */
	void render();
	void renderObject() override { render(); }
	/** CCursorController::SetText (F5622) */
	void setText(const Common::String &text, float ofsX, float ofsY, const class BitmapFont *font);
	/** CCursorController::Create (F5F88): a CURSOR child makes a CCursor */
	void create(const XmlNode &node);
	/** CCursorController::Init (F556C) */
	void initPointers();
	/** CCursorController::Load (F55FC) / Unload (F55D6): the pictures of the pointers */
	uint load();
	uint unload();
	/** CCursorController::CalcCursorType (F5802) */
	void calcCursorType();
	/** CCursorController::Update (F5C6C) */
	void update(uint32 elapsed);
	void setCursor(int id);

	void setObject(Texture *pic) { _cursorItemPicture = pic; }

	// Android methods of CCursorController
	/** CCursorController::OnMouseMove (F57C0) */
	void onMouseMove(float x, float y);
	/** CCursorController::RecalcCursorPos (F5718) */
	void recalcCursorPos();
	/** CCursorController::RecalcPos (F563E): the point of CGame::OnMouse* */
	void recalcPos(int x, int y, float &gameX, float &gameY) const;
	/** CCursorController::SetCursorPos (F5CA4): the OS pointer is not moved */
	void setCursorPos(float x, float y);
	void addCursorPos(float x, float y) { setCursorPos(_screenX + x, _screenY + y); }
	/** CCursorController::SetObject (F57F4) */
	void setObject(VisibleObject *object, float offsetX, float offsetY);
	VisibleObject *getObject() const { return _object; }
	/** CCursorController::GetObjectId (F55CA): the id of the object in the cursor, 0 without one */
	int getObjectId() const;
	/** CCursorController::GetObjectPos (F55AA): the position of the object relative to the cursor */
	Vector2 getObjectPos(const VisibleObject &object) const;
	/** CCursorController::AdjustCursor (F56FA) */
	void adjustCursor(float offsetX, float offsetY, float scaleX, float scaleY);
	/** CCursorController::RepopulateHitObjects (F5B1C): objects hit at the hot spot, lowest z first */
	void repopulateHitObjects(Scene *scene);
	const Common::Array<VisibleObject *> &getHitObjects(Scene *scene = nullptr);
	VisibleObject *getHitObject();
	/** CCursorController::GetInteractHitObject (F5DFA): the first hit object without flag 8 */
	VisibleObject *getInteractHitObject();
	int getHitObjectId();
	int getInteractHitObjectId();
	bool isObjectHit(const VisibleObject *object);
	bool isObjectHit(int objectId);
	/** CCursorController::IsObjectCopyHit (F5ED6): any copy of the object */
	bool isObjectCopyHit(int objectId);
};

} // End of namespace NGI

#endif /* NGI_INPUT_H */
