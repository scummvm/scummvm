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

#ifndef NGI_STATICS_H
#define NGI_STATICS_H

#include "ngi/gfx.h"
#include "ngi/gobject.h"

namespace NGI {

class Command;
class Scene;
class XmlNode;

class StepArray : public CObject {
	int _currPointIndex;
	PointList _points;
	bool _isEos;

  public:
	StepArray();
	void clear();

	int getCurrPointIndex() const { return _currPointIndex; }
	int getPointsCount() const { return _points.size(); }

	Common::Point getCurrPoint() const;
	Common::Point getPoint(int index, int offset) const;
	bool gotoNextPoint();
	bool isEndOfSteps() const { return _isEos; }
	void insertPoints(const PointList &points);
};

class StaticPhase : protected Texture {
 public:
	int16 _delay;     // Extra animation ticks in binary projects.
	int16 _countdown;
	int16 _messageNum;
	int16 _field_6A;
	/** 2000 builds: a second message of the phase (+76), set by the scene code */
	int16 _secondMessage = 0;
	Common::ScopedPtr<Command> _command;

  public:
	StaticPhase();
	/** StaticPhase_ctor (431DF0, 200502): the picture is the library file */
	explicit StaticPhase(const Common::Path &name);
	/** StaticPhase_setCommand (4320C0, 200502): the old command goes */
	void setCommand(Command *command);

	using Texture::_x;
	using Texture::_y;
	// the archive projects: the phase is the texture, these work on its own pixels and palette
	using Texture::getAlpha;
	using Texture::drawOverlay;
	using Texture::getConvertedBitmap;
	using Texture::getOverlayAlpha;
	using Texture::getPaletteData;
	using Texture::getPixelData;
	using Texture::hit;
	using Texture::render;
	using Texture::setAlpha;
	/** Windows: frees the pixels and the data; a texture of the cache is not the phase's to free */
	void unload() {
		if (!_texture)
			Texture::unload();
	}
	/** CPhase::GetTexture (EED26): the texture of the cache, the phase itself for the archives */
	Texture *getTexture() { return _texture ? _texture : this; }
	const Texture *getTexture() const { return _texture ? _texture : this; }
	/** CPhase::Load and Unload (EF438, EF4A0) */
	uint loadTexture() { return getTexture()->loadTexture(); }
	uint unloadTexture() { return getTexture()->unloadTexture(); }
	/** CPhase::IsTextureLoaded (EEAE0): the pointer is set, not the pixels (archives: the phase) */
	bool isTextureLoaded() const { return _texture ? true : Texture::isTextureLoaded(); }
	/** CPhase::GetSize (EED2A) */
	Dims getDimensions() const { return getTexture()->getDimensions(); }

	bool load(MfcArchive &file) override;

	virtual Common::String toXML();

	Command *getCommand() { return _command.get(); }

protected:
	/** CPhase +24 and CStatics +64 (XML projects): the texture of the cache, not owned */
	Texture *_texture = nullptr;
};

class Phase : public StaticPhase {
 public:
	/** CPhase +4, +8 (x, y): floats from 201501; the archives keep ints in the texture (_x, _y) */
	float _offsetX = 0.0f;
	float _offsetY = 0.0f;
	int _someX;
	int _someY;
	// XML phases can add both milliseconds and multiples of the movement's loop delay.
	int _delayMs = 0;
	int _delayRelative = 0;
	uint16 _soundId = 0;
	bool _loopSound = false;
	Common::Rect _rect;
	int16 _field_7C;
	int16 _field_7E;
	int _flags;
	/** CPhase +20 (201509): the animation of the movement, the object id of the phase sound */
	int _phaseAniId = 0;

  public:
	Phase();
	/** Phase_ctor (432180, 200502) */
	explicit Phase(const Common::Path &name);
	/** Phase_init (432620, 200502): the picture, then the rect and the point from its size */
	void init() override;
	/** the point of the 199705 files, which do not store one */
	Common::Point getBottomThirdXY() const;
	/** Phase_getRect (432640) and Phase_getDefXY (432660): the picture is loaded first (200502) */
	const Common::Rect &getRect();
	Common::Point getDefXY();
	/** Phase_setDefaultRectBottomThird (432100), Phase_setDefXY (432150) */
	void setDefaultRect();
	void setDefaultXY();
	/** CPhase::CPhase (EF508): the PHASE node of a movement */
	Phase(const XmlNode &node, int sceneId, int aniId, int movementId, int index, bool dxt, bool locale);
	Phase(Phase *src, bool reverse);
	Vector2 setCurrent(int objectId, bool load, bool silent);
	void execCmd();

