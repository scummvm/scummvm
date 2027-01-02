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

#include "phoenixvr/commands_v2.h"
#include "phoenixvr/phoenixvr.h"

namespace PhoenixVR {
namespace {

struct Add : public Command {
	Common::String dstVar;
	Common::String arg0;
	Common::String arg1;

	Add(const Common::Array<Common::String> &args) : dstVar(args[0]), arg0(args[1]), arg1(args[2]) {}

	void exec(ExecutionContext &ctx) const override {
		debug("add %s %s %s", dstVar.c_str(), arg0.c_str(), arg1.c_str());
		g_engine->setVariable(dstVar, valueOf(arg0) + valueOf(arg1));
	}
};

struct Sub : public Command {
	Common::String dstVar;
	Common::String arg0;
	Common::String arg1;

	Sub(const Common::Array<Common::String> &args) : dstVar(args[0]), arg0(args[1]), arg1(args[2]) {}

	void exec(ExecutionContext &ctx) const override {
		debug("sub %s %s %s", dstVar.c_str(), arg0.c_str(), arg1.c_str());
		g_engine->setVariable(dstVar, valueOf(arg0) - valueOf(arg1));
	}
};

struct Add_Item : public Command {
	Common::String name;
	Common::String index;
	Add_Item(const Common::Array<Common::String> &args) : name(args[0]), index(args[1]) {}
	void exec(ExecutionContext &ctx) const override {
		auto idx = valueOf(index);
		warning("add_item %s %d", name.c_str(), idx);
	}
};

struct Use_Item : public Command {
	Common::String name;
	Use_Item(const Common::Array<Common::String> &args) : name(args[0]) {}
	void exec(ExecutionContext &ctx) const override {
		warning("use_item %s", name.c_str());
	}
};

struct Remove_Item : public Command {
	Common::String name;
	Remove_Item(const Common::Array<Common::String> &args) : name(args[0]) {}
	void exec(ExecutionContext &ctx) const override {
		warning("remove_item %s", name.c_str());
	}
};

struct Drop_Item : public Command {
	Drop_Item(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		warning("drop_item");
	}
};

struct Display_Message : public Command {
	Common::String message;
	Common::String duration;
	Display_Message(const Common::Array<Common::String> &args) : message(args[0]), duration(args[1]) {}
	void exec(ExecutionContext &ctx) const override {
		auto m = valueOf(message);
		auto d = valueOf(duration);
		warning("display_message %d %d", m, d);
	}
};

struct Call : public Command {
	int test;
	Call(const Common::Array<Common::String> &args) : test(atoi(args[0].c_str())) {}
	void exec(ExecutionContext &ctx) const override {
		debug("call %d", test);
		g_engine->executeTest(test);
	}
};

struct Go_Back : public Command {
	Go_Back(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->returnToWarp();
		ctx.running = false;
	}
};

struct Goto_Level : public Command {
	Common::String name;
	Goto_Level(const Common::Array<Common::String> &args) : name(args[0]) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->goToLevel(name);
		ctx.running = false;
	}
};

struct Enter_Level : public Command {
	Enter_Level(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		bool loaded = g_engine->enterScript();
		debug("enter level, loaded: %d", loaded);
		if (loaded)
			ctx.running = false;
	}
};

struct Leave_Save : public Command {
	Leave_Save(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		warning("leave save");
	}
};

struct Goto_Warp : public Command {
	Common::String name;
	Goto_Warp(const Common::Array<Common::String> &args) : name(args[0]) {}
	void exec(ExecutionContext &ctx) const override {
		if (g_engine->goToWarp(name, true))
			ctx.running = false;
	}
};

struct Play_AnimBloc : public Command {
	Common::String name;
	Common::String dstVar;
	int dstVarValue;
	float speed; // ticks per second

	Play_AnimBloc(const Common::Array<Common::String> &args) : name(args[0]), dstVar(args[1]), dstVarValue(atoi(args[2].c_str())), speed(args.size() >= 4 ? atof(args[3].c_str()) : 25) {}
	void exec(ExecutionContext &ctx) const override {
		debug("Play_AnimBloc %s %s %d %g", name.c_str(), dstVar.c_str(), dstVarValue, speed);
		g_engine->playAnimation(name, dstVar, dstVarValue, speed);
	}
};

struct Stop_AnimBloc : public Command {
	Common::String name;

