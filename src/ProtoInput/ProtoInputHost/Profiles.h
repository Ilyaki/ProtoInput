#pragma once
#include <filesystem>
#include <cereal/archives/json.hpp>
#include <cereal/types/map.hpp>
#include <cereal/types/vector.hpp>
#include <cereal/types/string.hpp>
#include <cereal/types/complex.hpp>
#include "protoloader.h"
#include "MessageList.h"

namespace ProtoHost
{
	enum class RuntimeInjectionType : int
	{
		REMOTE_LOAD_LIBRARY_INJECTION = 0,
		EASYHOOK_INJECTION,
		EASYHOOK_STEALTH_INJECTION
	};

	enum class StartupInjectionType : int
	{
		EASYHOOK_CREATE_AND_INJECT
	};

	inline RuntimeInjectionType selectedRuntimeInjectionType = RuntimeInjectionType::REMOTE_LOAD_LIBRARY_INJECTION;
	inline StartupInjectionType selectedStartupInjectionType = StartupInjectionType::EASYHOOK_CREATE_AND_INJECT;

	inline std::wstring startargs{};
	inline std::string argsBuf(128, '\0');

struct ProfileOption
{
	std::string name;
	std::string uiLabel;
	bool enabled = false;
	unsigned int id;
	
	ProfileOption() = default;
	
	template<class T = unsigned int>
	ProfileOption(std::string _name, bool _enabled, T _id = 0) : name(std::move(_name)), uiLabel(name), enabled(_enabled), id((unsigned int)_id){}

	template<class T = unsigned int>
	ProfileOption(std::string _name, bool _enabled, std::string _uiLabel, T _id = 0) : name(std::move(_name)), uiLabel(std::move(_uiLabel)),
			enabled(_enabled), id((unsigned int)_id) {}

	template<class Archive>
	void serialize(Archive& archive)
	{
		archive(
			cereal::make_nvp("name", name),
			cereal::make_nvp("enabled", enabled)
		);
	}
};

const std::vector<std::pair<std::string, int>> nucleusKeys = {
	{"Back",      0x08},
	{"Tab",       0x09},
	{"Clear",     0x0C},
	{"Return",    0x0D},

	{"Shift",     0x10},
	{"Control",   0x11},
	{"Menu",      0x12},
	{"Pause",     0x13},
	{"Capital",   0x14},
	{"Escape",    0x1B},

	{"Space",     0x20},
	{"Prior",     0x21},
	{"Next",      0x22},
	{"End",       0x23},
	{"Home",      0x24},
	{"Left",      0x25},
	{"Up",        0x26},
	{"Right",     0x27},
	{"Down",      0x28},
	{"Select",    0x29},
	{"Print",     0x2A},
	{"Execute",   0x2B},
	{"Snapshot",  0x2C},
	{"Insert",    0x2D},
	{"Delete",    0x2E},
	{"Help",      0x2F},

	{"N0",        0x30},
	{"N1",        0x31},
	{"N2",        0x32},
	{"N3",        0x33},
	{"N4",        0x34},
	{"N5",        0x35},
	{"N6",        0x36},
	{"N7",        0x37},
	{"N8",        0x38},
	{"N9",        0x39},

	{"A",         0x41},
	{"B",         0x42},
	{"C",         0x43},
	{"D",         0x44},
	{"E",         0x45},
	{"F",         0x46},
	{"G",         0x47},
	{"H",         0x48},
	{"I",         0x49},
	{"J",         0x4A},
	{"K",         0x4B},
	{"L",         0x4C},
	{"M",         0x4D},
	{"N",         0x4E},
	{"O",         0x4F},
	{"P",         0x50},
	{"Q",         0x51},
	{"R",         0x52},
	{"S",         0x53},
	{"T",         0x54},
	{"U",         0x55},
	{"V",         0x56},
	{"W",         0x57},
	{"X",         0x58},
	{"Y",         0x59},
	{"Z",         0x5A},

	{"LWin",      0x5B},
	{"RWin",      0x5C},
	{"Apps",      0x5D},
	{"Sleep",     0x5F},

	{"NumPad0",   0x60},
	{"NumPad1",   0x61},
	{"NumPad2",   0x62},
	{"NumPad3",   0x63},
	{"NumPad4",   0x64},
	{"NumPad5",   0x65},
	{"NumPad6",   0x66},
	{"NumPad7",   0x67},
	{"NumPad8",   0x68},
	{"NumPad9",   0x69},

	{"Multiply",  0x6A},
	{"Add",       0x6B},
	{"Separator", 0x6C},
	{"Subtract",  0x6D},
	{"Decimal",   0x6E},
	{"Divide",    0x6F},

	{"F1",        0x70},
	{"F2",        0x71},
	{"F3",        0x72},
	{"F4",        0x73},
	{"F5",        0x74},
	{"F6",        0x75},
	{"F7",        0x76},
	{"F8",        0x77},
	{"F9",        0x78},
	{"F10",       0x79},
	{"F11",       0x7A},
	{"F12",       0x7B},
	{"F13",       0x7C},
	{"F14",       0x7D},
	{"F15",       0x7E},
	{"F16",       0x7F},
	{"F17",       0x80},
	{"F18",       0x81},
	{"F19",       0x82},
	{"F20",       0x83},
	{"F21",       0x84},
	{"F22",       0x85},
	{"F23",       0x86},
	{"F24",       0x87},

	{"NumLock",   0x90},
	{"Scroll",    0x91},

	{"LShift",    0xA0},
	{"RShift",    0xA1},
	{"LControl",  0xA2},
	{"RControl",  0xA3},
	{"LMenu",     0xA4},
	{"RMenu",     0xA5},
};

struct Profile //Profile::hooks::ProtoHookIDs::RenameHandlesHookID
{
	bool HookOnlock[50] = { false }; //sizeof(hooks)
	bool MessageFilterOnlock[50] = { false }; //sizeof(messageFilters)