	bool load(MfcArchive &file) override;

	Common::String toXML() override;

	int getDynFlags() { return _flags; }
	/** the x and y of the phase for the running version */
	float getX() const;
	float getY() const;
};

/** CStatics: a CGameObject (the id +12, the title +16, the scene +20) with the CPhase at +40 */
class Statics : public GameObject, public Phase {
 public:
	Texture _picture;
	/** CStatics +84: the animation */
	int _aniId = 0;
	/** the flags of the phase, not the runtime flags of the CGameObject */
	using Phase::_flags;

  public:
	Statics();
	/** Statics_ctor (432770, 200502) */
	explicit Statics(const Common::Path &name);
	/** CStatics::CStatics (F0500) */
	Statics(Scene *scene, int aniId);
	Statics(Statics *src, bool reverse);
	/** CStatics::Init (EF69C); the offset is kept negated in _someX, _someY */
	void init(const XmlNode &node) override;

	bool load(MfcArchive &file) override;
	void init() override;
	Statics *getStaticsById(int itemId);

	Common::Point getSomeXY() const;
	Common::Point getCenter() const;
	/** Statics_getMirrorBaseId (4363C0, 200601): the id without the mirror bit, 0 for a plain one */
	int16 getMirrorBaseId() const;
};

class AniObject;

class Movement : public GameObject {
  public:
	/** the position of the Windows CGameObject (D821); the Android CMovement has none */
	float _x = 0.0f;
	float _y = 0.0f;
	float _z = 0.0f;
	Common::String toXML() override;
	void setPos(int x, int y) {
		_x = x;
		_y = y;
	}
	int pivotX() const { return static_cast<int>(_x); }
	int pivotY() const { return static_cast<int>(_y); }
	Common::Point _somePoint;
	int _lastFrameSpecialFlag;
	int _flipFlag;
	int _updateFlag1;
	Statics *_prevStatic;
	Statics *_nextStatic;
	bool _mirrorPrev = false;
	bool _mirrorNext = false;
	/** CMovement +62, XML "dxt": compressed textures, sizes count a quarter */
	bool _dxt = false;
	/** CMovement +60, +61: starts again when over, plays backwards */
	bool _cycled = false;
	bool _reverse = false;
	/** CMovement +63: false holds the frame, the phase timer stands (SetCurFrame) */
	bool _timerRuns = true;
	/** CMovement +80, +84 (>= 201501): the slide, for the phases with the flag 1 (x) or 2 (y) */
	float _slideX = 0.0f;
	float _slideY = 0.0f;
	/** CMovement +92 (>= 201501): the last frame of the run, -1 before Start */
	int _stopFrame = -1;
	/** CMovement +116 (>= 201501): the mirror of the run, set by Start and Slide */
	bool _mirror = false;
	/** CMovement +40, +44: nIdPrev, nIdNext, resolved by CAniObject::Init */
	int _prevStaticId = -1;
	int _nextStaticId = -1;
	/** CMovement +112: the id of the animation */
	int _aniId = 0;
	int _prevStepX;
	int _prevStepY;
	int _nextStepX;
	int _nextStepY;
	int _link;
	int _loopDelay;
	int _counter;
	/** a confusing mix of owned and unowned items */
	Common::Array<Phase *> _phases;
	int _field_78;
	PointList _framePosOffsets;
	Movement *_currMovement;
	/** 2002 (+136): the scale of the animation, the centres of the phases are (int)(value * _scale) */
	float _scale = 1.0f;
	/** 2002 (+76, +80): the frame offsets as positions and the scaled places of the frame centres */
	PointList _cumulative;
	PointList _scaledCenters;
	int _field_84;
	Phase *_curPhase;
	int _field_8C;
	int _curFrame;
	int _field_94;

  public:
	Movement();
	/** CMovement::CMovement (F053C) */
	Movement(Scene *scene, int aniId);
	~Movement() override;

	/** CMovement::Init (F0618); CAniObject::Init adds the end statics */
	void init(const XmlNode &node) override;