	Stop_AnimBloc(const Common::Array<Common::String> &args) : name(args[0]) {}
	void exec(ExecutionContext &ctx) const override {
		debug("Stop_AnimBloc %s", name.c_str());
		g_engine->stopAnimation(name);
	}
};

struct Play_Amb : public Command {
	Common::String path;
	int volume;
	int loops;
	Play_Amb(const Common::Array<Common::String> &args) : path(args[0]),
														  volume(args.size() > 1 ? atoi(args[1].c_str()) : 100), loops(args.size() > 2 ? atoi(args[2].c_str()) : 0) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->playSound(path, Audio::Mixer::kMusicSoundType, volume, loops);
	}
};

struct Play_Music : public Command {
	Common::String path;
	Common::String volume;
	int loops;
	Play_Music(const Common::Array<Common::String> &args) : path(args[0]),
															volume(args.size() > 1 ? args[1] : Common::String{}), loops(args.size() > 2 ? atoi(args[2].c_str()) : 0) {}
	void exec(ExecutionContext &ctx) const override {
		int v = !volume.empty() ? valueOf(volume) : 100;
		g_engine->playSound(path, Audio::Mixer::kMusicSoundType, v, loops);
	}
};

struct Delay_Sound : public Command {
	Common::String path;
	float delay;
	int volume;
	int loops;
	Delay_Sound(const Common::Array<Common::String> &args) : path(args[0]), delay(atof(args[1].c_str())), volume(atoi(args[2].c_str())), loops(atoi(args[3].c_str())) {}
	void exec(ExecutionContext &ctx) const override {
		warning("delay sound stub, delay: %gs", delay);
		g_engine->playSound(path, Audio::Mixer::kSFXSoundType, volume, loops);
	}
};

struct Stop_Delay : public Command {
	Common::String name;
	Stop_Delay(const Common::Array<Common::String> &args) : name(args[0]) {}

	void exec(ExecutionContext &ctx) const override {
		warning("stop delay %s stub", name.c_str());
		g_engine->stopSound(name);
	}
};

struct Play_3DSound : public Command {
	Common::String path;
	int angle1;
	int angle2;
	int volume;
	int loops;
	Play_3DSound(const Common::Array<Common::String> &args) : path(args[0]),
															  angle1(atoi(args[1].c_str())), angle2(atoi(args[2].c_str())),
															  volume(atoi(args[3].c_str())), loops(atoi(args[4].c_str())) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->playSound(path, Audio::Mixer::kMusicSoundType, 100, loops, true, angle1);
	}
};

struct Play_Sound : public Command {
	Common::String sound;
	int volume;
	int loops;
	Audio::Mixer::SoundType type;

	Play_Sound(const Common::Array<Common::String> &args, Audio::Mixer::SoundType t = Audio::Mixer::kSFXSoundType) : sound(args[0]),
																													 volume(args.size() > 1 ? atoi(args[1].c_str()) : 100),
																													 loops(args.size() > 2 ? atoi(args[2].c_str()) : 0), type(t) {}

	void exec(ExecutionContext &ctx) const override {
		g_engine->playSound(sound, type, volume, loops);
	}
};

struct Stop_Sound : public Command {
	Common::String name;
	Stop_Sound(const Common::Array<Common::String> &args) : name(args[0]) {}

	void exec(ExecutionContext &ctx) const override {
		g_engine->stopSound(name);
	}
};

struct Stop_Music : public Stop_Sound {
	Stop_Music(const Common::Array<Common::String> &args) : Stop_Sound(args) {}
};

struct Stop_All_Sounds : public Command {
	Stop_All_Sounds(const Common::Array<Common::String> &args) {}

	void exec(ExecutionContext &ctx) const override {
		g_engine->stopAllSounds();
	}
};

struct Cursor_Load : public Command {
	Common::String index;
	Common::String path;
	Common::String offsetX;
	Common::String offsetY;

	Cursor_Load(const Common::Array<Common::String> &args) : index(args[0]), path(args[1]),
															 offsetX(args.size() > 2 ? args[2].c_str() : "-1"), offsetY(args.size() > 3 ? args[3].c_str() : "-1") {}

	void exec(ExecutionContext &ctx) const override {
		g_engine->loadCursor(valueOf(index), path, valueOf(offsetX), valueOf(offsetY));
	}
};

