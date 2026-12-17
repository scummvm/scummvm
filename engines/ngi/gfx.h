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

#ifndef NGI_GFX_H
#define NGI_GFX_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/path.h"
#include "common/ptr.h"

#include "ngi/gobject.h"
#include "ngi/vector2.h"

namespace Graphics {
	struct Surface;
	class ManagedSurface;
}

namespace NGI {

class Command;
class Phase;
class Movement;
class Scene;
class XmlNode;
struct PicAniInfo;

typedef Common::Point Dims;

struct Bitmap {
	int _x;
	int _y;
	int _width;
	int _height;
	int _type;
	int _dataSize;
	int _flags;
	int _flipping;
	Graphics::ManagedSurface *_surface;
	Graphics::ManagedSurface *_mask;
	/** 200502: the run length stream of a CB 80 08 picture, as the file has it */
	Common::Array<byte> _argbRle;
	/** 200408: the pixels of the DIB as the file has them (RB, CB 00 00, CB 05 65) */
	Common::SharedPtr<Common::Array<byte> > _dib;

	/** Bitmap_getPixelAt (438E40) of the 8 bit rows of CB 00 00 (through the palette of Ngi32) */
	uint32 getPixelAt(int x, int y) const;

	Bitmap();
	Bitmap(const Bitmap &src);
	~Bitmap();

	void load(Common::ReadStream *s);
	void decode(byte *pixels, const Palette &palette);
	/** 200502: the 32 bit types CB 80 08 (run length), CB 88 88 and CB 08 88 (rows from the bottom) */
	void decodeArgb(const byte *pixels);
	void putDib(int x, int y, const Palette &palette, byte alpha);
	/** 200408: vrtPutDib of the 16 bit virtual screen */
	void putDib16(int x, int y, const Palette &palette, byte alpha, bool blend) const;
	/** vrtPutDib, vrtPutShadedDib of the 8 bit virtual screen (199705): keyColor >= 0 is not copied */
	void putDib8(int x, int y, int keyColor, const byte *shadeTable = nullptr) const;
	/** the same into another 8 bit surface, x and y are the position in it */
	void putDib8To(Graphics::ManagedSurface &surface, int x, int y, int keyColor, const byte *shadeTable = nullptr) const;
	/** Bitmap_convertTo16Bit565 (438EA0): color 0x00RRGGBB where the pixel is not the key */
	Bitmap *convertTo16Bit565(uint32 color) const;
	void setDib(const byte *pixels, int size);
	void putDibRB(byte *pixels, const Palette &palette);
	void putDibCB(byte *pixels, const Palette &palette);

	void convertPalette(const Palette &palette);

	void colorFill(uint8 *dest, uint8 *mask, byte color, int len);
	void paletteFill(uint8 *dest, uint8 *mask, byte *src, int len);
	void copier8(uint8 *dest, byte *src, int len);
	void copier16(uint16 *dest, byte *src, int len);

	/** ownership of returned object is transferred to caller */
	Bitmap *reverseImage(bool flip = true) const;
	/** ownership of returned object is transferred to caller */
	Bitmap *flipVertical() const;

	void drawShaded(int type, int x, int y, const Palette &palette, int alpha);
	void drawRotated(int x, int y, int angle, const Palette &palette, int alpha);

	bool isPixelHitAtPos(int x, int y);

private:
	Bitmap operator=(const Bitmap &);
};

/** CVisibleObject drawing state (+60 rot, +64 mirror, +52/+56 scale, +80..+92 window) */
struct RenderParams {
	bool mirror = false;
	float rotation = 0.0f; // radians, as the XML attribute rot
	float scaleX = 1.0f;
	float scaleY = 1.0f;
	// the part of the texture that is drawn, 0..1 (CGuiProgressBar draws a bar with it)
	float left = 0.0f;
	float top = 0.0f;
	float right = 1.0f;
	float bottom = 1.0f;

	bool isDefault() const {
		return !mirror && rotation == 0.0f && scaleX == 1.0f && scaleY == 1.0f && left == 0.0f && top == 0.0f && right == 1.0f && bottom == 1.0f;
	}
};

class Texture : public MemoryObject {
	friend struct XmlCheck;
	friend class RenderResources;

public:
	Texture();
	/** Texture_ctor (42A320, 200502): the library file `name`, read when first used */
	Texture(const Common::Path &name, bool archive);
	/** Texture_ctorFromBitmap (42A270, 200502): a texture around a made bitmap, owned */
	explicit Texture(Bitmap *bitmap);
	~Texture() override;

