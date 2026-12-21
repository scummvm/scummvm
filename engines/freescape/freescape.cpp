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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/random.h"
#include "common/timer.h"
#include "graphics/cursorman.h"
#include "image/neo.h"
#include "image/scr.h"
#include "math/utils.h"

#include "freescape/freescape.h"
#include "freescape/language/variables.h"
#include "freescape/objects/sensor.h"
#include "freescape/sweepAABB.h"
#include "freescape/doodle.h"
#include "freescape/debugger.h"

namespace Freescape {

FreescapeEngine *g_freescape;

#ifdef IPHONE
static const char *const kIOSGamepadControllerKey = "gamepad_controller";
static const char *const kIOSGamepadControllerMinimalLayoutKey = "gamepad_controller_minimal_layout";
static const char *const kIOSGamepadControllerDirectionalInputKey = "gamepad_controller_directional_input";
static const int kIOSGamepadControllerDirectionalInputDpad = 1;

static void clearIOSGamepadControllerSetting(FreescapeEngine::IOSGamepadControllerSetting &setting) {
	setting.present = false;
	setting.value.clear();
}

static void saveIOSGamepadControllerSetting(FreescapeEngine::IOSGamepadControllerSetting &setting,
		const Common::ConfigManager::Domain *domain, const char *key) {
	setting.present = domain && domain->contains(key);
	setting.value = setting.present ? domain->getVal(key) : Common::String();
}

static void restoreIOSGamepadControllerSettingValue(const FreescapeEngine::IOSGamepadControllerSetting &setting,
		const Common::String &domainName, const char *key) {
	Common::ConfigManager::Domain *domain = ConfMan.getDomain(domainName);
	if (!domain)
		return;

	if (setting.present)
		ConfMan.set(key, setting.value, domainName);
	else if (domain->contains(key))
		ConfMan.removeKey(key, domainName);
}
#endif

bool isEncodedCPCDirectColor(uint8 index) {
	return index >= 64 && index < 96;
}

uint8 encodeCPCDirectColor(uint8 index) {
	assert(index < 32);
	return index + 64;
}

uint8 decodeCPCDirectColor(uint8 index) {
	assert(isEncodedCPCDirectColor(index));
	return index - 64;
}

byte getCPCPixelMode1(byte cpc_byte, int index) {
	if (index == 0)
		return ((cpc_byte & 0x08) >> 2) | ((cpc_byte & 0x80) >> 7);
	else if (index == 1)
		return ((cpc_byte & 0x04) >> 1) | ((cpc_byte & 0x40) >> 6);
	else if (index == 2)
		return (cpc_byte & 0x02)        | ((cpc_byte & 0x20) >> 5);
	else if (index == 3)
		return ((cpc_byte & 0x01) << 1) | ((cpc_byte & 0x10) >> 4);
	else
		error("Invalid index %d requested", index);
}

byte getCPCPixelMode0(byte cpc_byte, int index) {
	if (index == 0) {
		// Extract Pixel 0 from the byte
		return ((cpc_byte & 0x02) << 2) |  // Bit 1 -> Bit 3 (MSB)
		       ((cpc_byte & 0x20) >> 3) |  // Bit 5 -> Bit 2
		       ((cpc_byte & 0x08) >> 2) |  // Bit 3 -> Bit 1
		       ((cpc_byte & 0x80) >> 7);   // Bit 7 -> Bit 0 (LSB)
	} else if (index == 2) {
		// Extract Pixel 1 from the byte
		return ((cpc_byte & 0x01) << 3) |  // Bit 0 -> Bit 3 (MSB)
		       ((cpc_byte & 0x10) >> 2) |  // Bit 4 -> Bit 2
		       ((cpc_byte & 0x04) >> 1) |  // Bit 2 -> Bit 1
		       ((cpc_byte & 0x40) >> 6);   // Bit 6 -> Bit 0 (LSB)
	} else {
		error("Invalid index %d requested", index);
	}
}

byte getCPCPixel(byte cpc_byte, int index, bool mode1) {
	if (mode1)
		return getCPCPixelMode1(cpc_byte, index);
	else
		return getCPCPixelMode0(cpc_byte, index);
}

FreescapeEngine::FreescapeEngine(OSystem *syst, const ADGameDescription *gd)
	: Engine(syst), _gameDescription(gd), _gfx(nullptr), _sound(nullptr) {
	if (!ConfMan.hasKey("render_mode") || ConfMan.get("render_mode").empty())
		_renderMode = Common::kRenderEGA;
	else
		_renderMode = Common::parseRenderMode(ConfMan.get("render_mode"));

	_binaryBits = 0;
	if (_renderMode == Common::kRenderHercG) {
		_screenW = 720;
		_screenH = 348;
	} else {
		_screenW = 320;
		_screenH = 200;
	}

	if (isAmiga()) {
		_renderMode = Common::kRenderAmiga;
	} else if (isAtariST()) {
		_renderMode = Common::kRenderAtariST;
	} else if (isCPC()) {
		_renderMode = Common::kRenderCPC;
	} else if (isSpectrum()) {
		_renderMode = Common::kRenderZX;
	} else if (isC64()) {
		_renderMode = Common::kRenderC64;
	}

	_variant = gd->flags;

	_language = Common::parseLanguage(ConfMan.get("language"));

	if (!Common::parseBool(ConfMan.get("prerecorded_sounds"), _usePrerecordedSounds))
		error("Failed to parse bool from prerecorded_sounds option");

	if (!Common::parseBool(ConfMan.get("extended_timer"), _useExtendedTimer))
		error("Failed to parse bool from extended_timer option");

	if (!Common::parseBool(ConfMan.get("disable_demo_mode"), _disableDemoMode))
		error("Failed to parse bool from disable_demo_mode option");

	if (!Common::parseBool(ConfMan.get("disable_sensors"), _disableSensors))
		error("Failed to parse bool from disable_sensors option");

	if (!Common::parseBool(ConfMan.get("disable_falling"), _disableFalling))
		error("Failed to parse bool from disable_falling option");

	if (!Common::parseBool(ConfMan.get("invert_y"), _invertY))
		error("Failed to parse bool from invert_y option");

	_smoothMovement = false;
	if (!Common::parseBool(ConfMan.get("smooth_movement"), _smoothMovement))
		error("Failed to parse bool from smooth_movement option");

	_useWASDControls = false;
	if (ConfMan.hasKey("wasd_controls"))
		Common::parseBool(ConfMan.get("wasd_controls"), _useWASDControls);

	_debugSimulateTouchscreen = ConfMan.hasKey("debug_touchscreen") && ConfMan.getBool("debug_touchscreen");

	if (isDriller() || isSpaceStationOblivion() || isDark())
		_smoothMovement = false;

	_gameStateControl = kFreescapeGameStateStart;
	_startArea = 0;
	_startEntrance = 0;
	_endArea = 0;
	_endEntrance = 0;
	_currentArea = nullptr;
	_gotoExecuted = false;
	_rotation = Math::Vector3d(0, 0, 0);
	_position = Math::Vector3d(0, 0, 0);
	_lastPosition = Math::Vector3d(0, 0, 0);
	_hasFallen = false;
	_isCollidingWithWall = false;
	_isSteppingUp = false;
	_isFalling = false;
	_maxFallingDistance = 64;
	_velocity = Math::Vector3d(0, 0, 0);
	_cameraFront = Math::Vector3d(0, 0, 0);
	_cameraRight = Math::Vector3d(0, 0, 0);
	_yaw = 0;
	_pitch = 0;
	_roll = 0;
	_upVector = Math::Vector3d(0, 1, 0);
	_mouseSensitivity = 0.25f;
	_demoMode = false;
	_shootMode = false;
	_demoIndex = 0;
	_currentDemoInputCode = 0;
	_currentDemoInputRepetition = 0;
	_currentDemoMousePosition = _crossairPosition;
	_flyMode = false;
	_noClipMode = false;
	_cellMovement = nullptr;
	_cellStepTravel = 0;
	_cellStepCollided = 0;
	_cellStepFace = false;
	_cellStepBlocked = false;
	_cellStepArea = nullptr;
	_cameraHeight = 0;
	_moveForward = false;
	_moveBackward = false;
	_strafeLeft = false;
	_strafeRight = false;
	_moveUp = false;
	_moveDown = false;
	_stereoMode = false;
	_playerWasCrushed = false;
	_forceEndGame = false;
	_syncSound = false;
	_firstSound = false;
	_playerHeightNumber = 1;
	_playerHeightMaxNumber = 1;
	_angleRotationIndex = 0;

	// TODO: this is not the same for every game
	_playerStepIndex = 6;
	_savedPlayerStepIndex = -1;
	_playerSteps.push_back(1);
	_playerSteps.push_back(2);
	_playerSteps.push_back(5);
	_playerSteps.push_back(10);
	_playerSteps.push_back(25);
	_playerSteps.push_back(50);
	_playerSteps.push_back(100);

	_border = nullptr;
	_title = nullptr;
	_background = nullptr;
	_titleTexture = nullptr;
	_borderTexture = nullptr;
	_skyTexture = nullptr;
	_uiTexture = nullptr;
	_fontLoaded = false;
	_dataBundle = nullptr;
	_extraBuffer = nullptr;
	_inWaitLoop = false;

	_lastFrame = 0;
	// The near clip plane of 2 is useful for Driller and Dark Side as they have open spaces without too much
	// close-up detail. Other games need a smaller value to avoid clipping of nearby objects
	_nearClipPlane = (isDriller() || isDark()) ? 2 : 0.5;
	_farClipPlane = 8192 + 1802; // Added some extra distance to avoid flickering
	_fieldOfView = 75.0f;
	_viewAspectRatio = isCastle() ? 1.6f : 2.18f;

	// These depends on the specific game
	_playerHeight = 0;
	_playerWidth = 0;
	_playerDepth = 0;
	_stepUpDistance = 0;
	_colorNumber = 0;

	_soundIndexShoot = 1;
	_soundIndexCollide = -1;
	_soundIndexFall = -1;
	_soundIndexStepUp = -1;
	_soundIndexStepDown = -1;
	_soundIndexMenu = -1;
	_soundIndexStart = -1;
	_soundIndexAreaChange = -1;
	_soundIndexHit = -1;

	_soundIndexNoShield = -1;
	_soundIndexNoEnergy = -1;
	_soundIndexFallen = -1;
	_soundIndexTimeout = -1;
	_soundIndexForceEndGame = -1;
	_soundIndexCrushed = -1;
	_soundIndexMissionComplete = -1;

	_fullscreenViewArea = Common::Rect(0, 0, _screenW, _screenH);
	_viewArea = _fullscreenViewArea;
	_rnd = new Common::RandomSource("freescape");
	_gfx = nullptr;
	_savedScreen = nullptr;

	_timerStarted = false;
	_initialCountdown = 0;
	_countdown = 0;
	_ticks = 0;
	_ticksFromEnd = 0;
	_lastTick = -1;
	_lastMovementConditionsTick = -1;
	_lastMinute = -1;
	_frameLimiter = nullptr;
	_vsyncEnabled = false;
	_executingGlobalCode = false;

	_underFireFrames = 0;
	_shootingFrames = 0;
	_delayedShootObject = nullptr;
	_delayedShootAreaID = 0;
	_avoidRenderingFrames = 0;
	_endGamePlayerEndArea = false;
	_endGameKeyPressed = false;
	_endGameDelayTicks = 0;

	_maxShield = 63;
	_maxEnergy = 63;
	_gameStateBits = 0;
	_eventManager = new EventManagerWrapper(g_system->getEventManager());

#ifdef IPHONE
	_iosGamepadControllerSettingsSaved = false;
	clearIOSGamepadControllerSetting(_iosGamepadController);
	clearIOSGamepadControllerSetting(_iosGamepadControllerMinimalLayout);
	clearIOSGamepadControllerSetting(_iosGamepadControllerDirectionalInput);
#endif
	g_freescape = this;
	g_debugger = new Debugger(g_freescape);
	setDebugger(g_debugger);
}

bool FreescapeEngine::isTouchscreenActive() const {
	return _debugSimulateTouchscreen || g_system->hasFeature(OSystem::kFeatureTouchscreen);
}

void FreescapeEngine::setIOSGamepadControllerEnabled(bool enabled) {
#ifdef IPHONE
	if (!_iosGamepadControllerSettingsSaved) {
		_iosGamepadControllerDomain = ConfMan.getActiveDomainName();
		if (_iosGamepadControllerDomain.empty())
			return;

		const Common::ConfigManager::Domain *domain = ConfMan.getDomain(_iosGamepadControllerDomain);
		saveIOSGamepadControllerSetting(_iosGamepadController, domain, kIOSGamepadControllerKey);
		saveIOSGamepadControllerSetting(_iosGamepadControllerMinimalLayout, domain, kIOSGamepadControllerMinimalLayoutKey);
		saveIOSGamepadControllerSetting(_iosGamepadControllerDirectionalInput, domain, kIOSGamepadControllerDirectionalInputKey);
		_iosGamepadControllerSettingsSaved = true;
	}

	if (_iosGamepadControllerDomain.empty())
		return;

	ConfMan.setBool(kIOSGamepadControllerKey, enabled, _iosGamepadControllerDomain);
	if (enabled) {
		ConfMan.setBool(kIOSGamepadControllerMinimalLayoutKey, true, _iosGamepadControllerDomain);
		ConfMan.setInt(kIOSGamepadControllerDirectionalInputKey, kIOSGamepadControllerDirectionalInputDpad, _iosGamepadControllerDomain);
	}
	g_system->applyBackendSettings();
#else
	(void)enabled;
#endif
}

void FreescapeEngine::restoreIOSGamepadControllerSettings() {
#ifdef IPHONE
	if (!_iosGamepadControllerSettingsSaved)
		return;

	restoreIOSGamepadControllerSettingValue(_iosGamepadController, _iosGamepadControllerDomain, kIOSGamepadControllerKey);
	restoreIOSGamepadControllerSettingValue(_iosGamepadControllerMinimalLayout, _iosGamepadControllerDomain, kIOSGamepadControllerMinimalLayoutKey);
	restoreIOSGamepadControllerSettingValue(_iosGamepadControllerDirectionalInput, _iosGamepadControllerDomain, kIOSGamepadControllerDirectionalInputKey);
	g_system->applyBackendSettings();

	clearIOSGamepadControllerSetting(_iosGamepadController);
	clearIOSGamepadControllerSetting(_iosGamepadControllerMinimalLayout);
	clearIOSGamepadControllerSetting(_iosGamepadControllerDirectionalInput);
	_iosGamepadControllerDomain.clear();
	_iosGamepadControllerSettingsSaved = false;
#endif
}

FreescapeEngine::~FreescapeEngine() {
	restoreIOSGamepadControllerSettings();

	removeTimers();
	delete _rnd;
	delete _sound;

	if (_title && _title != _border) {
		_title->free();
		delete _title;
	}

	if (_border) {
		_border->free();
		delete _border;
	}

	if (_background) {
		_background->free();
		delete _background;
	}

	if (_gfx->_isAccelerated) {
		delete _borderTexture;
		delete _uiTexture;
		delete _titleTexture;
		delete _skyTexture;
	}

	for (auto &it : _areaMap) {
		delete it._value;
	}

	delete _gfx;
	delete _dataBundle;
	delete _cellMovement;

	for (auto &it : _indicators) {
		it->free();
		delete it;
	}

	if (_savedScreen) {
		_savedScreen->free();
		delete _savedScreen;
	}

	if (_extraBuffer)
		free(_extraBuffer);
	_extraBuffer = nullptr;
}

void FreescapeEngine::drawBorder() {
	if (!_border)
		return;

	_gfx->setViewport(_fullscreenViewArea);
	assert(_borderTexture);
	_gfx->drawTexturedRect2D(_fullscreenViewArea, _fullscreenViewArea, _borderTexture);
	_gfx->setViewport(_viewArea);
}

void FreescapeEngine::drawTitle() {
	_gfx->setViewport(_fullscreenViewArea);
	if (_title) {
		if (!_titleTexture) {
			Graphics::Surface *title = _gfx->convertImageFormatIfNecessary(_title);
			_titleTexture = _gfx->createTexture(title);
			title->free();
			delete title;
		}
		_gfx->drawTexturedRect2D(_fullscreenViewArea, _fullscreenViewArea, _titleTexture);
	}
	_gfx->setViewport(_viewArea);
}

static uint8 kCosineSineTable [72][2] {
	// Each "dw" contains (cos, sin) (one byte each):
	// [-64, 64]
	// 72 steps is a whole turn.
	{ 0x40, 0x00 }, { 0x40, 0x06 }, { 0x3f, 0x0b }, { 0x3e, 0x11 },
	{ 0x3c, 0x16 }, { 0x3a, 0x1b }, { 0x37, 0x20 }, { 0x34, 0x25 },
	{ 0x31, 0x29 }, { 0x2d, 0x2d }, { 0x29, 0x31 }, { 0x25, 0x34 },
	{ 0x20, 0x37 }, { 0x1b, 0x3a }, { 0x16, 0x3c }, { 0x11, 0x3e },
	{ 0x0b, 0x3f }, { 0x06, 0x40 }, { 0x00, 0x40 }, { 0xfa, 0x40 },
	{ 0xf5, 0x3f }, { 0xef, 0x3e }, { 0xea, 0x3c }, { 0xe5, 0x3a },
	{ 0xe0, 0x37 }, { 0xdb, 0x34 }, { 0xd7, 0x31 }, { 0xd3, 0x2d },
	{ 0xcf, 0x29 }, { 0xcc, 0x25 }, { 0xc9, 0x20 }, { 0xc6, 0x1b },
	{ 0xc4, 0x16 }, { 0xc2, 0x11 }, { 0xc1, 0x0b }, { 0xc0, 0x06 },
	{ 0xc0, 0x00 }, { 0xc0, 0xfa }, { 0xc1, 0xf5 }, { 0xc2, 0xef },
	{ 0xc4, 0xea }, { 0xc6, 0xe5 }, { 0xc9, 0xe0 }, { 0xcc, 0xdb },
	{ 0xcf, 0xd7 }, { 0xd3, 0xd3 }, { 0xd7, 0xcf }, { 0xdb, 0xcc },
	{ 0xe0, 0xc9 }, { 0xe5, 0xc6 }, { 0xea, 0xc4 }, { 0xef, 0xc2 },
	{ 0xf5, 0xc1 }, { 0xfa, 0xc0 }, { 0x00, 0xc0 }, { 0x06, 0xc0 },
	{ 0x0b, 0xc1 }, { 0x11, 0xc2 }, { 0x16, 0xc4 }, { 0x1b, 0xc6 },
	{ 0x20, 0xc9 }, { 0x25, 0xcc }, { 0x29, 0xcf }, { 0x2d, 0xd3 },
	{ 0x31, 0xd7 }, { 0x34, 0xdb }, { 0x37, 0xe0 }, { 0x3a, 0xe5 },
	{ 0x3c, 0xea }, { 0x3e, 0xef }, { 0x3f, 0xf5 }, { 0x40, 0xfa }
};

// Taken from the Myst 3 codebase, it should be abstracted
Math::Vector3d FreescapeEngine::directionToVector(float pitch, float heading, bool useTable) {
	Math::Vector3d v;

	if (useTable) {
		int pitchInt = (int)pitch;
		int headingInt = (int)heading;

		if (pitchInt < 0)
			pitchInt = 360 + pitchInt;
		if (pitchInt == 360)
			pitchInt = 0;

		if (headingInt < 0)
			headingInt = 360 + headingInt;
		if (headingInt == 360)
			headingInt = 0;

		int headingIndex = headingInt / 5;
		int pitchIndex = pitchInt / 5;

		v.setValue(0, ((int8)kCosineSineTable[pitchIndex][0] / 64.0) * ((int8)kCosineSineTable[headingIndex][0] / 64.0));
		v.setValue(1, (int8)kCosineSineTable[pitchIndex][1] / 64.0);
		v.setValue(2, ((int8)kCosineSineTable[pitchIndex][0] / 64.0) * (int8)kCosineSineTable[headingIndex][1] / 64.0);
	} else {
		float radHeading = Math::deg2rad(heading);
		float radPitch = Math::deg2rad(pitch);

		v.setValue(0, cos(radPitch) * cos(radHeading));
		v.setValue(1, sin(radPitch));
		v.setValue(2, cos(radPitch) * sin(radHeading));
	}
	v.normalize();
	return v;
}

void FreescapeEngine::centerCrossair() {
	_crossairPosition.x = _viewArea.left + _viewArea.width() / 2;
	_crossairPosition.y = _viewArea.top + _viewArea.height() / 2;
	_currentDemoMousePosition = _crossairPosition;
}

void FreescapeEngine::checkSensors() {
	if (_disableSensors)
		return;

	if (_lastTick == _ticks)
		return;

	_lastTick = _ticks;
	for (auto &it : _sensors) {
		Sensor *sensor = (Sensor *)it;
		bool playerDetected = sensor->playerDetected(_position, _currentArea);
		if (playerDetected) {
			if (_ticks % sensor->_firingInterval == 0) {
				if (_underFireFrames <= 0)
					_underFireFrames = 4;
				takeDamageFromSensor();
			}
		}
		sensor->shouldShoot(playerDetected);
	}
}

void FreescapeEngine::drawSensorShoot(Sensor *sensor) {}

void FreescapeEngine::flashScreen(int backgroundColor) {
	if (isCPC()) {
		if (backgroundColor >= 32 && !isEncodedCPCDirectColor(backgroundColor))
			return;
	} else if (backgroundColor >= 16) {
		return;
	}

	remapBackground(backgroundColor);
	drawFrame();
	_currentArea->unremapColor(_currentArea->_usualBackgroundColor);
	_currentArea->unremapColor(_currentArea->_skyColor);
}

void FreescapeEngine::remapBackground(int color) {
	// Amiga and Atari ST remaps hold packed colors, as SPFX writes them, not palette indices
	if (isAmiga() || isAtariST())
		color = spfxBasePaletteColor(this, color);
	_currentArea->remapColor(_currentArea->_usualBackgroundColor, color);
	_currentArea->remapColor(_currentArea->_skyColor, color);
}

void FreescapeEngine::takeDamageFromSensor() {
	if (_gameStateVars[k8bitVariableShield] > 0)
		_gameStateVars[k8bitVariableShield]--;
}

void FreescapeEngine::clearBackground() {
	_gfx->clear(0, 0, 0, true);
	_gfx->setViewport(_fullscreenViewArea);
	_gfx->drawBackground(_currentArea->_usualBackgroundColor);
	_gfx->setViewport(_viewArea);
}

void FreescapeEngine::drawBackground() {
	clearBackground();
	_gfx->drawBackground(_currentArea->_skyColor);
}

static bool rayAabbDistance(const Math::Vector3d &origin, const Math::Vector3d &direction, const Math::AABB &aabb, float &distance) {
	const float originValues[3] = { origin.x(), origin.y(), origin.z() };
	const float directionValues[3] = { direction.x(), direction.y(), direction.z() };
	const float minValues[3] = { aabb.getMin().x(), aabb.getMin().y(), aabb.getMin().z() };
	const float maxValues[3] = { aabb.getMax().x(), aabb.getMax().y(), aabb.getMax().z() };
	float tMin = 0.0f;
	float tMax = FLT_MAX;

	for (int i = 0; i < 3; i++) {
		if (ABS(directionValues[i]) < 0.0001f) {
			if (originValues[i] < minValues[i] || originValues[i] > maxValues[i])
				return false;
			continue;
		}

		float t1 = (minValues[i] - originValues[i]) / directionValues[i];
		float t2 = (maxValues[i] - originValues[i]) / directionValues[i];
		if (t1 > t2)
			SWAP(t1, t2);

		tMin = MAX(tMin, t1);
		tMax = MIN(tMax, t2);
		if (tMin > tMax)
			return false;
	}

	if (tMax < 0.0f)
		return false;

	distance = tMin > 0.0f ? tMin : tMax;
	return true;
}

static float getStereoAreaSize(FreescapeEngine *engine) {
	if (!engine->_currentArea)
		return engine->_farClipPlane;

	Math::AABB areaBounds;
	ObjectMap *objectsByID = engine->_currentArea->getObjectsByID();
	for (auto &it : *objectsByID) {
		Object *obj = it._value;
		if (!obj || obj->isDestroyed() || obj->isInvisible() || !obj->isGeometric() || !obj->_boundingBox.isValid())
			continue;

		areaBounds.expand(obj->_boundingBox.getMin());
		areaBounds.expand(obj->_boundingBox.getMax());
	}

	const int areaScale = MAX<int>(engine->_currentArea->getScale(), 1);
	if (!areaBounds.isValid())
		return 800.0f / areaScale;

	Math::Vector3d size = areaBounds.getSize();
	float horizontalSize = MAX(size.x(), size.z());
	return MAX(horizontalSize, size.length() * 0.5f);
}

static float getStereoConvergence(FreescapeEngine *engine) {
	const int areaScale = MAX<int>(engine->_currentArea ? engine->_currentArea->getScale() : 1, 1);
	float areaSize = getStereoAreaSize(engine);

	return CLIP(areaSize * 0.55f, 120.0f / areaScale, 1200.0f / areaScale);
}

static float getStereoMaxSeparation(FreescapeEngine *engine, float convergence) {
	const int areaScale = MAX<int>(engine->_currentArea ? engine->_currentArea->getScale() : 1, 1);
	float maxSeparation = CLIP(2.0f / areaScale, 0.08f, 1.5f);

	return MIN(maxSeparation, convergence * 0.02f);
}

static float getStereoForegroundDistance(FreescapeEngine *engine, float convergence) {
	const int areaScale = MAX<int>(engine->_currentArea ? engine->_currentArea->getScale() : 1, 1);
	float areaSize = getStereoAreaSize(engine);
	float foregroundDistance = MIN(convergence * 0.7f, areaSize * 0.25f);

	return CLIP(foregroundDistance, 60.0f / areaScale, 500.0f / areaScale);
}

static float getStereoViewDistance(FreescapeEngine *engine, float fov, float aspectRatio) {
	if (!engine->_currentArea)
		return engine->_farClipPlane;

	float nearest = engine->_farClipPlane;
	Math::Vector3d front = engine->_cameraFront.getNormalized();
	Math::Vector3d up = engine->_upVector.getNormalized();
	Math::Vector3d right = Math::Vector3d::crossProduct(front, up).getNormalized();
	const float horizontalScale = tan(Math::deg2rad(fov) / 2);
	const float verticalScale = horizontalScale / aspectRatio;
	const float samples[][2] = {
		{ 0.0f, 0.0f },
		{ -0.75f, 0.0f },
		{ 0.75f, 0.0f },
		{ 0.0f, -0.65f },
		{ 0.0f, 0.65f },
		{ -0.55f, -0.45f },
		{ 0.55f, -0.45f },
		{ -0.55f, 0.45f },
		{ 0.55f, 0.45f }
	};
	ObjectMap *objectsByID = engine->_currentArea->getObjectsByID();
	for (auto &it : *objectsByID) {
		Object *obj = it._value;
		if (!obj || obj->isDestroyed() || obj->isInvisible() || !obj->isGeometric() || !obj->_boundingBox.isValid())
			continue;

		for (uint i = 0; i < ARRAYSIZE(samples); i++) {
			Math::Vector3d direction = (front + right * (samples[i][0] * horizontalScale) + up * (samples[i][1] * verticalScale)).getNormalized();
			float distance = 0.0f;
			if (rayAabbDistance(engine->_position, direction, obj->_boundingBox, distance))
				nearest = MIN(nearest, distance);
		}
	}

	return MAX(nearest, engine->_nearClipPlane);
}

static float getStereoSeparation(FreescapeEngine *engine, float fov, float aspectRatio, float convergence, float maxSeparation) {
	const float maxDisparity = 6.0f;
	float nearest = getStereoViewDistance(engine, fov, aspectRatio);
	if (nearest >= convergence)
		return maxSeparation;

	float focalLength = (engine->_viewArea.width() * 0.5f) / tan(Math::deg2rad(fov) / 2);
	float denominator = 2.0f * focalLength * (1.0f / nearest - 1.0f / convergence);
	if (denominator <= 0.0f)
		return maxSeparation;

	return MIN(maxSeparation, maxDisparity / denominator);
}

Math::Vector3d FreescapeEngine::getCameraRenderPosition() {
	Math::Vector3d position = _position;
	// Smooth movement under the original's rules eases the eyes to their height
	if (_smoothMovement && _cellMovement && !_noClipMode && _cellStepArea == _currentArea)
		position.y() = _cameraHeight;
	// Keep the eye off wall surfaces so the near plane never crosses them; collisions still use _position.
	if (isCastle() && !_noClipMode)
		return _currentArea->separateCameraFromWall(position, _nearClipPlane + 1.0f);
	return position;
}

void FreescapeEngine::drawFrame() {
	_gfx->updateColorCycling();
	int farClipPlane = _farClipPlane;
	if (_currentArea->isOutside())
		farClipPlane *= 100;

	if (_stereoMode) {
		drawFrameStereo(farClipPlane);
		return;
	}

	const float fov = _fieldOfView;
	float aspectRatio = _viewAspectRatio;

	Math::Vector3d renderPosition = getCameraRenderPosition();

	_gfx->updateProjectionMatrix(fov, aspectRatio, _nearClipPlane, farClipPlane);
	_gfx->positionCamera(renderPosition, renderPosition + _cameraFront, _roll);

	if (_underFireFrames > 0) {
		int underFireColor = _currentArea->_underFireBackgroundColor;

		if (isDriller() && (isDOS() || isAmiga() || isAtariST()))
			underFireColor = 1;
		else if (isDark() && (isDOS() || isAmiga() || isAtariST())) {
			if (_renderMode == Common::kRenderCGA)
				underFireColor = 3;
			else
				underFireColor = 4;
		}

		remapBackground(underFireColor);
	}

	drawBackground();
	if (_avoidRenderingFrames == 0) { // Avoid rendering inside objects
		if (_currentArea->hasDrawableObjects())
			_currentArea->draw(_gfx, _ticks / 10, renderPosition, _cameraFront, _roll, false, fov, aspectRatio, _nearClipPlane, farClipPlane);
		// Once per tick: these conditions can redraw the frame themselves (flashScreen())
		if (_gameStateControl == kFreescapeGameStatePlaying && _currentArea->hasActiveGroups() &&
		    _ticks % 50 == 0 && _ticks != _lastMovementConditionsTick) {
			_lastMovementConditionsTick = _ticks;
			executeMovementConditions();
		}
	} else
		_avoidRenderingFrames--;

	if (_underFireFrames > 0) {
		for (auto &it : _sensors) {
			Sensor *sensor = (Sensor *)it;
			if (it->isDestroyed() || it->isInvisible())
				continue;
			if (isCastle() || sensor->isShooting())
				drawSensorShoot(sensor);
		}
		_underFireFrames--;

		if (_underFireFrames == 0) {
			_currentArea->unremapColor(_currentArea->_usualBackgroundColor);
			_currentArea->unremapColor(_currentArea->_skyColor);
		}
	}

	if (_shootingFrames > 0) {
		_gfx->setViewport(_fullscreenViewArea);
		if (isDriller() || isDark())
			_gfx->renderPlayerShootRay(0, _crossairPosition, _viewArea);
		else
			_gfx->renderPlayerShootBall(0, _crossairPosition, _shootingFrames, _viewArea);

		_gfx->setViewport(_viewArea);
		_shootingFrames--;
	}

	drawBorder();
	drawUI();
}

void FreescapeEngine::drawFrameStereo(int farClipPlane) {
	const float fov = _fieldOfView;
	float aspectRatio = _viewAspectRatio;

	Math::Vector3d renderPosition = getCameraRenderPosition();

	const float stereoConvergence = getStereoConvergence(this);
	const float stereoMaxSeparation = getStereoMaxSeparation(this, stereoConvergence);
	const float stereoForegroundDistance = getStereoForegroundDistance(this, stereoConvergence);
	_gfx->setStereoParameters(getStereoSeparation(this, fov, aspectRatio, stereoConvergence, stereoMaxSeparation), stereoConvergence);

	if (_underFireFrames > 0) {
		int underFireColor = _currentArea->_underFireBackgroundColor;

		if (isDriller() && (isDOS() || isAmiga() || isAtariST()))
			underFireColor = 1;
		else if (isDark() && (isDOS() || isAmiga() || isAtariST())) {
			if (_renderMode == Common::kRenderCGA)
				underFireColor = 3;
			else
				underFireColor = 4;
		}

		remapBackground(underFireColor);
	}

	_gfx->setStereoEye(Renderer::kStereoEyeNone);
	_gfx->clear(0, 0, 0, true);
	_gfx->setStereoEye(Renderer::kStereoEyeFlatAnaglyph);
	_gfx->updateProjectionMatrix(fov, aspectRatio, _nearClipPlane, farClipPlane);
	_gfx->positionCamera(renderPosition, renderPosition + _cameraFront, _roll);

	drawBackground();
	if (_avoidRenderingFrames == 0 && _currentArea->hasDrawableObjects())
		_currentArea->drawDepthLayer(_gfx, _ticks / 10, renderPosition, _cameraFront, _roll, false, Area::kRenderDepthBackground, stereoForegroundDistance, fov, aspectRatio, _nearClipPlane, farClipPlane);

	for (int pass = 0; pass < 2; pass++) {
		_gfx->setStereoEye(pass == 0 ? Renderer::kStereoEyeLeft : Renderer::kStereoEyeRight);
		_gfx->updateProjectionMatrix(fov, aspectRatio, _nearClipPlane, farClipPlane);
		_gfx->positionCamera(renderPosition, renderPosition + _cameraFront, _roll);

		_gfx->clearDepthBuffer();

		if (_avoidRenderingFrames == 0 && _currentArea->hasDrawableObjects()) // Avoid rendering inside objects
			_currentArea->drawDepthLayer(_gfx, _ticks / 10, renderPosition, _cameraFront, _roll, false, Area::kRenderDepthForeground, stereoForegroundDistance, fov, aspectRatio, _nearClipPlane, farClipPlane);

		if (_underFireFrames > 0) {
			for (auto &it : _sensors) {
				Sensor *sensor = (Sensor *)it;
				if (it->isDestroyed() || it->isInvisible())
					continue;
				if (isCastle() || sensor->isShooting())
					drawSensorShoot(sensor);
			}
		}

		if (_shootingFrames > 0) {
			_gfx->setViewport(_fullscreenViewArea);
			if (isDriller() || isDark())
				_gfx->renderPlayerShootRay(0, _crossairPosition, _viewArea);
			else
				_gfx->renderPlayerShootBall(0, _crossairPosition, _shootingFrames, _viewArea);

			_gfx->setViewport(_viewArea);
		}
	}
	_gfx->setStereoEye(Renderer::kStereoEyeNone);

	if (_avoidRenderingFrames == 0) {
		if (_gameStateControl == kFreescapeGameStatePlaying &&
		    _currentArea->hasActiveGroups() && _ticks % 50 == 0)
			executeMovementConditions();
	} else
		_avoidRenderingFrames--;

	if (_underFireFrames > 0) {
		_underFireFrames--;
		if (_underFireFrames == 0) {
			_currentArea->unremapColor(_currentArea->_usualBackgroundColor);
			_currentArea->unremapColor(_currentArea->_skyColor);
		}
	}

	if (_shootingFrames > 0)
		_shootingFrames--;

	drawBorder();
	drawUI();
}

void FreescapeEngine::pressedKey(const int keycode) {}

void FreescapeEngine::releasedKey(const int keycode) {}

void FreescapeEngine::resetInput() {
	_shootMode = false;
	centerCrossair();
	warpMouseToCrossair();
	_eventManager->purgeMouseEvents();
	_eventManager->purgeKeyboardEvents();
	rotate(0, 0, 0);
}

Common::Point FreescapeEngine::crossairPosToMousePos(const Common::Point &crossairPos) {
	Common::Point mousePos;
	mousePos.x = g_system->getWidth() * crossairPos.x / _screenW;
	mousePos.y = g_system->getHeight() * crossairPos.y / _screenH;
	return mousePos;
}

Common::Point FreescapeEngine::mousePosToCrossairPos(const Common::Point &mousePos) {
	Common::Point crossairPos;
	crossairPos.x = _screenW * mousePos.x / g_system->getWidth();
	crossairPos.y = _screenH * mousePos.y / g_system->getHeight();
	return crossairPos;
}

void FreescapeEngine::warpMouseToCrossair() {
	const Common::Point mousePos = crossairPosToMousePos(_crossairPosition);
	g_system->warpMouse(mousePos.x, mousePos.y);
}

void FreescapeEngine::processInput() {
	float currentFrame = g_system->getMillis();
	_lastFrame = currentFrame;

	Common::Event event;
	Common::Point mousePos;

	if (_demoMode && !_demoEvents.empty()) {
		_eventManager->purgeMouseEvents();
		_eventManager->purgeKeyboardEvents();
		_eventManager->pushEvent(_demoEvents.front());
		_demoEvents.remove_at(0);
	}

	while (_eventManager->pollEvent(event)) {
		if (_gameStateControl != kFreescapeGameStatePlaying) {
			if (event.type == Common::EVENT_SCREEN_CHANGED)
				; // Allow event
			else if (_gameStateControl == kFreescapeGameStateEnd
				     && _endGamePlayerEndArea
			         && (event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START)) {
				_endGameKeyPressed = true;
				continue;
			} else if (event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kActionEscape)
				; // Allow event
			else if (event.customType != 0xde00)
				continue;
		}

		if (handleInput(event))
			continue;

		switch (event.type) {
		case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
			if (_hasFallen || _playerWasCrushed)
				break;
			switch (event.customType) {
				case kActionMoveUp:
				_moveForward = true;
				break;
			case kActionMoveDown:
				_moveBackward = true;
				break;
			case kActionMoveLeft:
				_strafeLeft = true;
				break;
			case kActionMoveRight:
				_strafeRight = true;
				break;
			case kActionShoot:
				shoot();
				break;
			case kActionRotateUp:
				rotate(0, _angleRotations[_angleRotationIndex], 0);
				afterTurn();
				break;
			case kActionRotateDown:
				rotate(0, -_angleRotations[_angleRotationIndex], 0);
				afterTurn();
				break;
			case kActionRotateLeft:
				rotate(-_angleRotations[_angleRotationIndex], 0, 0);
				afterTurn();
				break;
			case kActionRotateRight:
				rotate(_angleRotations[_angleRotationIndex], 0, 0);
				afterTurn();
				break;
			case kActionTurnBack:
				rotate(180, 0, 0);
				afterTurn();
				break;
			case kActionToggleClipMode:
				_noClipMode = !_noClipMode;
				_flyMode = _noClipMode;
				break;
			case kActionToggleStereoscopic:
				// Limit this to the ZX Spectrum games for now; their restricted
				// palette survives red/blue channel separation cleanly.
				if (isSpectrum()) {
					_stereoMode = !_stereoMode;
					insertTemporaryMessage(_stereoMode ? "3D ON" : "3D OFF", _countdown - 2);
				}
				break;
			case kActionEscape:
				drawFrame();
				_savedScreen = _gfx->getScreenshot();
				openMainMenuDialog();
				_gfx->computeScreenViewport();
				_savedScreen->free();
				delete _savedScreen;
				_savedScreen = nullptr;
				break;
			case kActionChangeMode:
				playSound(_soundIndexCollide, false, Sound::kTypeMovement);
				_shootMode = !_shootMode;
				centerCrossair();
				if (!_shootMode) {
					g_system->lockMouse(true);
				} else {
					g_system->lockMouse(false);
					warpMouseToCrossair();
					_eventManager->purgeMouseEvents();
					_eventManager->purgeKeyboardEvents();
				}
				break;
			case kActionInfoMenu:
				drawInfoMenu();
				break;
			default:
				pressedKey(event.customType);
				break;
			}
			break;

		case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
			if (_hasFallen || _playerWasCrushed)
				break;
			switch (event.customType) {
			case kActionMoveUp:
				_moveForward = false;
				break;
			case kActionMoveDown:
				_moveBackward = false;
				break;
			case kActionMoveLeft:
				_strafeLeft = false;
				break;
			case kActionMoveRight:
				_strafeRight = false;
				break;
			case kActionRiseOrFlyUp:
				if (!_flyMode && !_cellMovement)
					rise();
				else
					_moveUp = false;
				break;
			case kActionLowerOrFlyDown:
				if (!_flyMode && !_cellMovement)
					lower();
				else
					_moveDown = false;
				break;
			default:
				releasedKey(event.customType);
				break;
			}
			break;

		case Common::EVENT_KEYDOWN:
			if (_hasFallen || _playerWasCrushed)
				break;

			pressedKey(event.kbd.keycode);
			break;

		case Common::EVENT_KEYUP:
			if (_hasFallen || _playerWasCrushed)
				break;

			releasedKey(event.kbd.keycode);
			break;

		case Common::EVENT_QUIT:
		case Common::EVENT_RETURN_TO_LAUNCHER:
			quitGame();
			return;

		case Common::EVENT_SCREEN_CHANGED:
			_gfx->computeScreenViewport();
			_gfx->clear(0, 0, 0, true);
			break;

		case Common::EVENT_MOUSEMOVE:
			if (_hasFallen || _playerWasCrushed)
				break;
			mousePos = event.mouse;

			if (_demoMode)
				g_system->warpMouse(mousePos.x, mousePos.y);

			if (_shootMode) {
				_crossairPosition = _demoMode ? mousePos : mousePosToCrossairPos(mousePos);
			} else {
				// Mouse pointer is locked into the the middle of the screen
				// since we only need the relative movements. This will not affect any touchscreen device
				// so on-screen controls are still accesible
				warpMouseToCrossair();
				if (_invertY)
					event.relMouse.y = -event.relMouse.y;

				_eventManager->purgeMouseEvents();
				rotate(event.relMouse.x * _mouseSensitivity, event.relMouse.y * _mouseSensitivity, 0);
			}
			break;

		case Common::EVENT_LBUTTONDOWN:
			if (_hasFallen || _playerWasCrushed)
				break;
			mousePos = event.mouse;
			{
				bool touchedScreenControls = false;
				mousePos = getNormalizedPosition(mousePos);
				touchedScreenControls = onScreenControls(mousePos);

				if (!touchedScreenControls) {
					if (_viewArea.contains(_shootMode ? _crossairPosition : mousePos))
						shoot();
				}

			}
			break;

		case Common::EVENT_RBUTTONDOWN:
			if (_hasFallen || _playerWasCrushed || !isCastle())
				break;
			activate();
			break;

		default:
			break;
		}
	}
}

Common::Point FreescapeEngine::getNormalizedPosition(Common::Point position) {
	// Retrieve the screen and viewport dimensions
	Common::Point resolution(g_system->getWidth(), g_system->getHeight());

	int32 viewportWidth = MIN<int32>(resolution.x, resolution.y * float(4) / 3);
	int32 viewportHeight = MIN<int32>(resolution.y, resolution.x * float(3) / 4);

	// Calculate pillarbox offset
	int32 offsetX = (resolution.x - viewportWidth) / 2;
	int32 offsetY = (resolution.y - viewportHeight) / 2;

	// Adjust mouse position by removing the offset
	position.x -= offsetX;
	position.y -= offsetY;

	// Scale position to match the 320x200 internal resolution
	position.x = position.x * 320 / viewportWidth;
	position.y = position.y * 200 / viewportHeight;

	return position;
}

bool FreescapeEngine::onScreenControls(Common::Point mouse) {
	return false;
}

void FreescapeEngine::executeMovementConditions() {
	// Only execute "on collision" room/global conditions
	executeLocalGlobalConditions(false, true, false);
}

void FreescapeEngine::updateTimeVariables() {}

void FreescapeEngine::beforeStarting() {}

Common::Error FreescapeEngine::run() {
	_vsyncEnabled = g_system->getFeatureState(OSystem::kFeatureVSync);
	setIOSGamepadControllerEnabled(false);
	_frameLimiter = new Graphics::FrameLimiter(g_system, ConfMan.getInt("engine_speed"));
	// Initialize graphics
	//_screenW = g_system->getWidth();
	//_screenH = g_system->getHeight();
	_gfx = createRenderer(_screenW, _screenH, _renderMode, ConfMan.getBool("authentic_graphics"));
	_crossairPosition.x = _screenW / 2;
	_crossairPosition.y = _screenH / 2;

	// The following error code will force return to launcher
	// but it will not force any other GUI message to be displayed
	if (!_gfx) {
		restoreIOSGamepadControllerSettings();
		return Common::kUserCanceled;
	}

	_gfx->init();

	// Load game data and init game state
	loadDataBundle();
	loadAssets();
	loadColorPalette();

	CursorMan.showMouse(false);
	g_system->lockMouse(true);

	// Simple main event loop
	int saveSlot = ConfMan.getInt("save_slot");
	if (saveSlot == -1)
		titleScreen();
	loadBorder(); // Border is load unmodified
	if (saveSlot == -1)
		borderScreen();
	processBorder(); // Border is processed to use during the game

	if (saveSlot >= 0) { // load the savegame
		initGameState();
		loadGameState(saveSlot);
	}

	CursorMan.showMouse(false);
	g_system->lockMouse(true);
	resetInput();

	while (!shouldQuit()) {
		float currentFrame = g_system->getMillis();
		float deltaTime = (currentFrame - _lastFrame) / 1000.0f;
		_lastFrame = currentFrame;

		if (_gameStateControl == kFreescapeGameStateRestart || _gameStateControl == kFreescapeGameStateStart) {
			initGameState();
			gotoArea(_startArea, _startEntrance);
			g_system->updateScreen();
			debugC(1, kFreescapeDebugMove, "Starting area %d", _currentArea->getAreaID());
			beforeStarting();
			_gameStateControl = kFreescapeGameStatePlaying;
			setIOSGamepadControllerEnabled(true);
		} else if (_gameStateControl == kFreescapeGameStateEnd)
			endGame();

		updateTimeVariables();
		processInput();
		updatePlayerMovement(deltaTime);
		if (_demoMode)
			generateDemoInput();

		checkSensors();
		checkIfPlayerWasCrushed();
		updateScripts();
		drawFrame();

		if (_shootingFrames == 0) {
			// The shot object belongs to the area it was shot in, which the player may have left
			if (_delayedShootObject && _currentArea->getAreaID() != _delayedShootAreaID) {
				debugC(1, kFreescapeDebugMove, "Dropping the shot of object %d from area %d", _delayedShootObject->getObjectID(), _delayedShootAreaID);
				_delayedShootObject = nullptr;
			}
			if (_delayedShootObject) {
				bool rockTravel = isSpectrum() && isCastle() && getGameBit(k8bitGameBitTravelRock);
				// If rock travel is enabled for other platforms than ZX and CPC,
				// then this variable should be false since the game scripts will take care
				executeObjectConditions(_delayedShootObject, true, rockTravel, false);
				executeLocalGlobalConditions(true, false, false); // Only execute "on shot" room/global conditions
				_delayedShootObject = nullptr;
				drawFrame(); // Redraw the frame, in case the script execution took too long
			}
		}

		_gfx->flipBuffer();
		_frameLimiter->delayBeforeSwap();
		g_system->updateScreen();
		_frameLimiter->startFrame();
		if (_vsyncEnabled) // if vsync is enabled, the framelimiter will not work
			g_system->delayMillis(15); // try to target ~60 FPS

		checkIfGameEnded();
	}

	_eventManager->clearExitEvents();
	CursorMan.showMouse(true);
	g_system->lockMouse(false);
	restoreIOSGamepadControllerSettings();
	return Common::kNoError;
}

void FreescapeEngine::endGame() {
	if (_gameStateControl == kFreescapeGameStateEnd) {
		if (_endGameDelayTicks > 0) {
			_endGameDelayTicks--;
			return;
		}
	}

	_shootingFrames = 0;
	_delayedShootObject = nullptr;
	if (_gameStateControl == kFreescapeGameStateEnd && !_endGamePlayerEndArea) {
		_endGamePlayerEndArea = true;
		gotoArea(_endArea, _endEntrance);
	}
}

bool FreescapeEngine::triggerWinCondition() {
	return false;
}

void FreescapeEngine::loadBorder() {
	if (_border) {
		Graphics::Surface *border = _gfx->convertImageFormatIfNecessary(_border);
		_borderTexture = _gfx->createTexture(border);
		border->free();
		delete border;
	}
}

void FreescapeEngine::processBorder() {
	if (_border) {
		if (_borderTexture)
			delete _borderTexture;
		Graphics::Surface *border = _gfx->convertImageFormatIfNecessary(_border);

		uint32 gray = _gfx->_texturePixelFormat.ARGBToColor(0x00, 0xA0, 0xA0, 0xA0);
		border->fillRect(_viewArea, gray);

		// Replace black pixel for transparent ones
		uint32 black = border->format.ARGBToColor(0xFF, 0x00, 0x00, 0x00);
		uint32 transparent = border->format.ARGBToColor(0x00, 0x00, 0x00, 0x00);

		for (int i = 0; i < border->w; i++) {
			for (int j = 0; j < border->h; j++) {
				if (!isCastle() && border->getPixel(i, j) == black)
					border->setPixel(i, j, transparent);
			}
		}

		_borderTexture = _gfx->createTexture(border);
		border->free();
		delete border;
	}
}

bool FreescapeEngine::checkIfGameEnded() {
	if (_gameStateControl != kFreescapeGameStatePlaying)
		return false;

	if (_avoidRenderingFrames > 0)
		return false;

	if (_gameStateVars[k8bitVariableShield] == 0) {
		playSound(_soundIndexNoShield, true);

		if (!_noShieldMessage.empty())
			insertTemporaryMessage(_noShieldMessage, _countdown - 2);
		_gameStateControl = kFreescapeGameStateEnd;
	} else if (_gameStateVars[k8bitVariableEnergy] == 0 && isDriller()) {
		playSound(_soundIndexNoEnergy, true);

		if (!_noEnergyMessage.empty())
			insertTemporaryMessage(_noEnergyMessage, _countdown - 2);
		_gameStateControl = kFreescapeGameStateEnd;
	} else if (_hasFallen) {
		_hasFallen = false;
		playSound(_soundIndexFallen, false);

		if (!_fallenMessage.empty())
			insertTemporaryMessage(_fallenMessage, _countdown - 4);
		_gameStateControl = kFreescapeGameStateEnd;
	} else if (_countdown <= 0) {
		playSound(_soundIndexTimeout, false);

		if (!_timeoutMessage.empty())
			insertTemporaryMessage(_timeoutMessage, _countdown - 4);
		_gameStateControl = kFreescapeGameStateEnd;
	} else if (_playerWasCrushed) {
		playSound(_soundIndexCrushed, true);

		_playerWasCrushed = false;
		if (!_crushedMessage.empty())
			insertTemporaryMessage(_crushedMessage, _countdown - 4);
		_gameStateControl = kFreescapeGameStateEnd;
		// If the player is crushed, there are a few skipped frames
		// so no need to wait for the end of the game
		_endGameDelayTicks = 0;
	} else if (_forceEndGame) {
		playSound(_soundIndexForceEndGame, true);

		_forceEndGame = false;
		if (!_forceEndGameMessage.empty())
			insertTemporaryMessage(_forceEndGameMessage, _countdown - 4);
		_gameStateControl = kFreescapeGameStateEnd;
	}
	return false;
}

void FreescapeEngine::checkIfPlayerWasCrushed() {
	Math::AABB boundingBox = createPlayerAABB(_position, _playerHeight);
	if (!_playerWasCrushed && _currentArea->checkIfPlayerWasCrushed(boundingBox)) {
		_avoidRenderingFrames = 60 * 3;
		_playerWasCrushed = true;
	}
}

void FreescapeEngine::setGameBit(int index) {
	_gameStateBits |= (1 << (index - 1));
}

void FreescapeEngine::clearGameBit(int index) {
	_gameStateBits &= ~(1 << (index - 1));
}

void FreescapeEngine::toggleGameBit(int index) {
	_gameStateBits ^= (1 << (index - 1));
}

uint16 FreescapeEngine::getGameBit(int index) {
	return (_gameStateBits >> (index - 1)) & 1;
}

void FreescapeEngine::initGameState() {
	_endGameDelayTicks = int(2 * 60); // 2.5 seconds at 60 frames per second

	for (int i = 0; i < k8bitMaxVariable; i++) // TODO: check maximum variable
		_gameStateVars[i] = 0;

	for (auto &it : _areaMap)
		it._value->resetArea();

	_gameStateBits = 0;

	_flyMode = false;
	_noClipMode = false;
	_cellStepArea = nullptr;
	_hasFallen = false;
	_playerWasCrushed = false;
	_shootingFrames = 0;
	_delayedShootObject = nullptr;
	_underFireFrames = 0;
	_avoidRenderingFrames = 0;
	_yaw = 0;
	_pitch = 0;
	_roll = 0;

	_moveForward = false;
	_moveBackward = false;
	_strafeLeft = false;
	_strafeRight = false;
	_moveUp = false;
	_moveDown = false;

	_endGameKeyPressed = false;
	_endGamePlayerEndArea = false;

	_demoIndex = 0;
	_demoEvents.clear();

	removeTimers();
	startCountdown(_initialCountdown - 1);
	clearTemporalMessages();
	int seconds, minutes, hours;
	getTimeFromCountdown(seconds, minutes, hours);
	_lastMinute = minutes;
	_exploredAreas.clear();
}

void FreescapeEngine::rotate(float xoffset, float yoffset, float zoffset) {
	_yaw -= xoffset;
	_pitch += yoffset;
	_roll += zoffset;

	// Make sure that when pitch is out of bounds, screen doesn't get flipped
	if (!isDriller()) {
		if (_pitch > 90.0f)
			_pitch = 90.0f;
		else if (_pitch < -89.9f)
			_pitch = -89.9f;
	} else {
		// Driller allowed to rotate pitch up to 360 degrees
		if (_pitch > 360.0f)
			_pitch -= 360.0f;
		if (_pitch < 0.0f)
			_pitch += 360.0f;
	}

	if (_yaw > 360.0f)
		_yaw -= 360.0f;
	if (_yaw < 0.0f)
		_yaw += 360.0f;

	if (_roll > 360.0f)
		_roll -= 360.0f;
	if (_roll < 0.0f)
		_roll += 360.0f;

	onRotate(xoffset, yoffset, zoffset);
	updateCamera();
}

void FreescapeEngine::updateCamera() {
	bool useTable = _demoMode;
	_cameraFront = directionToVector(_pitch, _yaw, useTable);
	// _right = _front x _up;
	Math::Vector3d v = Math::Vector3d::crossProduct(_cameraFront, _upVector);
	v.normalize();
	_cameraRight = v;
}

bool FreescapeEngine::hasFeature(EngineFeature f) const {
	// The TinyGL renderer does not support arbitrary resolutions for now
	bool softRenderer = determinateRenderType() == Graphics::kRendererTypeTinyGL;
	return (f == kSupportsReturnToLauncher) ||
	       (f == kSupportsLoadingDuringRuntime) ||
	       (f == kSupportsSavingDuringRuntime) ||
	       (f == kSupportsArbitraryResolutions && !softRenderer);
}

Common::Error FreescapeEngine::loadGameStream(Common::SeekableReadStream *stream) {

	uint16 areaID = stream->readUint16LE();
	for (int i = 0; i < 3; i++)
		_position.setValue(i, stream->readFloatLE());

	for (int i = 0; i < 3; i++)
		_rotation.setValue(i, stream->readFloatLE());

	_yaw = stream->readFloatLE();
	_pitch = stream->readFloatLE();

	// Level state
	for (uint i = 0; i < _gameStateVars.size(); i++) {
		uint16 key = stream->readUint16LE();
		_gameStateVars[key] = stream->readUint32LE();
	}

	_gameStateBits = stream->readUint32LE();

	for (uint i = 0; i < _areaMap.size(); i++) {
		uint16 key = stream->readUint16LE();
		assert(_areaMap.contains(key));
		Area *area = _areaMap[key];
		area->loadObjects(stream, _areaMap[255]);
	}

	_flyMode = stream->readByte();
	_noClipMode = false;
	// Reset transient "player has fallen" state. Otherwise, having fallen out
	// of the world before saving (or loading in-game right after a fall)
	// persists and immediately ends the loaded game. Falling also tilts the
	// camera (_roll) in some games and that value is not stored in the save,
	// so reset it as well.
	_hasFallen = false;
	_roll = 0;
	_avoidRenderingFrames = 0;
	_playerHeightNumber = stream->readSint32LE();
	_playerStepIndex = stream->readUint32LE();
	_countdown = stream->readUint32LE();
	_ticks = 0;
	_cellStepArea = nullptr;
	if (!_currentArea || _currentArea->getAreaID() != areaID)
		gotoArea(areaID, -1); // Do not change position nor rotation

	// Refresh the engine-level sensor (turret) cache from the loaded area.
	// gotoArea() is called here with entranceID -1, which does not run
	// traverseEntrance() and therefore does not repopulate _sensors, so the
	// previously visited area's sensors would otherwise leak into the loaded
	// area at the same room coordinates.
	_sensors = _currentArea->getSensors();

	if (isDriller() && _playerHeightNumber == -1) {
		_playerHeight = 2;
	} else {
		int playerHeightIndex = _playerHeightNumber;
		if (playerHeightIndex < 0) {
			warning("Invalid player height index %d in savegame, clamping to 0", playerHeightIndex);
			playerHeightIndex = 0;
		}

		_playerHeight = 32 * (playerHeightIndex + 1) - 16 / float(_currentArea->_scale);
	}
	assert(_playerHeight > 0);
	_gameStateControl = kFreescapeGameStatePlaying;
	setIOSGamepadControllerEnabled(true);
	return loadGameStreamExtended(stream);
}

Common::Error FreescapeEngine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	if (isAutosave)
		return Common::kNoError;