struct Load_Cursors : public Command {
	Load_Cursors(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		if (g_engine->gameIdMatches("mysteryofmummy")) {
			g_engine->loadCursor(0, "Sprites/cursor_none.tga", 12, 19);
			g_engine->loadCursor(1, "Sprites/cursor_action.tga", 4, 6);
			g_engine->loadCursor(2, "Sprites/cursor_take.tga", 10, 16);
			g_engine->loadCursor(3, "Sprites/cursor_look.tga", 10, 11);
			g_engine->loadCursor(4, "Sprites/cursor_tool.tga", 1, 7);
		} else {
			warning("Load_Cursors is not implemented for this game");
		}
	}
};

struct Cursor_Set : public Command {
	Common::String type;
	Common::String index;

	Cursor_Set(const Common::Array<Common::String> &args) : type(args[0]), index(args[1]) {}

	void exec(ExecutionContext &ctx) const override {
		if (type == "_ON_IDDLE")
			g_engine->setCursorDefault(0, valueOf(index));
		else if (type == "_ON_TEST")
			g_engine->setCursorDefault(1, valueOf(index));
		else
			warning("invalid cursor type %s", type.c_str());
	}
};

struct Retrieve_State : public Command {
	int index;
	Common::String var;

	Retrieve_State(const Common::Array<Common::String> &args) : index(atoi(args[0].c_str())), var(args[1]) {}

	void exec(ExecutionContext &ctx) const override {
		debug("retrieve state %d %s", index, var.c_str());
		g_engine->setVariable(var, g_engine->retrieveState(index));
	}
};

struct Store_State : public Command {
	int index;
	Common::String var;

	Store_State(const Common::Array<Common::String> &args) : index(atoi(args[0].c_str())), var(args[1]) {}

	void exec(ExecutionContext &ctx) const override {
		int value = valueOf(var);
		debug("store state %d %d", index, value);
		g_engine->storeState(index, value);
	}
};

struct Fade : public Command {
	int start;
	int stop;
	int speed;

	Fade(const Common::Array<Common::String> &args) : speed(valueOf(args[1].c_str())) {
		auto &type = args[0];
		if (type == "_FADE_IN") {
			start = -255;
			stop = 0;
		} else if (type == "_FADE_OUT") {
			start = 0;
			stop = -255;
		} else
			error("unknown fade type: %s", type.c_str());
	}

	void exec(ExecutionContext &ctx) const override {
		g_engine->fade(start, stop, speed);
	}
};

struct Sprite_Load : public Command {
	Common::String name;
	Common::String path;
	Sprite_Load(const Common::Array<Common::String> &args) : name(args[0]), path(args[1]) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->spriteLoad(name, path);
	}
};
struct Sprite_LoadV : public Sprite_Load {
	Sprite_LoadV(const Common::Array<Common::String> &args) : Sprite_Load(args) {}
};

struct Sprite_Screen : public Command {
	int index;
	Common::String name;
	int x = 0;
	int y = 0;
	Sprite_Screen(const Common::Array<Common::String> &args) : index(atoi(args[0].c_str())) {
		if (args.size() > 1)
			name = args[1];
		if (args.size() > 2)
			x = atoi(args[2].c_str());
		if (args.size() > 3)
			y = atoi(args[3].c_str());
	}
	void exec(ExecutionContext &ctx) const override {
		g_engine->spriteScreen(index, name, x, y);
	}
};

struct Sprite_ScreenV : public Sprite_Screen {
	Sprite_ScreenV(const Common::Array<Common::String> &args) : Sprite_Screen(args) {}
};

struct Set_Lens : public Command {
	int index;
	Common::String name;
	float size;
	Set_Lens(const Common::Array<Common::String> &args) : index(valueOf(args[0])), name(args[1]), size(atof(args[2].c_str())) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->setLens(index, name, size);
	}
};

struct Set_Lensflare : public Command {
	bool active;
	float x;
	float y;
	Set_Lensflare(const Common::Array<Common::String> &args) : active(args.size() >= 2), x(active ? valueOf(args[0]) * kPi / 180.0f : 0.0f), y(active ? valueOf(args[1]) * kPi / 180.0f : 0.0f) {}
	void exec(ExecutionContext &ctx) const override {
		if (active)
			g_engine->setLensflare(x, y);
		else
			g_engine->resetLensflare();
	}
};

struct Start_Light : public Command {
	Common::String fx;
	Start_Light(const Common::Array<Common::String> &args) : fx(args[0]) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->startLight(fx);
	}
};