	Movement(Movement *src, AniObject *ani);
	Movement(Movement *src, int *flag1, int flag2, AniObject *ani);

private:
	void initFields();
	/** CMovement::CMovement (F271C) */
	void copyAndroid(Movement *src, AniObject *ani);

public:

	bool load(MfcArchive &file) override;
	bool load(MfcArchive &file, AniObject *ani);

	Common::Point getCurrDynamicPhaseXY() const;
	Common::Point getCenter() const;
	Dims getPhaseSize(int phaseIndex) const;

	Common::Point getMovementSize(int idx, int dynidx);
	/** CMovement::GetMovementSize (EFEC2) in floats */
	Vector2 getCenterMovementSizeF(int idx, int dynidx);
	/** the end statics is the last phase of the Windows layout */
	Vector2 getCenterMovementSizeWindows(int idx, int dynidx);
	/** CMovement::GetStepToFrame (EF05E) */
	void getStepToFrame(int frame, float &dx, float &dy) const;

	void initStatics(AniObject *ani);
	void updateCurrDynamicPhase();

	void setAlpha(int alpha);

	void setCurFrame(int index);
	Phase *getPhase(int idx);

	int calcDuration();
	int countPhasesWithFlag(int maxidx, int flag);

	void removeFirstPhase();
	bool setNext(void (*_callback1)(int, Common::Point *point, int, int), void (*callback2)(int *), bool mirror = false);
	bool gotoPrevFrame(bool mirror = false);
	/** The 2002 core: Movement_setNext (100349C0), Movement_gotoPrevFrame (10034FF0) */
	bool setNextScaled(void (*callback1)(int, Common::Point *point, int, int), void (*callback2)(int *));
	/** The setNext of the other builds, with the dimension of the phases unscaled */
	bool setNextUnscaled(void (*callback1)(int, Common::Point *point, int, int), void (*callback2)(int *), bool mirror = false);
	bool gotoPrevFrameScaled();
	/** sub_100347F0, sub_100348B0: the offsets of the frames of a movement for its scale */
	void scaleOffsets();
	/** CMovement::GetTexture (EED6C): the texture size of frame +88, false outside */
	bool getTextureSize(float &width, float &height) const;
	/** CMovement::SetFrame (EF8B8): x, y is the top left of the object */
	void setFrame(float &x, float &y, int frame, bool load, bool mirror, float scaleX, float scaleY, float rotation, bool silent);
	/** CMovement::SetNext (EFB8E): false when the run is over */
	bool setNext(float &x, float &y, bool load, bool mirror, float scaleX, float scaleY, float rotation, bool silent);
	/** CMovement::SetCurFrame (EFB00): SetFrame frame by frame, timerRuns is +63 */
	void setCurFrame(float &x, float &y, int frame, bool load, bool mirror, float scaleX, float scaleY, float rotation, bool timerRuns, bool silent);
	/** CMovement::SetLast (F028E) */
	void setLast(float &x, float &y, bool load, bool mirror, float scaleX, float scaleY, float rotation);
	/** CMovement::Start (EFC96): oldWidth, oldHeight is the size of the object before */
	bool start(float &x, float &y, int stopFrame, float oldWidth, float oldHeight, float scaleX, float scaleY, float rotation, bool cycled, bool mirror, bool reverse, bool silent);
	/** CMovement::Slide (F00B2) */
	void slide(float &x, float &y, int stopFrame, float oldWidth, float oldHeight, float scaleX, float scaleY, float rotation, bool cycled, bool mirror, float slideX, float slideY);
	/** CMovement::Stop (EEE70); width, height: the size of the end statics */
	void stop(float &x, float &y, float width, float height, float scaleX, float scaleY, float rotation, int frame);
	/** CMovement::Update (EFC0E): the counter is the time of the phase; false when the run is over */
	bool update(float &x, float &y, int &counter, float scaleX, float scaleY, float rotation);
	/** the time a phase is shown (the part of CMovement::Update that reads the delays) */
	int getPhaseDelay() const;
	/** CMovement::IsSlidingEnd (EED8E) */
	bool isSlidingEnd(float x, float y, float endX, float endY) const;
	void gotoFirstFrame();
	void setLast();

	/** CMovement::Load and Unload (Android): returns the size loaded / freed (a quarter for "dxt") */
	uint load();
	uint unload();
	/** CMovement::IsTextureLoaded: the texture of the current phase is there */
	bool isTextureLoaded() const;
	/** CMovement::GetTexture (EED6C): the texture of frame +88, none outside */
	Texture *getTexture() const;