	void freePicture();
	void unload();
	/** Texture_makeOwnPixelData (4A1630, 200605): the picture is copied, the file data goes */
	void makeOwnPixelData();

	bool load(MfcArchive &file) override;
	void loadPNG(const Common::Path &path, const Dims &sizeHint);
	/** file and size of the texture of an XML project, the pixels are read by loadTexture */
	void setPNG(const Common::Path &path, const Dims &size);
	/** The texture of another file (D6516): the pixels are read again when they were there */
	void relocate(const Common::Path &path, const Dims &size);
	/** CRender::LoadTexture: reads the pixels if needed, returns the memory size at count 1 */
	uint loadTexture();
	/** CRender::UnloadTexture: frees the pixels when the load count reaches 0 */
	uint unloadTexture();
	/** CTexture::GetSizeInMemory: 4 bytes of every pixel */
	uint getSizeInMemory() const { return 4 * _width * _height; }
	/** The pixels are there (engine helper; CPhase and CPictureObject answer the pointer) */
	bool isTextureLoaded() const { return _bitmap != nullptr; }
	/** CVisibleObject::Render: a texture that is not loaded is loaded before it is drawn */
	void loadIfNeeded();
	void blitTo(Graphics::ManagedSurface &target, const Common::Point &position, bool mirror = false, int angle = 0) const;
	/** CTexture::Render / RenderRotate */
	void blitTo(Graphics::ManagedSurface &target, const Common::Point &position, const struct RenderParams &params) const;
	void blitTo(Graphics::ManagedSurface &target, const Common::Rect &source, const Common::Point &position) const;
	void setAOIDs();
	/** the cells of the grid of a side of the picture */
	static int gridCells(int size);
	virtual void init();
	void getDibInfo();
	const Bitmap *getPixelData();
	/** Texture_toRle (42AE70, 200502): a raw 32 bit picture becomes run length */
	void toRle();
	/** Texture_toRaw (42AEA0, 200502): a run length picture becomes raw 32 bit */
	void toRaw();
	virtual void render(int x, int y, int style, int angle);
	void renderRotate(int x, int y, int angle);

	byte getAlpha() { return (byte)_alpha; }
	void setAlpha(byte alpha) { _alpha = alpha; }

	/** Texture_getDimensions (42AC60, 200502): loads the pixels first when the size is not known */
	Dims getDimensions() const;
	/** the word after the position (+80 of the texture): the z of a picture of the 200502 builds */
	int getZ() const { return _z; }
	/** a texture without pixels that only has a size (CGridObject) */
	void setDimensions(const Dims &size) { _width = size.x; _height = size.y; }
	bool isPointInside(int x, int y);
	/** minAlpha: XML projects (CTexture::Hit) hit a pixel from this alpha on, 0 = any visible */
	bool hit(int x, int y, int minAlpha = 0);
	/** CTexture::Hit (11B480): the alpha at the rounded point is minAlpha or more */
	bool hitAlpha(float x, float y, uint minAlpha) const;
	int getColor(int x, int y);
	/** CTexture::GetColor (11B456): the pixel as ARGB, 0 outside or without the hit flag */
	uint32 getColor(uint x, uint y) const;
	/** CTexture::GetColor (11B528): the point rounded away from 0 */
	uint32 getColor(float x, float y) const;
	int getPixelAtPosEx(int x, int y);
	/** Texture_isPixelOpaqueAtPos (42AD70, 200502): inside the picture and the alpha is not 0 */
	bool isPixelOpaqueAtPos(int x, int y);
	/** Texture_renderAt (42B010, 200502): drawn without a color key at x, y (-1 keeps the own) */
	void renderAt(int x, int y);
	/** AniObject_render (435910), Movement_draw (433C20), 200502: the picture scaled by factor,
	 * kept while the factor is within 0.05 unless rebuild */
	Bitmap *getScaledBitmap(double factor, int mode, bool rebuild);