	std::vector<ProfileOption> hooks
	{
		{ "Game.ProtoInput.RegisterRawInputHook", true, "RegisterRawInput", ProtoHookIDs::RegisterRawInputHookID}, //0
		{ "Game.ProtoInput.GetRawInputDataHook", true, "GetRawInputData", ProtoHookIDs::GetRawInputDataHookID }, //1
		{ "Game.ProtoInput.MessageFilterHook", true, "MessageFilter", ProtoHookIDs::MessageFilterHookID }, //2
		{ "Game.ProtoInput.GetCursorPosHook", true, "GetCursorPos", ProtoHookIDs::GetCursorPosHookID },
		{ "Game.ProtoInput.SetCursorPosHook", true, "SetCursorPos", ProtoHookIDs::SetCursorPosHookID },
		{ "Game.ProtoInput.GetKeyStateHook", true, "GetKeyState", ProtoHookIDs::GetKeyStateHookID },
		{ "Game.ProtoInput.GetAsyncKeyStateHook", true, "GetAsyncKeyState", ProtoHookIDs::GetAsyncKeyStateHookID },
		{ "Game.ProtoInput.GetKeyboardStateHook", true, "GetKeyboardState", ProtoHookIDs::GetKeyboardStateHookID },
		{ "Game.ProtoInput.CursorVisibilityHook", true, "CursorVisibilityState", ProtoHookIDs::CursorVisibilityStateHookID },
		{ "Game.ProtoInput.ClipCursorHook", true, "ClipCursor", ProtoHookIDs::ClipCursorHookID },
		{ "Game.ProtoInput.FocusHooks", true, "FocusHooks", ProtoHookIDs::FocusHooksHookID },
		{ "Game.ProtoInput.RenameHandlesHook", true, "RenameHandles", ProtoHookIDs::RenameHandlesHookID },
		{ "Game.ProtoInput.BlockRawInputHook", false, "BlockRawInput", ProtoHookIDs::BlockRawInputHookID },
		{ "Game.ProtoInput.FindWindowHook", false, "FindWindow", ProtoHookIDs::FindWindowHookID },
		{ "Game.ProtoInput.DinputOrderHook", false, "DinputOrder", ProtoHookIDs::DinputOrderHookID },
		{ "Game.ProtoInput.XinputHook", false, "Xinput", ProtoHookIDs::XinputHookID },
		{ "Game.ProtoInput.GetCursorInfoHook", false, "GetCursorInfo", ProtoHookIDs::GetCursorInfoHookID },
		{ "Game.ProtoInput.SetWindowsHookHook", false, "SetWindowsHook", ProtoHookIDs::SetWindowsHookHookID },
		{ "Game.ProtoInput.GetRawInputBufferHook", false, "GetRawInputBuffer", ProtoHookIDs::GetRawInputBufferHookID }
	}; //some missing. check hookmanager.cpp

