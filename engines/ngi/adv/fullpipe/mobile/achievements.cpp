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

#include "common/debug.h"

#include "engines/achievements.h"

#include "ngi/ngi.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlwriter.h"
#include "ngi/font.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/platformservices.h"

namespace NGI {

namespace Fullpipe {

namespace {

// CIDList::FindId: 0 for an unknown name
int findId(const Common::String &name) {
	uint32 id = 0;
	if (!name.empty())
		g_ngi->_gameProject->_objectIds.findId(name, id);
	return id;
}

// FindPicture(0x141, id, 0): the pictures of the achievements are in SC_COMMON
PictureObject *findCommonPicture(int id) {
	return g_ngi->findScene(SC_COMMON)->findPictureObjectById(id, 0);
}

// the banner slides in and out in 0.6 seconds (a double in the original) and stays 3 seconds
const float kShowTime = 3.0f;

} // End of anonymous namespace

// CAchievement::CAchievement (1462F0)
Achievement::Achievement() : _curActivatingCounter(-100), _curBlockingCounter(-100), _parentId("UNDEF"), _id("UNDEF"), _banner(nullptr), _icon(nullptr),
		_state(0), _bannerState(0), _timer(0), _textLeft(0), _textTop(0), _textRight(0), _textBottom(0), _isFB(false) {
	_font = g_ngi->getFont("impact_17.fnt");
}

Achievement::~Achievement() {
	delete _banner;
}

void AchievementsManager::relocalize() {
	for (Achievement *achievement : _achievements) {
		achievement->_name = g_ngi->retranslate(achievement->_name);
		achievement->_description = g_ngi->retranslate(achievement->_description);
		achievement->_descriptionNoReach = g_ngi->retranslate(achievement->_descriptionNoReach);
		achievement->_fbDescription = g_ngi->retranslate(achievement->_fbDescription);
	}
}

// name_id, description_id, fb_description_id and description_id_no_reach (CTextContainer::GetText)
void Achievement::loadTexts(const XmlNode &node) {
	_name = g_ngi->getText(node.attrStr("name_id", ""));
	_description = g_ngi->getText(node.attrStr("description_id", ""));
	_descriptionNoReach = g_ngi->getText(node.attrStr("description_id_no_reach", ""));
	_fbDescription = g_ngi->getText(node.attrStr("fb_description_id", ""));
}

// CAchievement::Init (1456BC)
bool Achievement::init(const XmlNode &node) {
	_id = node.attrStr("id", "");
	if (node.checkChild("google_play"))
		_googlePlayId = node.child("google_play").attrStr("id", "");
	_fbLink = "http://apps.absolutist.com/full-pipe/achievements/";
	_fbLink += node.attrStr("fb_pic_name", "");
	_icon = findCommonPicture(findId(node.attrStr("pic_id", "")));
	loadTexts(node);
	_parentId = node.attrStr("parent_id", "UNDEF");
	if (_id == "UNDEF")
		return false;
	_curActivatingCounter = 0;
	_curBlockingCounter = 0;
	_state = kNotReached;
	_bannerState = kBannerHidden;
	_isFB = false;
	return true;
}

// CAchievement::LoadParam (145958)
bool Achievement::loadParam(const XmlNode &node) {
	_id = node.attrStr("id", "UNDEF");
	_icon = findCommonPicture(findId(node.attrStr("pic_id", "")));
	loadTexts(node);
	_parentId = node.attrStr("parent_id", "UNDEF");
	return _id != "UNDEF";
}

// CAchievement::GetXmlData (145054)
void Achievement::getXmlData(Common::String &text) const {
	xmlOpenNodeWithAttr(text, "ACHIEVEMENT");
	xmlSerializeU32(text, "curState", _state);
	xmlSerializeInt(text, "curActivatingCounter", _curActivatingCounter);
	xmlSerializeInt(text, "curBlokingCounter", _curBlockingCounter);
	xmlSerializeInt(text, "isFB", _isFB);
	xmlCloseNodeWithAttr(text);
}

// CAchievement::SetXmlData (1451B0)
bool Achievement::setXmlData(const XmlNode &node) {
	_state = node.attrInt("curState", 0);
	_curActivatingCounter = node.attrInt("curActivatingCounter", 0);
	_curBlockingCounter = node.attrInt("curBlokingCounter", 0);
	_isFB = node.attrBool("isFB", false);
	return _isFB;
}

// CAchievement::CleanXml (1461E8)
void Achievement::cleanXml() {
	_state = kNotReached;
	_bannerState = kBannerHidden;
	_curActivatingCounter = 0;
	_curBlockingCounter = 0;
	_isFB = false;
	_activatingItems.clear();
}

// CAchievement::IsVisible (1452E0): the mask ~4 leaves the banner states 1, 2 and 3
bool Achievement::isVisible() const {
	return _state == kReached && (_bannerState & ~4) != 0;
}

// CAchievement::OnHide (1452F8)
void Achievement::onHide() {
	_bannerState = kBannerHidden;
	delete _banner;
	_banner = nullptr;
	if (_icon)
		_icon->unload();
}

// CAchievement::OnUpdate (145320)
void Achievement::onUpdate(uint32 elapsed) {
	if (!isVisible())
		return;
	_timer = static_cast<float>(_timer + static_cast<float>(elapsed) / 1000.0);
	switch (_bannerState) {
	case kBannerAppearing:
		if (_timer >= 0.6) {
			_bannerState = kBannerShown;
			_timer = 0;
		}
		break;
	case kBannerShown:
		if (_timer >= kShowTime) {
			_bannerState = kBannerDisappearing;
			_timer = 0;
		}
		break;
	case kBannerDisappearing:
		if (_timer >= 0.6)
			onHide();
		break;
	default:
		break;
	}
}

// CAchievement::OnRender (1453C8): the caller's shift is not used (Render subtracts it)
void Achievement::onRender(float x, float y) {
	if (!isVisible())
		return;
	if (_bannerState == kBannerShown) {
		x = 0;
		y = 0;
	} else if (_bannerState == kBannerAppearing || _bannerState == kBannerDisappearing) {
		const double rest = _bannerState == kBannerAppearing ? 0.6 - _timer : static_cast<double>(_timer);
		const float part = static_cast<float>(rest / 0.6);
		x = part * _banner->getSizeF().x;
		y = 0;
	}
	_banner->renderScrolled(x, y);
	_icon->renderScrolled(x, y);
	if (_font)
		_font->print(g_ngi->_backgroundSurface, _name, _textLeft - x, _textTop - y, _textRight - _textLeft, _textBottom - _textTop, BitmapFont::kAlignCenter,
			BitmapFont::kVerticalCenter, XmlColor(), 0);
}

// CAchievement::OnMouseLKeyUp (1455C8): a tap on a banner that is not sliding out starts to hide it
void Achievement::onMouseLKeyUp(float x, float y) {
	if (!isVisible())
		return;
	const Scene *scene = g_ngi->getCurrentScene();
	const float sceneX = scene->_x;
	const float sceneY = scene->_y;
	if (_bannerState == kBannerDisappearing)
		return;
	if (_banner->visibleHit(x - sceneX, y - sceneY)) {
		if (_bannerState == kBannerAppearing)
			_timer = static_cast<float>(0.6 - _timer);
		else
			_timer = 0;
		_bannerState = kBannerDisappearing;
	}
}

// CAchievement::FBPublish (145678): PP_FB_achievementsPublish with the description and the link
void Achievement::fbPublish(int, int, const char *) {
	showNotImplemented("Facebook publish (PP_FB_achievementsPublish)");
}

// CAchievement::OnShow (145B7C)
void Achievement::onShow() {
	if (_state != kReached)
		return;
	PictureObject *picture = findCommonPicture(PIC_ACHIEVEMENTS_BGR);
	if (!picture || !_icon) {
		warning("Achievement::onShow: the pictures of the achievement %s are missing", _id.c_str());
		return;
	}
	_bannerState = kBannerAppearing;
	_timer = 0;
	delete _banner;
	_banner = new PictureObject(picture);
	const float wide = g_ngi->_render._offsetX; // CRender +24
	const int visible = g_ngi->_achievementsManager->getNumVisibleAchievements();
	const float bannerY = (float)(visible - 1) * _banner->getSizeF().y + 60.0f;
	_banner->setPositionF(-wide, bannerY);
	_banner->load();
	_icon->_scaleX = 0.5f;
	_icon->_scaleY = 0.5f;
	const float bannerHeight = _banner->getSizeF().y;
	_icon->setPositionF(15.0f - wide, bannerY + (bannerHeight - _icon->getSizeF().y) * 0.5f);
	_icon->load();
	_textLeft = (15.0f - wide) + _icon->getSizeF().x - 6.0f;
	_textRight = (_banner->getSizeF().x - wide) - 5.0f;
	_textTop = bannerY + 20.0f;
	_textBottom = bannerY + _banner->getSizeF().y;
}

// CAchievement::IsActivatingItem (145CF4)
bool Achievement::isActivatingItem(const Common::String &item) const {
	for (const Common::String &counted : _activatingItems) {
		if (counted == item)
			return true;
	}
	return false;
}

// CAchievement::GetParentAchievement (145DEC)
Achievement *Achievement::getParentAchievement() const {
	if (_parentId == "UNDEF")
		return nullptr;
	return g_ngi->_achievementsManager->findAchievement(_parentId);
}

// CAchievement::GetChildAchievement (145E38): the first achievement that has this one as its parent
Achievement *Achievement::getChildAchievement() const {
	for (Achievement *achievement : g_ngi->_achievementsManager->_achievements) {
		if (achievement && achievement->_parentId == _id)
			return achievement;
	}
	return nullptr;
}

// CAchievement::IsAnyChildReached (145E96): follows the children down, one after the other
bool Achievement::isAnyChildReached() const {
	const Achievement *achievement = this;
	while ((achievement = achievement->getChildAchievement()) != nullptr) {
		if (achievement->_state == kReached)
			return true;
	}
	return false;
}

// CAchievement::AddActivatingCounter (145FA8): the platform report goes to ScummVM's achievements
bool Achievement::addActivatingCounter(int count, const Common::String &item) {
	if (_state != kNotReached || _curBlockingCounter > 99)
		return false;
	if (item != "UNDEF") {
		if (isActivatingItem(item))
			return false;
		_activatingItems.push_back(item);
	}
	_curActivatingCounter += count;
	if (_curActivatingCounter <= 99)
		return false;
	if (_parentId == "UNDEF" || !getParentAchievement() || getParentAchievement()->_state == kReached) {
		_state = kReached;
		warnOnce("PP_GC_ReportAchievement (Google Play, Game Center): only the achievements of ScummVM (AchMan) get the achievement, its titles are not in achievements.dat");
		AchMan.setAchievement(_id);
		onShow();
		return true;
	}
	return false;
}

// CAchievementsManager::CAchievementsManager (1454D4)
AchievementsManager::AchievementsManager() {
}

AchievementsManager::~AchievementsManager() {
	for (Achievement *achievement : _achievements)
		delete achievement;
}

// CAchievementsManager::Init (146488): an achievement that exists reloads its parameters
void AchievementsManager::init(const char *path) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(path));
	const XmlNode &root = *document->first();
	for (uint i = 0; i < root.childCount(); i++) {
		const XmlNode &node = root[i];
		if (node.name() != "ACHIEVEMENT")
			continue;
		const Common::String id = node.attrStr("id", "");
		if (Achievement *existing = findAchievement(id)) {
			existing->loadParam(node);
			continue;
		}
		Achievement *achievement = new Achievement();
		if (achievement->init(node))
			_achievements.push_back(achievement);
		else
			delete achievement;
	}
}