	assert(_currentArea);
	stream->writeUint16LE(_currentArea->getAreaID());

	for (int i = 0; i < 3; i++)
		stream->writeFloatLE(_position.getValue(i));

	for (int i = 0; i < 3; i++)
		stream->writeFloatLE(_rotation.getValue(i));

	stream->writeFloatLE(_yaw);
	stream->writeFloatLE(_pitch);

	// Level state
	for (auto &it : _gameStateVars) {
		stream->writeUint16LE(it._key);
		stream->writeUint32LE(it._value);
	}

	stream->writeUint32LE(_gameStateBits);

	for (auto &it : _areaMap) {
		stream->writeUint16LE(it._key);
		it._value->saveObjects(stream);
	}

	stream->writeByte(_flyMode);
	stream->writeSint32LE(_playerHeightNumber);
	stream->writeUint32LE(_playerStepIndex);
	stream->writeUint32LE(_countdown);
	return saveGameStreamExtended(stream, isAutosave);
}

Common::Error FreescapeEngine::saveGameStreamExtended(Common::WriteStream *stream, bool isAutosave) {
	return Common::kNoError;
}

Common::Error FreescapeEngine::loadGameStreamExtended(Common::SeekableReadStream *stream) {
	return Common::kNoError;
}

void FreescapeEngine::insertTemporaryMessage(const Common::String &message, int deadline) {
	_temporaryMessages.insert_at(0, message);
	_temporaryMessageDeadlines.insert_at(0, deadline);
}