	std::vector<ProfileOption> messageFilters
	{
		{ "Game.ProtoInput.RawInputFilter", true, "RawInput", ProtoMessageFilterIDs::RawInputFilterID },
		{ "Game.ProtoInput.MouseMoveFilter", true, "MouseMove", ProtoMessageFilterIDs::MouseMoveFilterID },
		{ "Game.ProtoInput.MouseActivateFilter", true, "MouseActivate", ProtoMessageFilterIDs::MouseActivateFilterID },
		{ "Game.ProtoInput.WindowActivateFilter", true, "WindowActivate", ProtoMessageFilterIDs::WindowActivateFilterID },
		{ "Game.ProtoInput.WindowActivateAppFilter", true, "WindowActivateApp", ProtoMessageFilterIDs::WindowActivateAppFilterID },
		{ "Game.ProtoInput.MouseWheelFilter", true, "MouseWheel", ProtoMessageFilterIDs::MouseWheelFilterID },
		{ "Game.ProtoInput.MouseButtonFilter", true, "MouseButton", ProtoMessageFilterIDs::MouseButtonFilterID },
		{ "Game.ProtoInput.KeyboardButtonFilter", true, "KeyboardButton", ProtoMessageFilterIDs::KeyboardButtonFilterID },
		{ "Game.ProtoInput.PointerMessageTranslator", false, "PointerMessageTranslator", ProtoMessageFilterIDs::PointerMessageTranslatorID },
	};



	bool dinputToXinputRedirection = false;
	bool useOpenXinput = false;

	//reregister devices to game after hooking
	bool Reregisterinput = false;
	bool SendMessagesToSubWindows = false;

	bool TranslateMKBtoXinput = false;
	bool TranslateXinputtoMKB = false;

	bool XinputtoMKBstickinvert = false;
	bool ScanOption = false;
	bool Shoulderswappoints = false;
	bool XAstatic = false;
	bool XAclick = true;
	bool XAmove = true;
	bool XBstatic = false;
	bool XBclick = true;
	bool XBmove = true;
	bool XXstatic = false;
	bool XXclick = true;
	bool XXmove = true;
	bool XYstatic = false;
	bool XYclick = true;
	bool XYmove = true;
	int XinputtoMKBAkey = 0x52; //R
	int XinputtoMKBBkey = 0x47; //G
	int XinputtoMKBXkey = 0x45; //E
	int XinputtoMKBYkey = 0x43; //C
	int XinputtoMKBRSkey = 0x10;
	int XinputtoMKBLSkey = 0x20;
	int XinputtoMKBrightkey = 0x27;
	int XinputtoMKBleftkey = 0x25;
	int XinputtoMKBupkey = 0x26;
	int XinputtoMKBdownkey = 0x28;
	int XinputtoMKBstickR = 0x5A; //Z
	int XinputtoMKBstickL = 0x4D; //M
	int XinputtoMKBstickright = 0x44; //D
	int XinputtoMKBstickleft = 0x41; //A
	int XinputtoMKBstickup = 0x57; //W
	int XinputtoMKBstickdown = 0x53; //S
	int XinputtoMKBoption = 0x1B; //
	int XinputtoMKBstart = 0x0D;
	

	bool useFakeClipCursor = true;