	const Bitmap *getConvertedBitmap() const { return _convertedBitmap.get(); }
	/** Texture +44 (200408): the alpha of the second picture, 0 = none */
	int getOverlayAlpha() const { return _overlayAlpha; }
	/** Texture_render (439040), Movement_draw (434DC0), 200408: the second picture in blend mode 1 */
	void drawOverlay(int x, int y, bool mirrored);
	const Palette &getPaletteData() const { return _paletteData; }
	void setPaletteData(const Palette &pal);

	void copyMemoryObject2(Texture &src);

	/** CRender::CreateTexture (11BE80): an empty texture, the hit flag is off above 2048 x 590 */
	static Texture *createSized(int width, int height);
	/** The texture is in the cache of the render resources, which owns it */
	bool isCached() const { return _cached; }

	int _x, _y;

protected:
	/** Texture +40: the color (0x00RRGGBB) and +44 the alpha of the second picture (200408) */
	uint32 _overlayColor = 0;
	int _overlayAlpha = 0;
	/** Texture +56 */
	Common::ScopedPtr<Bitmap> _convertedBitmap;
	int _z;
	int _width;
	int _height;
	Common::ScopedPtr<Bitmap> _bitmap;
	int _loadCount = 0; // CTexture +28
	bool _hitFlag = true; // CTexture +24: CTexture::Hit and GetColor answer nothing when it is off
	bool _cached = false; // made by RenderResources::createTexture
	bool _fileMissing = false; // the file of an XML texture is not there: it is not asked for again
	int _hasMirroredBitmap;
	Common::ScopedPtr<MemoryObject2> _memoryObject2;
	/** 200502: the scaled copy of the picture (+60) and its factor (+64, 1.0 at the start) */
	Common::ScopedPtr<Bitmap> _scaledBitmap;
	double _scaledFactor = 1.0;
	int _alpha;
	Palette _paletteData;

	void displayPicture();
};

/** CRenderResources: one texture per path for every user */
class RenderResources {
public:
	~RenderResources();

	/** CRenderResources::CreateTexture (11DA38): a loaded texture gets one more count */
	Texture *createTexture(const Common::Path &path);
	/** CRenderResources::GetResourcesCount (11D878): the textures with pixels */
	uint getResourcesCount() const;
	/** CRenderResources::GetResourcesSize (11D8AA): 4 bytes of every pixel of those */
	uint getResourcesSize() const;
	/** CRenderResources::UnloadAll (11D8E4): every texture loses its pixels and its load count */
	void unloadAll();
	/** The textures of data/res_<from> become the ones of data/res_<to> (D6516) */
	void relocalize(const Common::String &from, const Common::String &to);
	/** CRenderResources::Clear (11D91C): deletes the textures */
	void clear();

private:
	Common::HashMap<Common::Path, Texture *, Common::Path::Hash> _textures;
};

class BigPicture : public Texture {
  public:
	BigPicture() {}
	/** BigPicture_ctor (42AFA0, 200502) */
	explicit BigPicture(const Common::Path &name) : Texture(name, false) {}
	/** a picture around a made bitmap, owned */
	explicit BigPicture(Bitmap *bitmap) : Texture(bitmap) {}
	~BigPicture() override {}

	bool load(MfcArchive &file) override;
	void render(int x, int y, int style, int angle) override;
};

class HitregionObject;
class MoveToInfo;

class GameObject : public GObject {
  public:
	/** creation order: stands for the object address where the original sorts by pointer */
	uint32 _serial = ++_lastSerial;
	static uint32 _lastSerial;

	int16 _copyId;
	int _objectFlags;
	int16 _flags;
	/** CGameObject +12: CIDList ids go up to 65535; the Windows archives keep their sign */
	int _id;
	Common::String _title;
	int _field_20;
	/** CGameObject +20 (the XML objects): the scene that made the object */
	Scene *_scene = nullptr;
	/** CGameObject +36, XML "locale": the resources are in res_<language> */
	bool _locale = false;
	/** CGameObject +24: the class ids, tested by IsClassId */
	Common::Array<int> _classIds;

  public:
	GameObject();
	/** CGameObject::CGameObject (F0484) */
	explicit GameObject(Scene *scene);
	/** CGameObject::CGameObject (F2604) */
	GameObject(GameObject *src);
	~GameObject() override;