void FreescapeEngine::getLatestMessages(Common::String &message, int &deadline) {
	deadline = _countdown + 1;
	message.clear();
	while (!_temporaryMessages.empty() && deadline > _countdown) {
		message = _temporaryMessages.back();
		deadline = _temporaryMessageDeadlines.back();
		_temporaryMessages.pop_back();
		_temporaryMessageDeadlines.pop_back();
	}
}

void FreescapeEngine::clearTemporalMessages() {
	_temporaryMessages.clear();
	_temporaryMessageDeadlines.clear();
}

void FreescapeEngine::decodeAmigaSprite(Common::SeekableReadStream *file, Graphics::ManagedSurface *surf,
		int dataOffset, int widthWords, int height, byte *palette) {
	for (int y = 0; y < height; y++) {
		for (int col = 0; col < widthWords; col++) {
			int off = dataOffset + (y * widthWords + col) * 8;
			file->seek(off);
			uint16 p0 = file->readUint16BE();
			uint16 p1 = file->readUint16BE();
			uint16 p2 = file->readUint16BE();
			uint16 p3 = file->readUint16BE();
			for (int bit = 0; bit < 16; bit++) {
				byte colorIdx = 0;
				if (p0 & (0x8000 >> bit)) colorIdx |= 1;
				if (p1 & (0x8000 >> bit)) colorIdx |= 2;
				if (p2 & (0x8000 >> bit)) colorIdx |= 4;
				if (p3 & (0x8000 >> bit)) colorIdx |= 8;
				if (colorIdx == 0)
					continue;
				uint32 color = _gfx->_texturePixelFormat.ARGBToColor(0xFF,
					palette[colorIdx * 3], palette[colorIdx * 3 + 1], palette[colorIdx * 3 + 2]);
				surf->setPixel(col * 16 + bit, y, color);
			}
		}
	}
}