	bool showCursorWhenImageUpdated = false;

	bool putMouseInsideWindow = false;
	
	bool drawFakeMouseCursor = true;
	bool drawFakeCursorFix = false;
	bool SetCursorPosHookMessages = false;
	bool allowMouseOutOfBounds = false;
	bool extendMouseBounds = false;
	bool toggleFakeCursorVisibilityShortcut = false;
	bool sendMouseMovementMessages = true;
	bool sendMouseButtonMessages = true;
	bool sendMouseWheelMessages = true;
	bool sendKeyboardButtonMessages = true;
	bool sendMouseDblClkMessages = false;
	
	bool focusMessageLoop = true;
	bool focusLoopSendWM_ACTIVATE = true;
	bool focusLoopSendWM_NCACTIVATE = false;
	bool focusLoopSendWM_ACTIVATEAPP = false;
	bool focusLoopSendWM_SETFOCUS = true;
	bool focusLoopSendWM_MOUSEACTIVATE = true;
	int focuslooptimer = 5;

	int XinputtoMKBsens = 4;
	int XinputtoMKBsensmult = 4;
	int XinputtoMKBDeadzone = 2;

	bool FocusLoopOnLock = false;
	std::vector<std::string> renameHandles{};
	std::vector<std::string> renameNamedPipeHandles{};

	std::vector<unsigned int> blockedMessages;
	
	// document saving/loading bools
	std::vector<std::pair<std::string, bool*>> JsBoolValues = {
		{"Game.ProtoInput.ReRegisterInput", &Reregisterinput},
		{"Game.ProtoInput.MessageSubWindows", &SendMessagesToSubWindows},
		{"Game.ProtoInput.TranslateMKBtoXinput", &TranslateMKBtoXinput},
		{"Game.ProtoInput.TranslateXinputtoMKB", &TranslateXinputtoMKB},
		{"Game.ProtoInput.TranslateXSwapSticks", &XinputtoMKBstickinvert},
		{"Game.ProtoInput.TranslateXScanner", &ScanOption},
		{"Game.ProtoInput.TranslateXShouldersNextPoint", &Shoulderswappoints},
		{"Game.ProtoInput.TranslateXAstatic", &XAstatic},
		{"Game.ProtoInput.TranslateXAPointClick", &XAclick},
		{"Game.ProtoInput.TranslateXAPointMove", &XAmove},
		{"Game.ProtoInput.TranslateXBstatic", &XBstatic},
		{"Game.ProtoInput.TranslateXBPointClick", &XBclick},
		{"Game.ProtoInput.TranslateXBPointMove", &XBmove},
		{"Game.ProtoInput.TranslateXXstatic", &XXstatic},
		{"Game.ProtoInput.TranslateXXPointClick", &XXclick},
		{"Game.ProtoInput.TranslateXXPointMove", &XXmove},
		{"Game.ProtoInput.TranslateXYstatic", &XYstatic},
		{"Game.ProtoInput.TranslateXYPointClick", &XYclick},
		{"Game.ProtoInput.TranslateXYPointMove", &XYmove},
		{"Game.ProtoInput.UseDinputRedirection", &dinputToXinputRedirection},
		{"Game.ProtoInput.UseOpenXinput", &useOpenXinput},
		{"Game.ProtoInput.ClipCursorHookCreatesFakeClip", &useFakeClipCursor},
		{"Game.ProtoInput.DontShowCursorWhenImageUpdated", &showCursorWhenImageUpdated},
		{"Game.ProtoInput.PutMouseInsideWindow", &putMouseInsideWindow},
		{"Game.ProtoInput.DrawFakeCursor", &drawFakeMouseCursor},
		{"Game.ProtoInput.DrawFakeCursorFix", &drawFakeCursorFix},
		{"Game.ProtoInput.SetCursorPosHookAlsoMessage", &SetCursorPosHookMessages},
		{"Game.ProtoInput.AllowFakeCursorOutOfBounds", &allowMouseOutOfBounds},
		{"Game.ProtoInput.ExtendFakeCursorBounds", &extendMouseBounds},
		{"Game.ProtoInput.EnableToggleFakeCursorVisibilityShortcut", &toggleFakeCursorVisibilityShortcut},
		{"Game.ProtoInput.SendMouseMovementMessages", &sendMouseMovementMessages},
		{"Game.ProtoInput.SendMouseButtonMessages", &sendMouseButtonMessages},
		{"Game.ProtoInput.SendMouseWheelMessages", &sendMouseWheelMessages},
		{"Game.ProtoInput.SendKeyboardButtonMessages", &sendKeyboardButtonMessages},
		{"Game.ProtoInput.SendMouseDblClkMessages", &sendMouseDblClkMessages},
		{"Game.ProtoInput.EnableFocusMessageLoop", &focusMessageLoop},
		{"Game.ProtoInput.FocusLoop_WM_ACTIVATE", &focusLoopSendWM_ACTIVATE},
		{"Game.ProtoInput.FocusLoop_WM_NCACTIVATE", &focusLoopSendWM_NCACTIVATE},
		{"Game.ProtoInput.FocusLoop_WM_ACTIVATEAPP", &focusLoopSendWM_ACTIVATEAPP},
		{"Game.ProtoInput.FocusLoop_WM_SETFOCUS", &focusLoopSendWM_SETFOCUS},
		{"Game.ProtoInput.FocusLoop_WM_MOUSEACTIVATE", &focusLoopSendWM_MOUSEACTIVATE}
	};