// CAchievementsManager::GetSavePath (145EAC)
Common::String AchievementsManager::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/achievements.sav";
}

// CAchievementsManager::GetXmlData (145130)
void AchievementsManager::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "ACHIEVEMENTS");
	xmlStartChildren(text);
	for (const Achievement *achievement : _achievements)
		achievement->getXmlData(text);
	xmlCloseNode(text, "ACHIEVEMENTS");
}

// CAchievementsManager::SetXmlData (145204): the children are in the order of the file
void AchievementsManager::setXmlData(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		if (_achievements.size() > i && node[i].name() == "ACHIEVEMENT")
			_achievements[i]->setXmlData(node[i]);
	}
}

// CAchievementsManager::CleanXml (14620E)
void AchievementsManager::cleanXml() {
	for (Achievement *achievement : _achievements)
		achievement->cleanXml();
}

// stands in for achievements.sav: the achievements that ScummVM keeps
void AchievementsManager::loadFromAchMan() {
	if (!AchMan.isReady())
		return;
	for (Achievement *achievement : _achievements) {
		if (AchMan.isAchieved(achievement->_id)) {
			achievement->_state = Achievement::kReached;
			achievement->_curActivatingCounter = 100;
		}
	}
}

// CAchievementsManager::OnUpdate (145500)
void AchievementsManager::onUpdate(uint32 elapsed) {
	for (Achievement *achievement : _achievements)
		achievement->onUpdate(elapsed);
}