byte *FreescapeEngine::getPaletteFromNeoImage(Common::SeekableReadStream *stream, int offset) {
	stream->seek(offset);
	Image::NeoDecoder decoder;
	decoder.loadStream(*stream);
	byte *palette = (byte *)malloc(16 * 3 * sizeof(byte));
	decoder.getPalette().grab(palette, 0, 16);
	return palette;
}

Graphics::ManagedSurface *FreescapeEngine::loadAndConvertNeoImage(Common::SeekableReadStream *stream, int offset, byte *palette) {
	stream->seek(offset);
	Image::NeoDecoder decoder(palette);
	decoder.loadStream(*stream);
	Graphics::ManagedSurface *surface = new Graphics::ManagedSurface();
	surface->copyFrom(*decoder.getSurface());
	surface->convertToInPlace(_gfx->_texturePixelFormat, decoder.getPalette().data(), decoder.getPalette().size());
	return surface;
}

Graphics::ManagedSurface *FreescapeEngine::loadAndConvertDoodleImage(Common::SeekableReadStream *bitmap, Common::SeekableReadStream *color1, Common::SeekableReadStream *color2, byte *palette) {
	Image::DoodleDecoder decoder(palette);
	decoder.loadStreams(*bitmap, *color1, *color2);
	Graphics::ManagedSurface *surface = new Graphics::ManagedSurface();
	surface->copyFrom(*decoder.getSurface());
	surface->convertToInPlace(_gfx->_texturePixelFormat, decoder.getPalette().data(), decoder.getPalette().size());
	return surface;
}