	std::vector<std::pair<std::string, int*>> JsIntValues = {
	{"Game.ProtoInput.FocusLoopIntervalMilliseconds", &focuslooptimer},
	{"Game.ProtoInput.TranslateXSensitivity", &XinputtoMKBsens},
	{"Game.ProtoInput.TranslateXDeadzone",&XinputtoMKBDeadzone },
	{"Game.ProtoInput.TranslateXAccelration", &XinputtoMKBsensmult}
	};


	template<class Archive>
	void serialize(Archive& archive)
	{
		archive(
			cereal::make_nvp("hooks", hooks),
			cereal::make_nvp("messageFilters", messageFilters),

			cereal::make_nvp("renameHandles", renameHandles),
			cereal::make_nvp("renameNamedPipeHandles", renameNamedPipeHandles),

			cereal::make_nvp("Reregisterinput", Reregisterinput),

			cereal::make_nvp("SendMessagesToSubWindows", SendMessagesToSubWindows),

			cereal::make_nvp("dinputToXinputRedirection", dinputToXinputRedirection),
			cereal::make_nvp("useOpenXinput", useOpenXinput),
			cereal::make_nvp("TranslateMKBtoXinput", TranslateMKBtoXinput),
			cereal::make_nvp("TranslateXinputtoMKB", TranslateXinputtoMKB),
			cereal::make_nvp("XinputtoMKBstickinvert", XinputtoMKBstickinvert),
			cereal::make_nvp("ScanOption", ScanOption),

			cereal::make_nvp("Shoulderswappoints", Shoulderswappoints),
			cereal::make_nvp("XAstatic", XAstatic),
			cereal::make_nvp("XAclick", XAclick),
			cereal::make_nvp("XAmove", XAmove),

			cereal::make_nvp("XBstatic", XBstatic),
			cereal::make_nvp("XBclick", XBclick),
			cereal::make_nvp("XBmove", XBmove),
			cereal::make_nvp("XXstatic", XXstatic),

			cereal::make_nvp("XXclick", XXclick),
			cereal::make_nvp("XXmove", XXmove),
			cereal::make_nvp("XYclick", XYclick),
			cereal::make_nvp("XYmove", XYmove),

			cereal::make_nvp("XinputtoMKBAkey", XinputtoMKBAkey),
			cereal::make_nvp("XinputtoMKBBkey", XinputtoMKBBkey),
			cereal::make_nvp("XinputtoMKBXkey", XinputtoMKBXkey),
			cereal::make_nvp("XinputtoMKBYkey", XinputtoMKBYkey),
			cereal::make_nvp("XinputtoMKBRSkey", XinputtoMKBRSkey),
			cereal::make_nvp("XinputtoMKBLSkey", XinputtoMKBLSkey),
			cereal::make_nvp("XinputtoMKBrightkey", XinputtoMKBrightkey),
			cereal::make_nvp("XinputtoMKBleftkey", XinputtoMKBleftkey),
			cereal::make_nvp("XinputtoMKBupkey", XinputtoMKBupkey),
			cereal::make_nvp("XinputtoMKBdownkey", XinputtoMKBdownkey),
			cereal::make_nvp("XinputtoMKBstickR", XinputtoMKBstickR),
			cereal::make_nvp("XinputtoMKBstickL", XinputtoMKBstickL),
			cereal::make_nvp("XinputtoMKBstickright", XinputtoMKBstickright),
			cereal::make_nvp("XinputtoMKBstickleft", XinputtoMKBstickleft),

			cereal::make_nvp("XinputtoMKBstickleft", XinputtoMKBstickleft),
			cereal::make_nvp("XinputtoMKBstickup", XinputtoMKBstickup),
			cereal::make_nvp("XinputtoMKBstickdown", XinputtoMKBstickdown),
			cereal::make_nvp("XinputtoMKBoption", XinputtoMKBoption),
			cereal::make_nvp("XinputtoMKBstart", XinputtoMKBstart),
			cereal::make_nvp("XinputtoMKBsens", XinputtoMKBsens),
			cereal::make_nvp("XinputtoMKBsensmult", XinputtoMKBsensmult),
			cereal::make_nvp("XinputtoMKBDeadzone", XinputtoMKBDeadzone),

			cereal::make_nvp("useFakeClipCursor", useFakeClipCursor),
			cereal::make_nvp("showCursorWhenImageUpdated", showCursorWhenImageUpdated),

			cereal::make_nvp("drawFakeMouseCursor", drawFakeMouseCursor),
			cereal::make_nvp("drawFakeCursorFix", drawFakeCursorFix),
			cereal::make_nvp("SetCursorPosHookMessages", SetCursorPosHookMessages),
			cereal::make_nvp("allowMouseOutOfBounds", allowMouseOutOfBounds),
			cereal::make_nvp("extendMouseBounds", extendMouseBounds),
			cereal::make_nvp("toggleFakeCursorVisibilityShortcut", toggleFakeCursorVisibilityShortcut),
			cereal::make_nvp("sendMouseMovementMessages", sendMouseMovementMessages),
			cereal::make_nvp("sendMouseButtonMessages", sendMouseButtonMessages),
			cereal::make_nvp("sendMouseWheelMessages", sendMouseWheelMessages),
			cereal::make_nvp("sendKeyboardButtonMessages", sendKeyboardButtonMessages),
			cereal::make_nvp("sendMouseDblClkMessages", sendMouseDblClkMessages),

			cereal::make_nvp("focusMessageLoop", focusMessageLoop),
			cereal::make_nvp("focusLoopSendWM_ACTIVATE", focusLoopSendWM_ACTIVATE),
			cereal::make_nvp("focusLoopSendWM_NCACTIVATE", focusLoopSendWM_NCACTIVATE),
			cereal::make_nvp("focusLoopSendWM_ACTIVATEAPP", focusLoopSendWM_ACTIVATEAPP),
			cereal::make_nvp("focusLoopSendWM_SETFOCUS", focusLoopSendWM_SETFOCUS),
			cereal::make_nvp("focusLoopSendWM_MOUSEACTIVATE", focusLoopSendWM_MOUSEACTIVATE),


			cereal::make_nvp("blockedMessages", blockedMessages)
		);
	}

	static void SaveToFile(const Profile& data, const std::string& name, bool NewHandler);
	static void LoadFromFile(Profile& data, const std::string& name);
	static void ResetProfile(Profile& data);
	static bool DoesProfileFileAlreadyExist(const std::string& name);
	static std::vector<std::string> GetAllProfiles();
};

}