	void draw(bool flipFlag, int angle);
	/** Movement_draw (412360, 199705) */
	void draw1997(bool flipFlag);
	/** Movement_draw (433C20, 200502): scale is the factor of AniObject +152, mode of +160;
	 * virtual slot 12 of the movement (vladimir: CMovement draws its textures) */
	virtual void draw(bool flipFlag, int angle, double scale, int mode);
};

class AniObject : public VisibleObject {
 public:
	/** CAniObject +160: 1 while a movement (+168) is the state, 0 while the statics (+164) is */
	int _kind = 0;
	/** CAniObject +164: the id of the current statics, 0 without one */
	int _staticsId = 0;
	int _shadowsOn;
	int16 _encodedRotation;
	int16 _field_32;
	/** 1: the end of a movement releases the queue that waited for it */
	int _queueReleaseMode;
	int _initialCounter;
	/** AniObject +124 to +136 (199705): the object walks by the step up to the limit */
	int _stepLimitX = 0;
	int _stepLimitY = 0;
	int _stepX = 0;
	int _stepY = 0;
	void (*_callback1)(int, Common::Point *point, int, int);
	void (*_callback2)(int *);
	/** list items are owned */
	Common::Array<Movement *> _movements;
	/** list items are owned */
	Common::Array<Statics *> _staticsList;
	StepArray _stepArray;
	int16 _field_96;
	/** the Windows queue id; 0 for _gameVersion >= 201501 (see _queue) */
	int _messageQueueId;
	/** CVisibleObject +104 (>= 201501): the queue that moves the object, owned by its scene */
	MessageQueue *_queue = nullptr;
	int _messageNum;
	int _animExFlag;
	/** CAniObject +168: the id of the movement started last, kept when it stops */
	int _lastMovementId = 0;
	/** CAniObject +172: the time of the current phase (>= 201501) */
	int _movementTime = 0;
	int _counter;
	int _targetFrame;

public:
	int16 _sceneId;
	bool _oldAni = false; // COldAniObject (XML OLDANI)
	bool _characterSent = false; // COldAniObject +176: ENABLE_CHARACTER was sent

public:
	AniObject();
	/** CAniObject::CAniObject (F08B8) */
	explicit AniObject(Scene *scene);
	~AniObject() override;
	AniObject(AniObject *src);

	/** CAniObject::Init (F29FC) */
	void init(const XmlNode &node) override;
	/** CAniObject::SetXmlData (F2CC8) and COldAniObject::SetXmlData (161DD0): isUnlock */
	void setXmlData(const XmlNode &node) override;
	/** CAniObject::GetXmlData (F2BC4); COldAniObject::GetXmlData 161A54 adds isUnlock */
	void getXmlData(Common::String &text) override;

	/** the Windows view of the position, the pivot (_x/_y hold the top left from 201501) */
	int pivotX() const override;
	int pivotY() const override;
	/** the pivot with the fraction of the stored top left */
	float pivotXF() const;
	float pivotYF() const;
	void setPivotX(int x);
	void setPivotY(int y);
	/** the pivot minus the top left: someXY of the current phase, mirrored with the flag 8 */
	Common::Point pivotAnchor() const;
	/** the top left of the texture as drawn */
	Common::Point topLeft() const;
	/** the stored top left with its fraction (201509) */
	float topLeftXF() const { return _x; }
	float topLeftYF() const { return _y; }
	/** CVisibleObject::SetPos (EEACC) for 201509: the stored top left */
	void setTopLeft(Common::Point topLeft) override;
	void setTopLeftF(float x, float y) override;

	bool load(MfcArchive &file) override;