Graphics::ManagedSurface *FreescapeEngine::loadAndConvertScrImage(Common::SeekableReadStream *stream) {
	Image::ScrDecoder decoder;
	decoder.loadStream(*stream);
	Graphics::ManagedSurface *surface = new Graphics::ManagedSurface();
	const Graphics::Surface *decoded = decoder.getSurface();
	surface->create(320, 200, _gfx->_texturePixelFormat);
	surface->simpleBlitFrom(*decoded, Common::Point((320 - decoded->w) / 2, (200 - decoded->h) / 2), Graphics::FLIP_NONE, false, 255, &decoder.getPalette());
	return surface;
}

Graphics::ManagedSurface *FreescapeEngine::loadFrame(Common::SeekableReadStream *file, Graphics::ManagedSurface *surface, int width, int height, uint32 front) {
	for (int i = 0; i < width * height; i++) {
		byte color = file->readByte();
		for (int n = 0; n < 8; n++) {
			int y = i / width;
			int x = (i % width) * 8 + (7 - n);
			if ((color & (1 << n)))
				surface->setPixel(x, y, front);
		}
	}
	return surface;
}

Graphics::ManagedSurface *FreescapeEngine::loadFrameCPCIndexed(Common::SeekableReadStream *file, Graphics::ManagedSurface *surface, int widthBytes, int height) {
	for (int y = 0; y < height; y++)
		for (int col = 0; col < widthBytes; col++) {
			byte cpc_byte = file->readByte();
			for (int i = 0; i < 4; i++)
				surface->setPixel(col * 4 + i, y, getCPCPixel(cpc_byte, i, true));
		}
	return surface;
}