	/** CGObject::Init (FE930), CGameObject::Init (EF26C) */
	virtual void init(const XmlNode &node);
	/** CGameObject::SetXmlData (EEB3C): the flags */
	void setXmlData(const XmlNode &node) override;
	/** CGameObject::GetXmlData (EF2E4): id, copy, flags */
	void getXmlData(Common::String &text) override;
	/** CGameObject::Copy (F2694), slot 11 */
	virtual GameObject *copy();
	/** CGameObject::IsClassId (105844) */
	bool isClassId(int id) const;
	/** CGameObject::ProcessMessage (EEAA4), HitTestBounds (EEAA8, EEAB6), RemoveThis (EEABE) */
	virtual int processMessage(Command *command) { return 0; }
	virtual int hitTestBounds(const Vector4 &rect) { return 0; }
	virtual int hitTestBounds(const Vector3 &point) { return 0; }
	virtual void removeThis() { delete this; }

	virtual Common::String toXML();
	/** the Windows archive: the id and the title, then the position (VisibleObject), then the flags */
	void loadHead(MfcArchive &file);
	void loadFlags(MfcArchive &file);
	void assignCopyId(Common::Array<AniObject *> *lst);
	void assignCopyId(Common::Array<PictureObject *> *lst);
	/** CVisibleObject +12: the key of the scene maps, id | copy << 16 */
	uint getKey() const { return static_cast<uint16>(_id) | (static_cast<uint>(static_cast<uint16>(_copyId)) << 16); }
	void setFlags(int16 flags) { _flags = flags; }
	void clearFlags() { _flags = 0; }
	/** CGameObject::GetName (149164): the name of the id from 201501, else the title of the archive */
	Common::String getName();
};

/** CVisibleObject: a game object with a position, a texture window and a hit region */
class VisibleObject : public GameObject {
  public:
	float _x = 0.0f;
	float _y = 0.0f;
	float _z = 0.0f;

	// Android CVisibleObject drawing state (CTexture::Render parameters), see RenderParams
	float _rotation = 0.0f; // radians; XML rot, MoveToRotate, CExit::SetAngle
	float _scaleX = 1.0f;
	float _scaleY = 1.0f;
	float _windowLeft = 0.0f;
	float _windowTop = 0.0f;
	float _windowRight = 1.0f;
	float _windowBottom = 1.0f;
	int _hitAlpha = 128; // XML hitAlpha: the alpha above which a pixel counts as hit
	int _filter = 0; // XML filter (0 nearest, 2 linear), no meaning for the software renderer
	HitregionObject *_hitregion = nullptr; // +108 of CVisibleObject, the XML HITREGION child
	Common::Array<MoveToInfo *> _moveTo; // +68 of CVisibleObject, the running MOVETO commands

  public:
	VisibleObject();
	/** CVisibleObject::CVisibleObject (12795C) */
	explicit VisibleObject(Scene *scene);
	/** CVisibleObject::CVisibleObject (127A28) */
	VisibleObject(VisibleObject *src);
	~VisibleObject() override;

	/** CVisibleObject::Init (127218) */
	void init(const XmlNode &node) override;
	/** CVisibleObject::Copy (FF65E) */
	VisibleObject *copy() override;
	/** CVisibleObject::SetXmlData (126B48), the slot of the pictures, animations and selections */
	void setXmlData(const XmlNode &node) override;
	/** CVisibleObject::GetXmlData (126EC0) */
	void getXmlData(Common::String &text) override;