	void setPos(int x, int y) override;
	/** setPos with the fraction kept from 201501 */
	void setPosF(float x, float y);
	void setOldAniPos(float x, float y, float z);
	void setPositionF(float x, float y) override;
	Statics *getStatic(int id);
	/** the maps of the original: the statics of +164, the movement of +168 while the kind is 1 */
	Statics *currStatics() const;
	Movement *currMovement() const;
	/** CAniObject::GetMovement (F0C58): the running movement (a getter of the current one) */
	Movement *getMovement() const { return currMovement(); }
	/** CAniObject::FindMovement (EF142), FindStatic (EF16C): the n-th entry, none past the end */
	Movement *findMovement(uint index) const;
	Statics *findStatic(uint index) const;
	/** CAniObject::GetCurCommand (F0D1E): the command of the phase of the running movement */
	Command *getCurCommand() const;
	/** CAniObject::SetCycled (F104E), IsCycled (F1072), IsReverse (F1098): of the running movement */
	void setCycled(bool cycled);
	bool isCycled() const;
	bool isReverse() const;
	/** CAniObject::GetTexture (F146A): the texture of the current movement or statics */
	Texture *getTexture() const override;
	/** CAniObject::Copy (F2960) */
	AniObject *copy() override;
	/** CAniObject::RemoveThis (EEB54): the scene forgets the object, then it goes */
	void removeThis() override;
	/** +164 = the id of the statics (0 for none); the kind stays */
	void setCurStatics(Statics *statics);
	/** the kind becomes 1 and +168 the id; null: the kind becomes 0, +168 stays */
	void setCurMovement(Movement *movement);
	Statics *getStaticsByName(const Common::String &name);
	Movement *getMovement(int id);
	int getMovementIdById(int itemId) const;
	Movement *getMovementByName(const Common::String &name);
	Vector2 getFullSize() const;
	Vector2 getFullSizeF() const override { return getFullSize(); }

	Common::Point getSomeXY() const;

	void clearFlags();
	void setFlags40(bool state);
	bool isIdle();
	void setAlpha(int alpha);

	void stopQueue();
	/** the Windows scene code writes _messageQueueId = 0 to free the object */
	void resetQueue() { _messageQueueId = 0; _queue = nullptr; }
	/** CVisibleObject::SetQueue (126E70) */
	bool setQueue(MessageQueue *msg);
	void restartMessageQueue(MessageQueue *msg);
	MessageQueue *getMessageQueue();
	bool trySetMessageQueue(int msgNum, int qId);
	void startMQIfIdle(int qId, int flag);

	void initMovements();
	/** CAniObject::LoadMovements and UnloadMovements (Android), Windows: 0 */
	uint loadMovements();
	uint unloadMovements();
	/** CAniObject::LoadMovement and UnloadMovement: one movement by id */
	uint loadMovement(int movementId);
	uint unloadMovement(int movementId);
	/** CAniObject::Load and Unload (Android): all statics, the current movement if not preloaded */
	uint load() override;
	uint unload() override;
	/** CAniObject::IsTextureLoaded */
	bool isTextureLoaded() const override;
	/** CAniObject::PushToPreload: copies the movements the scene lacks into it, preloads them */
	void pushToPreload(Scene *scene);
	void preloadMovements(MovTable *mt);

	void setTargetFrame(int val) { _targetFrame = val; }
	/** AniObject_getPos (436D20), getPosX (436D40), getPosY (436D50): the movement's position while
	 * a movement is set (200502) */
	Common::Point getPos() const;
	int getPosX() const;
	int getPosY() const;
	/** AniObject_getMovementByIndex (4360C0): 1 based, none outside */
	Movement *getMovementByIndex(int index) const;
	/** AniObject_stopMovementClearAnimEx (4353D0) */
	void stopMovementClearAnimEx();
	/** AniObject_render (435910, 200502): the animation as it is drawn, scaled by _scale */
	void renderScaled(int angle);
	/** 200502: +152 (double, 1.0) the factor and +160 (2) the mode of bitmap_scale */
	double _scale = 1.0;
	/** The 2002 core: AniObject_setScale (10037100), +84 as a float */
	void setScaleFactor(float scale);
	int _scaleMode = 2;
	void adjustSomeXY();
	/** CAniObject::StopMovementToPrev (F10F4) */
	void stopMovementToPrev(bool keepSounds);
	/** CAniObject::SetReverse (F10BE): the stop frame (CMovement +92) is mirrored too */
	void setReverse(bool reverse);

	/** CAniObject::StartMovement (F0D46); cycled, reverse, startFrame are START_MOVEMENT attributes */
	bool startMovement(int movementId, int messageQueueId, int dynPhaseIdx, bool mirror = false, bool cycled = false, bool reverse = false, int startFrame = -1,
		bool silent = false);
	/** CAniObject::StartMovement (F0D46), run by startMovement from the 2015 build on */
	bool startMovementAndroid(int movementId, int stopFrame, bool mirror, bool cycled, bool reverse, int startFrame, bool silent);
	bool startAnimEx(int movid, int parId, int flag1, int flag2);
	void startSliding(int movementId, int messageQueueId, int x, int y, const PointList &points, int someDynamicPhaseIndex, bool mirror, bool cycled = false);
	/** CAniObject::StartSliding (F0E3C), >= 201501: one slide vector for the whole movement */
	bool startSliding(int movementId, bool cycled, int stopFrame, bool mirror, float stepX, float stepY);