struct Stop_Light : public Command {
	Stop_Light(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->stopLight();
	}
};

struct Set_Jump_Key : public Command {
	int key;
	Common::String warp;
	Set_Jump_Key(const Common::Array<Common::String> &args) : warp(args.size() > 1 ? args[1] : Common::String{}) {
		auto &keyName = args[0];
		if (keyName == "_KEY_ESCAPE")
			key = 0;
		else if (keyName == "_KEY_RIGHT_CLIC")
			key = 12;
		else if (keyName == "_KEY_Q" || keyName == "_KEY_SPACE" || keyName == "_KEY_A")
			warning("unhandled key name: %s", keyName.c_str());
		else
			error("unhandled key name: %s", keyName.c_str());
	}
	void exec(ExecutionContext &ctx) const override {
		g_engine->lockKey(key, warp);
	}
};

struct Play_Movie : public Command {
	Common::String path;
	Play_Movie(const Common::Array<Common::String> &args) : path(args[0]) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->playMovie(path);
	}
};

struct Test_Slot : public Command {
	Common::String slot;
	Common::String sprite;
	Common::String var;
	Test_Slot(const Common::Array<Common::String> &args) : slot(args[0]), sprite(args[1]), var(args[2]) {}
	void exec(ExecutionContext &ctx) const override {
		auto index = valueOf(slot);
		auto value = g_engine->testSaveSlot(index);
		debug("test slot %d %s %s, slot exists: %d", index, sprite.c_str(), var.c_str(), value);
		g_engine->setVariable(var, value);
		if (!value)
			return;
		g_engine->loadSaveCardSprite(index, sprite);
	}
};

struct Load_Context : public Command {
	Load_Context(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		debug("load_context");
	}
};

struct Save_Context : public Command {
	Save_Context(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		debug("save_context");
	}
};

struct Load_Slot : public Command {
	Common::String slot;
	Load_Slot(const Common::Array<Common::String> &args) : slot(args[0]) {}
	void exec(ExecutionContext &ctx) const override {
		auto index = valueOf(slot);
		debug("load slot %s (%d)", slot.c_str(), index);
		auto err = g_engine->loadGameState(index);
		if (err.getCode() != Common::ErrorCode::kNoError)
			error("loading state failed %d", index);
	}
};

struct Save_Slot : public Command {
	Common::String slot;
	Common::String name;
	Save_Slot(const Common::Array<Common::String> &args) : slot(args[0]), name(args[1]) {}
	void exec(ExecutionContext &ctx) const override {
		auto index = valueOf(slot);
		debug("save slot %s (%d): %s", slot.c_str(), index, name.c_str());
		g_engine->captureContext();
		auto err = g_engine->saveGameState(index, name);
		if (err.getCode() != Common::kNoError)
			warning("saving to slot %d failed: %s / %d", index, err.getDesc().c_str(), (int)err.getCode());
	}
};

struct Start_Timer : public Command {
	float seconds;
	Common::String warp;
	bool showTimer;
	Start_Timer(const Common::Array<Common::String> &args) : seconds(atof(args[0].c_str())), warp(args[1].c_str()), showTimer(args.size() < 3 || args[2] == "_SHOW") {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->startTimer(seconds, showTimer, warp);
	}
};

struct Stop_Timer : public Command {
	Stop_Timer(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->killTimer();
	}
};

struct Limit_View : public Command {
	Common::String angle1, angle2;
	Limit_View(const Common::Array<Common::String> &args) : angle1(args[0]), angle2(args[1]) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->limitView(valueOf(angle1) * kPi / 180.0f, valueOf(angle2) * kPi / 180.0f);
	}
};

struct Set_View_Angle : public Command {
	Common::String angle1, angle2;
	Set_View_Angle(const Common::Array<Common::String> &args) : angle1(args[0]), angle2(args[1]) {}
	void exec(ExecutionContext &ctx) const override {
		g_engine->setAngle(valueOf(angle1) * kPi / 180.0f, valueOf(angle2) * kPi / 180.0f);
	}
};

struct Continue_Game : public Command {
	Continue_Game(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		debug("continue game");
		g_engine->setNextLevel();
	}
};

struct Exit_Game : public Command {
	Exit_Game(const Common::Array<Common::String> &args) {}
	void exec(ExecutionContext &ctx) const override {
		debug("exit game");
		g_engine->quitGame();
	}
};