// CAchievementsManager::OnRender (145524)
void AchievementsManager::onRender(float x, float y) {
	for (Achievement *achievement : _achievements)
		achievement->onRender(x, y);
}

// CAchievementsManager::OnMouseLKeyDown (14554E)
void AchievementsManager::onMouseLKeyDown(float x, float y) {
	for (Achievement *achievement : _achievements)
		achievement->onMouseLKeyDown(x, y);
}

// CAchievementsManager::OnMouseMove (145576)
void AchievementsManager::onMouseMove(float x, float y) {
	for (Achievement *achievement : _achievements)
		achievement->onMouseMove(x, y);
}

// CAchievementsManager::OnMouseLKeyUp (145650)
void AchievementsManager::onMouseLKeyUp(float x, float y) {
	for (Achievement *achievement : _achievements)
		achievement->onMouseLKeyUp(x, y);
}

// CAchievementsManager::GetNumVisibleAchievements (14559E)
int AchievementsManager::getNumVisibleAchievements() const {
	int count = 0;
	for (const Achievement *achievement : _achievements)
		count += achievement->isVisible() ? 1 : 0;
	return count;
}

// CAchievementsManager::FindAchievement (145D1C)
Achievement *AchievementsManager::findAchievement(const Common::String &id) const {
	for (Achievement *achievement : _achievements) {
		if (achievement->_id == id)
			return achievement;
	}
	return nullptr;
}