	void hide();
	void show1(float x, float y, int movementId, int mqId);
	void show2(int x, int y, int movementId, int mqId);
	void playIdle();
	bool update(int counterdiff) override;
	/** CAniObject::Update (F2D7C), from the 2015 build on */
	bool updateAndroid(int counterdiff);
	void updateEnableCharacter();
	/** The movement of the object (update without the queue pointer) */
	bool updateAnimation(int counterdiff);

	Statics *addReverseStatics(Statics *ani);
	void render(Common::Point scroll = Common::Point()) override;
	void draw2();

	/** ownership of returned object is transferred to caller */
	MovTable *countMovements();
	Common::Point *calcStepLen(Common::Point *p);
	void setSpeed(int speed);

	void updateStepPos();
	/** CAniObject::StopMovement(bool) (F0F28); keepSounds skips sounds and phase commands */
	void stopMovement(bool keepSounds = false);
	/** CAniObject::StopMovement (F0F28), run by stopMovement from the 2015 build on */
	void stopMovementAndroid(bool keepSounds);
	/** CAniObject::StopMovement(uint) (EEB6A): stops the running movement if it is this one */
	void stopMovementById(uint movementId);
	/** CMovement +92 before 201509 (from _targetFrame) */
	int movementStopFrame() const;
	/** CAniObject::IsSlidingEnd (F0EEE) */
	bool isSlidingEnd(float endX, float endY) const;
	Common::Point *calcNextStep(Common::Point *point);
	/** mqGetMovementSizeLeft (1A84A8): what the running movement still moves the center */
	Vector2 getMovementSizeLeft();

	MessageQueue *moveToStatic(int msgNum);
	void setStatic(int objId);
	/** CAniObject::SetStatic(statics, mirror) (F22BC); the overload without mirror keeps it */
	void setStatic(int objId, bool mirror);
	void setStatic(int objId, bool mirror, bool useMirror);
	/** CAniObject +164: the id of the statics (0 without one) */
	int getStaticsId() const { return _staticsId; }
	int getLastMovementId() const;
	/** CAniObject::GetCurFrame (F112C): the frame of the running movement, -1 without one */
	int getCurFrame() const;
	/** CAniObject::SetCurFrame (F0C76); not modelled: keepPhaseTimer, commands of skipped phases */
	void setCurFrame(int frame, bool keepPhaseTimer = false, bool silent = false);
	/** CAniObject::FastStartMovement (F0CC4) */
	bool fastStartMovement(int movementId, bool reverse);
	/** CAniObject::MoveToStatic (F1B0C), Android; moveToStatic(int) is the Windows version */
	void moveToStaticChain(int staticsId);
	/** CAniObject::GetLinkedMovements (F1770): a new queue (caller owns it), null while moving */
	MessageQueue *getLinkedMovements(int fromStaticsId, int toStaticsId);
	/** CAniObject::IsExistLinkedMovements (F1ED8) */
	bool isExistLinkedMovements(int fromStaticsId, int toStaticsId);
	/** the search of GetLinkedMovements, IsExistLinkedMovements and MoveToStatic */
	bool findLinkedChain(int fromStaticsId, int toStaticsId, Common::Array<Movement *> &chain);
	/** CAniObject::FindMovementsBeginStatic (F15EC) */
	Common::Array<Movement *> findMovementsBeginStatic(int excludedMovementId, int fromStaticsId, int toStaticsId, Common::Array<Movement *> visited, bool ignoreLink);

	bool getPixelAtPos(int x, int y, uint32 *pixel, bool hitOnly = false);
	bool hit(int x, int y);

private:
	void initAni();
	/** the stored position, see pivotX; the Movement keeps a copy of the pivot for the Windows code */
	void storeTopLeft(float x, float y);

	using VisibleObject::_x;
	using VisibleObject::_y;
};

} // End of namespace NGI

#endif /* NGI_STATICS_H */