struct Quit_URL : public Command {
	Common::String name;
	Quit_URL(const Common::Array<Common::String> &args) : name(args[0]) {}
	void exec(ExecutionContext &ctx) const override {
		debug("quit url: %s", name.c_str());
	}
};

struct UnhandledV2Command : public Command {
	Common::String name;

	UnhandledV2Command(const Common::String &cmd) : name(cmd) {}
	void exec(ExecutionContext &ctx) const override {
		warning("unimplemented v2 command %s", name.c_str());
	}
};

static const char *const kUnhandledV2Commands[] = {
	"AND",
	"BREAK",
	"CURSOR_CLOSE",
	"CURSOR_MODE",
	"CURSOR_SET",
	"CURSOR_SET_SPEED",
	"DELAY_3DSOUND",
	"DISPLAY",
	"DIV",
	"END",
	"END_SCRIPT",
	"EVENT",
	"GET_MOUSE_BUTTON",
	"GOTO_REF",
	"INTERPOLATE_VIEW",
	"LOAD_LETTERS",
	"MUL",
	"NOT",
	"OR",
	"QUIT_SCRIPT",
	"SET_EFFECTS_MODE",
	"SET_FILTER_KEY",
	"SET_FILTER_MODE",
	"SET_MOUSE_BUTTON_MASK",
	"SET_MUSIC_VOLUME",
	"SET_VIEW_CLIP",
	"SPRITES_CLICK_MODE",
	"SPRITE_CURSOR",
	"SPRITE_CURSOR_MODE",
	"SPRITE_SCREEN_MODE",
	"SPRITE_WARP",
	"SPRITE_WARP_MODE",
	"UNDERWATER_EFFECT",
	"ZONES_CLICK_MODE"};

} // namespace

#define COMMAND_LIST(E) \
	E(Add)              \
	E(Add_Item)         \
	E(Display_Message)  \
	E(Call)             \
	E(Continue_Game)    \
	E(Cursor_Load)      \
	E(Cursor_Set)       \
	E(Delay_Sound)      \
	E(Drop_Item)        \
	E(Enter_Level)      \
	E(Exit_Game)        \
	E(Fade)             \
	E(Go_Back)          \
	E(Goto_Level)       \
	E(Goto_Warp)        \
	E(Leave_Save)       \
	E(Limit_View)       \
	E(Load_Context)     \
	E(Load_Cursors)     \
	E(Load_Slot)        \
	E(Play_3DSound)     \
	E(Play_Amb)         \
	E(Play_AnimBloc)    \
	E(Play_Movie)       \
	E(Play_Music)       \
	E(Play_Sound)       \
	E(Quit_URL)         \
	E(Remove_Item)      \
	E(Retrieve_State)   \
	E(Save_Context)     \
	E(Save_Slot)        \
	E(Set_Jump_Key)     \
	E(Set_Lens)         \
	E(Set_Lensflare)    \
	E(Set_View_Angle)   \
	E(Sprite_Load)      \
	E(Sprite_LoadV)     \
	E(Sprite_Screen)    \
	E(Sprite_ScreenV)   \
	E(Start_Light)      \
	E(Start_Timer)      \
	E(Stop_All_Sounds)  \
	E(Stop_AnimBloc)    \
	E(Stop_Delay)       \
	E(Stop_Light)       \
	E(Stop_Music)       \
	E(Stop_Sound)       \
	E(Stop_Timer)       \
	E(Store_State)      \
	E(Sub)              \
	E(Test_Slot)        \
	E(Use_Item)

#define ADD_COMMAND(NAME)            \
	if (cmd.equalsIgnoreCase(#NAME)) \
		return CommandPtr(new NAME(args));

CommandPtr createV2Command(const Common::String &cmd, const Common::Array<Common::String> &args, int lineno) {
	COMMAND_LIST(ADD_COMMAND)
	if (cmd.hasPrefixIgnoreCase("Omni_") && g_engine->gameIdMatches("omegastone"))
		return CommandPtr(new UnhandledV2Command(cmd));
	for (uint i = 0; i < ARRAYSIZE(kUnhandledV2Commands); ++i) {
		if (cmd.equalsIgnoreCase(kUnhandledV2Commands[i]))
			return CommandPtr(new UnhandledV2Command(cmd));
	}
	error("unhandled command %s at line %d", cmd.c_str(), lineno);
}

} // namespace PhoenixVR