	Common::String toXML() override;
	/** the Windows archive: id, title, x, y, z, flags */
	bool load(MfcArchive &file) override;
	virtual void setPos(int x, int y); // CVisibleObject::SetPos (vtable slot 80)
	/** the position as the Windows code reads it (an AniObject answers with its pivot) */
	virtual int pivotX() const { return static_cast<int>(_x); }
	virtual int pivotY() const { return static_cast<int>(_y); }
	/** The Android drawing parameters of this object. */
	RenderParams getRenderParams(bool mirror = false) const;
	void setWindow(float left, float top, float right, float bottom) {
		_windowLeft = left;
		_windowTop = top;
		_windowRight = right;
		_windowBottom = bottom;
	}
	Vector2 getWindowStart() const { return Vector2{ _windowLeft, _windowTop }; }
	Vector2 getWindowEnd() const { return Vector2{ _windowRight, _windowBottom }; }
	/** CVisibleObject::GetX / GetY (+40, +44): the top left of the texture */
	Vector2 getPositionF() const;
	virtual void setTopLeft(Common::Point topLeft);
	/** CVisibleObject::SetPos (11F648): the virtual SetPos (slot 20), the z stays */
	virtual void setPositionF(float x, float y);
	/** CVisibleObject::MoveTo (127BC0) owns the info, Update (127AFE) runs it, StopMoveTo (126D0E) */
	void moveTo(MoveToInfo *info);
	void updateMoveTo(uint elapsed);
	void stopMoveTo();
	/** CVisibleObject::OnShow (FF5BE), CAniObject (EEAE8), CPictureObject (119BEE): empty */
	virtual void onShow() {}
	/** CVisibleObject::OnHide (126B1A): the running MOVETO commands go */
	virtual void onHide();
	/** CVisibleObject::GetFullSize (1263B8, slot 21): the scaled size of the texture, here none */
	virtual Vector2 getFullSizeF() const;
	/** CVisibleObject::GetSize (126E3C): the drawn part of the texture, scale not applied */
	Vector2 getSizeF() const;
	/** CVisibleObject::GetCenter / SetCenter: the center of the texture window */
	Common::Point getCenter() const;
	void setCenter(Common::Point center);
	/** CVisibleObject::GetCenter (126D3C), SetCenter (126DBC) in floats (>= 201501) */
	Vector2 getCenterF() const;
	void setCenterF(float x, float y);
	/** writes +40, +44 as they are */
	virtual void setTopLeftF(float x, float y);
	/** CVisibleObject::IsOnScreenEntirely (127682) / IsOnScreen (12755E) */
	bool isOnScreenEntirely(const Scene *scene) const;
	bool isOnScreen(const Scene *scene) const;
	/** the quad of the texture as drawn, in whole numbers and without the rotation */
	Common::Rect getBounds() const;
	/** CVisibleObject::GetRect (127458): the box of the rotated quad, floats */
	Vector4 getRect() const;
	/** CVisibleObject::Hit (1277B6) of an object without a hit region */
	bool hitTextureRect(float x, float y) const;
	/** CVisibleObject::Hit (1277B6): the hit region, else the rectangle of the texture */
	virtual bool visibleHit(float x, float y);
	/** CVisibleObject::Update (127AFE), slot 31: the MoveTo commands; true when the object changed */
	virtual bool update(int counterdiff);
	/** CVisibleObject::Load (FF5C4), Unload (FF5C8): the size loaded / freed, 0 for the base */
	virtual uint load() { return 0; }
	virtual uint unload() { return 0; }
	/** CVisibleObject::GetTexture (FF5CC), IsTextureLoaded (FF5D0): none for the base */
	virtual Texture *getTexture() const { return nullptr; }
	virtual bool isTextureLoaded() const { return false; }
	/** CVisibleObject::Render (126FCC), slot 28, for >= 201501: the texture minus the scroll */
	virtual void render(Common::Point scroll = Common::Point());
	/** CVisibleObject::RenderAtPos (1270B8) for >= 201509: the texture at the position */
	void renderAtPos(int x, int y, bool unscaled = false);

	bool getPicAniInfo(PicAniInfo &info);
	bool setPicAniInfo(const PicAniInfo &info);
};

class PictureObject : public VisibleObject {
public:
	PictureObject();
	/** CPictureObject::CPictureObject (119E64) */
	explicit PictureObject(Scene *scene);
	~PictureObject();

	PictureObject(PictureObject *src);
	/** PictureObject_ctor (42BA50, 200502): the picture is the library file `name` */
	PictureObject(const Common::Path &name, bool archive);
	/** PictureObject_ctorFromBitmap (42BB10, 200502): the picture is made from the bitmap, owned */
	explicit PictureObject(Bitmap *bitmap);

	/** CPictureObject::RemoveThis (119C24) */
	void removeThis() override;
	/** CPictureObject::Copy (119C8C) */
	PictureObject *copy() override;

	/** CPictureObject::Init (11A0E4) */
	void init(const XmlNode &node) override;