// CAchievementsManager::BlockActivatingCounter (145D66)
void AchievementsManager::blockActivatingCounter(const Common::String &id, int count) {
	if (Achievement *achievement = findAchievement(id))
		achievement->blockActivatingCounter(count);
}

// CAchievementsManager::IsActivatingItem (145D9E)
bool AchievementsManager::isActivatingItem(const Common::String &id, const Common::String &item) const {
	const Achievement *achievement = findAchievement(id);
	return achievement && achievement->isActivatingItem(item);
}

// CAchievementsManager::AddActivatingCounter (146110)
bool AchievementsManager::addActivatingCounter(const Common::String &id, int count, const Common::String &item) {
	Achievement *achievement = findAchievement(id);
	return achievement && achievement->addActivatingCounter(count, item);
}

// CAchievementsManager::CheatAchievements (146160): 1.99999f of the decompile is 0x3FFFFFFE
void AchievementsManager::cheatAchievements(uint32 key) {
	if (getNumVisibleAchievements() > 1)
		return;
	int limit = (int)key - 48;
	for (uint n = 0; n < _achievements.size() / 10 && limit < (int)_achievements.size(); n++, limit += 10) {
		const int index = 10 * (int)n + (int)key - 2;
		if (index < 0 || index >= (int)_achievements.size())
			break;
		if (_achievements[index]->addActivatingCounter(100, "UNDEF"))
			break;
	}
}

} // End of namespace Fullpipe

} // End of namespace NGI