void FreescapeEngine::getTimeFromCountdown(int &seconds, int &minutes, int &hours) {
	int countdown = _countdown;
	int h = countdown <= 0 ? 0 : countdown / 3600;
	int m = countdown <= 0 ? 0 : (countdown - h * 3600) / 60;
	int s = countdown <= 0 ? 0 : countdown - h * 3600 - m * 60;

	seconds = s;
	minutes = m;
	hours = h;
}

static void countdownCallback(void *refCon) {
	FreescapeEngine* self = (FreescapeEngine *)refCon;
	if (self->isPaused())
		return;
	self->_ticks++;
	if (self->_ticks % 50 == 0)
		self->_countdown--;
}

bool FreescapeEngine::startCountdown(uint32 delay) {
	_countdown = delay;
	_ticks = 0;
	_timerStarted = true;
	uint32 oneTick = 1000000 / 50;
	return g_system->getTimerManager()->installTimerProc(&countdownCallback, oneTick, (void *)this, "countdown");
}

void FreescapeEngine::removeTimers() {
	_timerStarted = false;
	g_system->getTimerManager()->removeTimerProc(&countdownCallback);
}

void FreescapeEngine::pauseEngineIntern(bool pause) {
	if (_currentArea) {
		drawFrame();
		if (_savedScreen) {
			_savedScreen->free();
			delete _savedScreen;
		}
		_savedScreen = _gfx->getScreenshot();
	}

	Engine::pauseEngineIntern(pause);

	// TODO: Handle the viewport here
	if (_frameLimiter)
		_frameLimiter->pause(pause);

	// Unlock the mouse so that the cursor is usable when the GMM opens
	if (!_shootMode) {
		_system->lockMouse(!pause);
	}

	// Drop any stuck key state on resume. A modal dialog (GMM, info menu,
	// etc.) can swallow the KEYUP for a key that was held when it opened
	// (typically a modifier like Ctrl on Ctrl+F5). If that happens, the
	// EventManagerWrapper keeps synthesizing KEYDOWN repeats for the
	// leaked key, which starves CUSTOM_ENGINE_ACTION_START repeats and
	// makes movement go single-step until the wrapper state is cleared.
	if (!pause && _eventManager)
		_eventManager->purgeKeyboardEvents();

	// We don't know when savedScreen will be used, so we do not deallocate it here
}

} // namespace Freescape