	virtual bool load(MfcArchive &file, bool bigPicture);
	bool load(MfcArchive &file) override { assert(0); return false; } // Disable base class
	/** CPictureObject::Load / Unload (Android): the result is the size loaded / freed */
	uint load() override;
	uint unload() override;
	Texture *getTexture() const override { return _picture; }
	/** CPictureObject::SetTexture (119E46): the old texture is unloaded first when unloadOld is set */
	void setTexture(Texture *texture, bool unloadOld);
	bool isTextureLoaded() const override;

	Dims getFullSize() const { return _picture->getDimensions(); }
	/** CPictureObject::GetFullSize (119BF0): scaled, zero without a texture */
	Vector2 getFullSizeF() const override;
	void render(Common::Point scroll = Common::Point()) override;
	/** CVisibleObject::RenderAtPos (1270B8): unscaled is the scale 1, not the scale of the object */
	void renderAtPos(int x, int y, bool unscaled = false);
	void renderScrolled(float scrollX, float scrollY);

	bool setPicAniInfo(const PicAniInfo &picAniInfo);
	bool isPointInside(int x, int y);
	bool hit(int x, int y);
	void setOXY2();
	/** PictureObject_resetHome (42BD20) and setHome (42BD30), 200502: the position kept in +40, +44 */
	void resetHome();
	void setHome(int x, int y);

	Texture *_picture;

private:
	bool _ownsTexture = true;
	Common::Array<VisibleObject> _pictureObject2List;
	int _ox2;
	int _oy2;
};

/** CGridObject (XML GRIDOBJECT): an invisible hit rectangle, found by id (GD_SC3_LIFT, ...) */
class GridObject : public VisibleObject {
public:
	/** CGridObject +112, +116: the position at Init; +120, +124: the XML width and height */
	float _rectX = 0.0f;
	float _rectY = 0.0f;
	float _width = 0.0f;
	float _height = 0.0f;

	/** CGridObject::CGridObject (FF738) */
	explicit GridObject(Scene *scene);
	/** CGridObject::Init (FF798) */
	void init(const XmlNode &node) override;
	/** CGridObject::Hit (FF5D8): the whole grid */
	bool visibleHit(float x, float y) override;
	/** CGridObject::GetFullSize (FF654) */
	Vector2 getFullSizeF() const override;
	/** CGridObject::GetRealRect (FF630): left, top, right, bottom */
	Vector4 getRealRect() const;
};

class Background : public GameObject {
public:
	/** list items are owned */
	Common::Array<PictureObject *> _pictureObjects;

	Common::String _bgname;
	int16 _messageQueueId;
	Palette _palette;
	/** list items are owned */
	Common::Array<BigPicture *> _bigPictureArray;
	uint _bigPictureXDim = 0;
	uint _bigPictureYDim = 0;

public:
	/** CScene is its own CGameObject +20 scene (CScene::CScene 12137C) */
	explicit Background(Scene *scene);
	~Background() override;

	bool load(MfcArchive &file) override;
	void addPicture(PictureObject *pct);
	// CScene::AddPicture / AddAni keep the object in the render order list (Scene)
	virtual void renderableAdded(VisibleObject *object) {}

	BigPicture *getBigPicture(int x, int y) { return _bigPictureArray[y * _bigPictureXDim + x]; }
	/** Background_setBigPictureGrid (42F5B0), setBigPicture (42F680), getGridSize (42F6E0), 200502 */
	void setBigPictureGrid(uint xdim, uint ydim);
	bool setBigPicture(BigPicture *picture, uint x, uint y);
	Dims getGridSize() const { return Dims(_bigPictureXDim, _bigPictureYDim); }
	/** Background_adoptGrid (42C120), 200502: takes the grid and the palette of the other one */
	void adoptGrid(Background *other);
};

struct ShadowsItem {
	int width;
	int height;
	Phase *dynPhase;
};

typedef Common::Array<ShadowsItem> ShadowsItemArray;

class Shadows : public CObject {
	int _sceneId;
	int _staticAniObjectId;
	int _movementId;
	ShadowsItemArray _items;

  public:
	Shadows();
	bool load(MfcArchive &file) override;
	void init();

	void fillData(Movement *mov);
	Phase *findSize(int width, int height);
};

} // End of namespace NGI

#endif /* NGI_GFX_H */
