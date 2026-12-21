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

#ifndef NGI_ACHIEVEMENTS_H
#define NGI_ACHIEVEMENTS_H

#include "common/array.h"
#include "common/str.h"
#include "common/str-array.h"

#include "ngi/gobject.h"
#include "ngi/xmlnode.h"

namespace NGI {

class BitmapFont;
class PictureObject;

namespace Fullpipe {

class AchievementsManager;

/** CAchievement (96 bytes), one entry of achievements.xml; field offsets as in the original */
class Achievement {
public:
	/** +60: the state of the achievement */
	enum State {
		kNotReached = 1,
		kReached = 2
	};
	/** +64: the state of the banner; 4 is hidden (not visible) */
	enum BannerState {
		kBannerAppearing = 1,
		kBannerShown = 2,
		kBannerDisappearing = 3,
		kBannerHidden = 4
	};

	Achievement();
	~Achievement();

	/** CAchievement::Init (1456BC): false when the achievement has no id */
	bool init(const XmlNode &node);
	/** CAchievement::LoadParam (145958) */
	bool loadParam(const XmlNode &node);
	/** CAchievement::GetXmlData (145054) */
	void getXmlData(Common::String &text) const;
	/** CAchievement::SetXmlData (1451B0) */
	bool setXmlData(const XmlNode &node);
	/** CAchievement::CleanXml (1461E8): the state of a new game */
	void cleanXml();

	/** CAchievement::IsVisible (1452E0): reached and the banner is not hidden */
	bool isVisible() const;
	/** CAchievement::OnShow (145B7C): the banner starts to slide in */
	void onShow();
	/** CAchievement::OnHide (1452F8) */
	void onHide();
	/** CAchievement::OnUpdate (145320), the time in milliseconds */
	void onUpdate(uint32 elapsed);
	/** CAchievement::OnRender (1453C8) */
	void onRender(float x, float y);
	/** CAchievement::OnMouseLKeyDown (1454C8) and OnMouseMove (1454C4) are empty */
	void onMouseLKeyDown(float, float) {}
	void onMouseMove(float, float) {}
	/** CAchievement::OnMouseLKeyUp (1455C8): a tap on the banner hides it */
	void onMouseLKeyUp(float x, float y);

	/** CAchievement::AddActivatingCounter (145FA8): true when the achievement is reached by it */
	bool addActivatingCounter(int count, const Common::String &item);
	/** CAchievement::BlockActivatingCounter (1454CC) */
	void blockActivatingCounter(int count) { _curBlockingCounter += count; }
	/** CAchievement::IsActivatingItem (145CF4): the item was counted already */
	bool isActivatingItem(const Common::String &item) const;
	/** CAchievement::GetParentAchievement (145DEC), GetChildAchievement, IsAnyChildReached */
	Achievement *getParentAchievement() const;
	Achievement *getChildAchievement() const;
	bool isAnyChildReached() const;
	/** CAchievement::FBPublish (145678): PP_FB_achievementsPublish, "Not implemented" */
	void fbPublish(int arg2, int arg3, const char *arg4);

	int _curActivatingCounter; // +0, "curActivatingCounter"
	int _curBlockingCounter;   // +4, "curBlokingCounter"
	Common::String _parentId;  // +8, "parent_id", UNDEF without
	Common::StringArray _activatingItems; // +12: the items that counted
	Common::String _id;        // +24
	Common::String _googlePlayId; // +28
	Common::String _fbLink;    // +32
	PictureObject *_banner;    // +36: the copy of PIC_ACHIEVEMENTS_BGR that is shown
	PictureObject *_icon;      // +40: PIC_ACHIEVEMENT_* of SC_COMMON
	Common::String _name;      // +44
	Common::String _description;      // +48
	Common::String _fbDescription;    // +52
	Common::String _descriptionNoReach; // +56
	int _state;                // +60, "curState"
	int _bannerState;          // +64
	const BitmapFont *_font;   // +68: impact_17.fnt
	float _timer;              // +72: the seconds in the state of the banner
	float _textLeft;           // +76
	float _textTop;            // +80
	float _textRight;          // +84
	float _textBottom;         // +88
	bool _isFB;                // +92, "isFB"

private:
	void loadTexts(const XmlNode &node);
};

/** CAchievementsManager (CSingleton), achievements.xml */
class AchievementsManager : public GObject {
public:
	/** D6516: the names and descriptions in the language of the game */
	void relocalize();
	AchievementsManager();
	~AchievementsManager() override;

	/** CAchievementsManager::Init (146488): reads achievements.xml */
	void init(const char *path);
	/** CAchievementsManager::GetSavePath (145EAC, slot 6): "achievements.sav" */
	Common::String getSavePath(bool temp) override;
	/** CAchievementsManager::GetXmlData (145130, slot 7) */
	void getXmlData(Common::String &text) override;
	/** CAchievementsManager::SetXmlData (145204, slot 8): the ACHIEVEMENT children, by their order */
	void setXmlData(const XmlNode &node) override;
	/** CAchievementsManager::CleanXml (14620E, slot 5) */
	void cleanXml() override;
	/** achievements.sav is the achievements of the ScummVM: the reached ones are reached, no banner */
	void loadFromAchMan();

	void onUpdate(uint32 elapsed);         // 145500
	void onRender(float x, float y);       // 145524
	void onMouseLKeyDown(float x, float y); // 14554E
	void onMouseMove(float x, float y);    // 145576
	void onMouseLKeyUp(float x, float y);  // 145650
	/** CAchievementsManager::GetNumVisibleAchievements (14559E) */
	int getNumVisibleAchievements() const;
	/** CAchievementsManager::FindAchievement (145D1C): null for an unknown id */
	Achievement *findAchievement(const Common::String &id) const;
	/** CAchievementsManager::BlockActivatingCounter (145D66) */
	void blockActivatingCounter(const Common::String &id, int count);
	/** CAchievementsManager::IsActivatingItem (145D9E) */
	bool isActivatingItem(const Common::String &id, const Common::String &item) const;
	/** CAchievementsManager::AddActivatingCounter (146110): true when reached */
	bool addActivatingCounter(const Common::String &id, int count, const Common::String &item = "UNDEF");
	/** CAchievementsManager::CheatAchievements (146160): has no caller in the Android build */
	void cheatAchievements(uint32 key);

	Common::Array<Achievement *> _achievements; // +8
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_ACHIEVEMENTS_H
