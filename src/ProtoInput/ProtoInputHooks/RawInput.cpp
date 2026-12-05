#include "RawInput.h"
#include "Gui.h"
#include <cassert>
#include <windows.h>
#include <windowsx.h>
#include <iostream>
#include <vector>
#include "HookManager.h"
#include "FakeMouseKeyboard.h"
#include <unordered_map>
#include "HwndSelector.h"
#include "MouseWheelFilter.h"
#include "MouseButtonFilter.h"
#include "StateInfo.h"
#include "FakeCursor.h"
#include "protoinpututil.h"
#include "KeyboardButtonFilter.h"
#include "MessageFilterHook.h"
#include "TranslateXtoMKB.h"
#include "XinputHook.h"
#include "SetWindowsHookHook.h"
namespace Proto
{

RawInputState RawInput::rawInputState{};
std::bitset<9> RawInput::usages{};
std::vector<HWND> RawInput::forwardingWindows{};
bool RawInput::forwardRawInput = true; 
bool RawInput::MessageAllWindows = false;
bool RawInput::lockInputToggleEnabled = false;
bool RawInput::rawInputBypass = false;

size_t RawInput::BufferCounter = 0;
RAWINPUT RawInput::inputBuffer[RawInputBufferSize]{};

bool RawInput::TranslateXinputtoMKB;
bool RawInput::TranslateXinputtoMKB2; //copy to prevent crash
bool RawInput::locked = false;
bool RawInput::alreadyAddToACL = false;

//header copies for X to MKB
RAWINPUT RawInput::FakeMouseDevice;
RAWINPUT RawInput::FakeKbDevice;
bool gotheaderm, gotheaderk = false;

// getrawinputbuffer
bool RawInput::InputQ = false; 

HWND ChildselectedHwnd = nullptr;

const std::vector<USAGE> RawInput::usageTypesOfInterest
{
		HID_USAGE_GENERIC_POINTER,
		HID_USAGE_GENERIC_MOUSE,
		HID_USAGE_GENERIC_JOYSTICK,
		HID_USAGE_GENERIC_GAMEPAD,
		HID_USAGE_GENERIC_KEYBOARD,
		HID_USAGE_GENERIC_KEYPAD,
		HID_USAGE_GENERIC_MULTI_AXIS_CONTROLLER
};

HWND RawInput::rawInputHwnd = nullptr;


void SearchAndSendInput(int X, int Y, int msg, WPARAM wparam, LPARAM lparam)
{
	ChildselectedHwnd = nullptr;
	if (msg == WM_LBUTTONDOWN)
	{ 
		HwndSelector::allwindows.clear();
		HwndSelector::GetAllProcessWindows();
		//Sleep(1);
	}
	HWND parent = (HWND)HwndSelector::GetSelectedHwnd();
	if (!parent)
		return;

	POINT pt{ X, Y };

	HWND bestHwnd = nullptr;
	LONG bestArea = LONG_MAX;

	size_t count = HwndSelector::allwindows.size();

	for (size_t i = 0; i < count; ++i)
	{
		HWND child = HwndSelector::allwindows[i];
		if (!IsWindow(child) || child == parent)
			continue;

		RECT rc{};
		if (!GetWindowRect(child, &rc))
			continue;


		MapWindowPoints(HWND_DESKTOP, parent, (POINT*)&rc, 2);

		if (PtInRect(&rc, pt))
		{
			LONG width = rc.right - rc.left;
			LONG height = rc.bottom - rc.top;
			LONG area = width * height;

			if (area < bestArea)
			{
				bestArea = area;
				bestHwnd = child;
			}

		}
	}
	if (!bestHwnd) {
		ChildselectedHwnd = nullptr; 
		return; 
	}
	POINT ptChild = pt;
	MapWindowPoints(parent, bestHwnd, &ptChild, 1);

	LPARAM lp = MAKELPARAM(ptChild.x, ptChild.y);
	PostMessageW(bestHwnd, msg, wparam, lp);

	ChildselectedHwnd = bestHwnd;
}

void Mousemessagesender(HWND window, int msg, WPARAM wparam, LPARAM lparam)
{
	PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), msg, wparam, lparam);
	if (RawInput::MessageAllWindows)
		SearchAndSendInput(FakeMouseKeyboard::GetMouseState().x, FakeMouseKeyboard::GetMouseState().y, msg, wparam, lparam);
	if (SetWindowsHookHook::Messagehooked && SetWindowsHookHook::gameshookcallMessage != nullptr)
		SetWindowsHookHook::FireFakeGetMessage(msg, wparam, lparam);
	if (MessageFilterHook::IsPointerTranslateEnabled())
	{
		if (msg == WM_MOUSEMOVE) /// ||  || msg == WM_LBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP
			msg = InputMsgTranslator::WM_MOUSEMOVEtoP;
		if ( msg == WM_LBUTTONDOWN) /// ||  || msg == WM_LBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP
			msg = InputMsgTranslator::WM_LBUTTONDOWNtoP;
		if (msg == WM_LBUTTONUP) /// ||  || msg == WM_LBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP
			msg = InputMsgTranslator::WM_LBUTTONUPtoP;
		if (msg == WM_RBUTTONDOWN) /// ||  || msg == WM_LBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP
			msg = InputMsgTranslator::WM_RBUTTONDOWNtoP;
		if (msg == WM_RBUTTONUP) /// ||  || msg == WM_LBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP
			msg = InputMsgTranslator::WM_RBUTTONUPtoP;
		if (msg == WM_MBUTTONDOWN) /// ||  || msg == WM_LBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP
			msg = InputMsgTranslator::WM_MBUTTONDOWNtoP;
		if (msg == WM_MBUTTONUP) /// ||  || msg == WM_LBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP
			msg = InputMsgTranslator::WM_MBUTTONUPtoP;
		if (msg == WM_XBUTTONUP) /// ||  || msg == WM_LBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP
			msg = InputMsgTranslator::WM_XBUTTONUPtoP;
		if (msg == WM_XBUTTONDOWN) /// ||  || msg == WM_LBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP
			msg = InputMsgTranslator::WM_XBUTTONDOWNtoP;
		if (msg == WM_MOUSEWHEEL) /// ||  || msg == WM_LBUTTONUP || msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP
			msg = InputMsgTranslator::WM_MOUSEWHEELtoP;
		if (msg != WM_MOUSEMOVE)
			PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), msg, wparam, lparam);
	}
}

void RawInput::SendInputMessages(const RAWMOUSE& data) //almost. Mousemessagesender is the end
{
	// This is used a lot in sending messages
	const unsigned int mouseMkFlags = FakeMouseKeyboard::GetMouseMkFlags();
	const unsigned int mousePointLparam = MAKELPARAM(FakeMouseKeyboard::GetMouseState().x, FakeMouseKeyboard::GetMouseState().y);

	// Send mouse wheel
	if (rawInputState.sendMouseWheelMessages)
	{
		if ((data.usButtonFlags & RI_MOUSE_WHEEL) != 0)
		{
			const unsigned int wparam = (data.usButtonData << 16)
				| MouseWheelFilter::protoInputSignature
				| mouseMkFlags;
			if (rawInputState.sendMouseDblClkMessages)
			{
				//mousewheel messages use screen coordinates instead of client coordinates
				POINT screen;
				screen.x = FakeMouseKeyboard::GetMouseState().x;
				screen.y = FakeMouseKeyboard::GetMouseState().y;
				ClientToScreen((HWND)HwndSelector::GetSelectedHwnd(), &screen);
				LPARAM newmousePoint = MAKELPARAM(screen.x, screen.y);
				PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), WM_MOUSEWHEEL, wparam, newmousePoint);
			}
			else PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), WM_MOUSEWHEEL, wparam, mousePointLparam);
		}
	}


	// Send mouse double click messages (if sendMouseDblClkMessages is TRUE override sendMouseButtonMessages)
	if (rawInputState.sendMouseDblClkMessages) {
		static DWORD lastClickTime[5] = { 0 }; // For left, right, middle, X1, and X2 buttons
		static POINT lastClickPos[5] = { {0, 0} };
		DWORD currentTime = GetTickCount();
		POINT currentPos = { FakeMouseKeyboard::GetMouseState().x, FakeMouseKeyboard::GetMouseState().y };

		struct ButtonEvent {
			int downFlag, upFlag, downMsg, dblClickMsg, upMsg;
			DWORD signature;
		} events[5] = {
			{RI_MOUSE_LEFT_BUTTON_DOWN, RI_MOUSE_LEFT_BUTTON_UP, WM_LBUTTONDOWN, WM_LBUTTONDBLCLK, WM_LBUTTONUP, 0},
			{RI_MOUSE_MIDDLE_BUTTON_DOWN, RI_MOUSE_MIDDLE_BUTTON_UP, WM_MBUTTONDOWN, WM_MBUTTONDBLCLK, WM_MBUTTONUP, 0},
			{RI_MOUSE_RIGHT_BUTTON_DOWN, RI_MOUSE_RIGHT_BUTTON_UP, WM_RBUTTONDOWN, WM_RBUTTONDBLCLK, WM_RBUTTONUP, 0},
			{RI_MOUSE_BUTTON_4_DOWN, RI_MOUSE_BUTTON_4_UP, WM_XBUTTONDOWN, WM_XBUTTONDBLCLK, WM_XBUTTONUP, XBUTTON1 << 16},
			{RI_MOUSE_BUTTON_5_DOWN, RI_MOUSE_BUTTON_5_UP, WM_XBUTTONDOWN, WM_XBUTTONDBLCLK, WM_XBUTTONUP, XBUTTON2 << 16}
		};

		for (int i = 0; i < 5; ++i) {
			if (data.usButtonFlags & events[i].downFlag) {
				if (currentTime - lastClickTime[i] < GetDoubleClickTime() &&
					abs(currentPos.x - lastClickPos[i].x) < GetSystemMetrics(SM_CXDOUBLECLK) &&
					abs(currentPos.y - lastClickPos[i].y) < GetSystemMetrics(SM_CYDOUBLECLK))
				{
					PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), events[i].dblClickMsg,
						mouseMkFlags | events[i].signature | MouseButtonFilter::signature, mousePointLparam);
				}
				else {
					PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), events[i].downMsg,
						mouseMkFlags | events[i].signature | MouseButtonFilter::signature, mousePointLparam);
				}
				lastClickTime[i] = currentTime;
				lastClickPos[i] = currentPos;
			}
			if (data.usButtonFlags & events[i].upFlag) {
				PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), events[i].upMsg,
					mouseMkFlags | events[i].signature | MouseButtonFilter::signature, mousePointLparam);
			}
		}
	}
	// Send mouse button messages
	else if (rawInputState.sendMouseButtonMessages)
	{
		if ((data.usButtonFlags & RI_MOUSE_LEFT_BUTTON_DOWN) != 0)
		{
			Mousemessagesender((HWND)HwndSelector::GetSelectedHwnd(), WM_LBUTTONDOWN, mouseMkFlags | MouseButtonFilter::signature, mousePointLparam);
		}
		if ((data.usButtonFlags & RI_MOUSE_LEFT_BUTTON_UP) != 0)
		{
			Mousemessagesender((HWND)HwndSelector::GetSelectedHwnd(), WM_LBUTTONUP, mouseMkFlags | MouseButtonFilter::signature, mousePointLparam);
		}
		if ((data.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_DOWN) != 0)
		{
			Mousemessagesender((HWND)HwndSelector::GetSelectedHwnd(), WM_MBUTTONDOWN, mouseMkFlags | MouseButtonFilter::signature, mousePointLparam);
		}
		if ((data.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_UP) != 0)
		{
			Mousemessagesender((HWND)HwndSelector::GetSelectedHwnd(), WM_MBUTTONUP, mouseMkFlags | MouseButtonFilter::signature, mousePointLparam);
		}
		if ((data.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_DOWN) != 0)
		{
			Mousemessagesender((HWND)HwndSelector::GetSelectedHwnd(), WM_RBUTTONDOWN, mouseMkFlags | MouseButtonFilter::signature, mousePointLparam);
		}
		if ((data.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_UP) != 0)
		{
			Mousemessagesender((HWND)HwndSelector::GetSelectedHwnd(), WM_RBUTTONUP, mouseMkFlags | MouseButtonFilter::signature, mousePointLparam);
		}
		if ((data.usButtonFlags & RI_MOUSE_BUTTON_4_DOWN) != 0)
			PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), WM_XBUTTONDOWN, (mouseMkFlags | MK_XBUTTON1) | (XBUTTON1 << 16) | MouseButtonFilter::signature, mousePointLparam);
		if ((data.usButtonFlags & RI_MOUSE_BUTTON_4_UP) != 0)
			PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), WM_XBUTTONUP, (mouseMkFlags | MK_XBUTTON1) | (XBUTTON1 << 16) | MouseButtonFilter::signature, mousePointLparam);

		if ((data.usButtonFlags & RI_MOUSE_BUTTON_5_DOWN) != 0)
			PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), WM_XBUTTONDOWN, (mouseMkFlags | MK_XBUTTON2) | (XBUTTON2 << 16) | MouseButtonFilter::signature, mousePointLparam);
		if ((data.usButtonFlags & RI_MOUSE_BUTTON_5_UP) != 0)
			PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), WM_XBUTTONUP, (mouseMkFlags | MK_XBUTTON2) | (XBUTTON2 << 16) | MouseButtonFilter::signature, mousePointLparam);
	}

	// WM_MOUSEMOVE
	if (rawInputState.sendMouseMoveMessages)
	{
		Mousemessagesender((HWND)HwndSelector::GetSelectedHwnd(), WM_MOUSEMOVE, mouseMkFlags, mousePointLparam);
	}
	FakeCursor::NotifyUpdatedCursorPosition();
}

void RawInput::ProcessMouseInput(const RAWMOUSE& data, HANDLE deviceHandle)
{	

	// Update fake mouse position
	if ((data.usFlags & MOUSE_MOVE_ABSOLUTE) == MOUSE_MOVE_ABSOLUTE)
	{ 
		const bool isVirtualDesktop = (data.usFlags & MOUSE_VIRTUAL_DESKTOP) == MOUSE_VIRTUAL_DESKTOP;

		// const int width = GetSystemMetrics(isVirtualDesktop ? SM_CXVIRTUALSCREEN : SM_CXSCREEN);
		// const int height = GetSystemMetrics(isVirtualDesktop ? SM_CYVIRTUALSCREEN : SM_CYSCREEN);

		static int widthVirtual = GetSystemMetrics(SM_CXVIRTUALSCREEN);
		static int widthNonVirtual = GetSystemMetrics(SM_CXSCREEN);
		static int heightVirtual = GetSystemMetrics(SM_CYVIRTUALSCREEN);
		static int heightNonVirtual = GetSystemMetrics(SM_CYSCREEN);
		
		const int absoluteX = int((data.lLastX / 65535.0f) * (isVirtualDesktop ? widthVirtual : widthNonVirtual));
		const int absoluteY = int((data.lLastY / 65535.0f) * (isVirtualDesktop ? heightVirtual : heightNonVirtual));

		static std::unordered_map<HANDLE, std::pair<int, int>> oldPositions{};
		
		if (const auto find = oldPositions.find(deviceHandle); find != oldPositions.end())
		{
			FakeMouseKeyboard::AddMouseDelta(absoluteX - find->second.first, absoluteY - find->second.second);
		}
		else
		{
			oldPositions.emplace(std::make_pair( deviceHandle, std::pair<int, int>{ absoluteX, absoluteY } ));
		}		
	}
	else if (data.lLastX != 0 || data.lLastY != 0)
	{
		const int relativeX = data.lLastX;
		const int relativeY = data.lLastY;
		FakeMouseKeyboard::AddMouseDelta(relativeX, relativeY);
	}

	// Set vkeys (GetKeyState/etc can be used to get the mouse buttons state)
	if ((data.usButtonFlags & RI_MOUSE_LEFT_BUTTON_DOWN) != 0)
		FakeMouseKeyboard::ReceivedKeyPressOrRelease(VK_LBUTTON, true);
	if ((data.usButtonFlags & RI_MOUSE_LEFT_BUTTON_UP) != 0)
		FakeMouseKeyboard::ReceivedKeyPressOrRelease(VK_LBUTTON, false);

	if ((data.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_DOWN) != 0)
		FakeMouseKeyboard::ReceivedKeyPressOrRelease(VK_MBUTTON, true);
	if ((data.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_UP) != 0)
		FakeMouseKeyboard::ReceivedKeyPressOrRelease(VK_MBUTTON, false);

	if ((data.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_DOWN) != 0)
		FakeMouseKeyboard::ReceivedKeyPressOrRelease(VK_RBUTTON, true);
	if ((data.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_UP) != 0)
		FakeMouseKeyboard::ReceivedKeyPressOrRelease(VK_RBUTTON, false);

	if ((data.usButtonFlags & RI_MOUSE_BUTTON_4_DOWN) != 0)
		FakeMouseKeyboard::ReceivedKeyPressOrRelease(VK_XBUTTON1, true);
	if ((data.usButtonFlags & RI_MOUSE_BUTTON_4_UP) != 0)
		FakeMouseKeyboard::ReceivedKeyPressOrRelease(VK_XBUTTON1, false);

	if ((data.usButtonFlags & RI_MOUSE_BUTTON_5_DOWN) != 0)
		FakeMouseKeyboard::ReceivedKeyPressOrRelease(VK_XBUTTON2, true);
	if ((data.usButtonFlags & RI_MOUSE_BUTTON_5_UP) != 0)
		FakeMouseKeyboard::ReceivedKeyPressOrRelease(VK_XBUTTON2, false);

	if (!XinputHook::TranslateMKBtoXinput)
		RawInput::SendInputMessages(data);
}

void RawInput::SendKeyMessage(const RAWKEYBOARD& data, bool pressed)
{
	if (pressed && FakeCursor::GetToggleVisilbityShorcutEnabled() && data.VKey == FakeCursor::GetToggleVisibilityVkey())
	{
		FakeCursor::SetCursorVisibility(!FakeCursor::GetCursorVisibility());
		return;
	}

	if (rawInputState.sendKeyboardPressMessages)
	{
		if (pressed)
		{
			unsigned int lparam = 0;

			lparam |= 1; // Repeat bit
			lparam |= (data.MakeCode << 16); // Scan code

			if (FakeMouseKeyboard::IsKeyStatePressed(data.VKey))
			{
				lparam |= (1 << 30);
			}

			if (FakeMouseKeyboard::IsExtendedKeyStatePressed(data.VKey))
			{
				lparam |= (1 << 24); // Set the extended-key flag
			}

			PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), WM_KEYDOWN,
				MessageFilterHook::IsKeyboardButtonFilterEnabled() ? data.VKey | KeyboardButtonFilter::signature : data.VKey,
				lparam);

			if (ChildselectedHwnd != nullptr)
				PostMessageW(ChildselectedHwnd, WM_KEYDOWN,
					MessageFilterHook::IsKeyboardButtonFilterEnabled() ? data.VKey | KeyboardButtonFilter::signature : data.VKey,
					lparam);
		}
		else
		{
			unsigned int lparam = 0;
			lparam |= 1; // Repeat count (always 1 for key up)
			lparam |= (data.MakeCode << 16); // Scan code
			lparam |= (1 << 30); // Previous key state (always 1 for key up)
			lparam |= (1 << 31); // Transition state (always 1 for key up)

			if (FakeMouseKeyboard::IsExtendedKeyStatePressed(data.VKey))
			{
				lparam |= (1 << 24); // Set the extended-key flag
			}

			PostMessageW((HWND)HwndSelector::GetSelectedHwnd(), WM_KEYUP,
				MessageFilterHook::IsKeyboardButtonFilterEnabled() ? data.VKey | KeyboardButtonFilter::signature : data.VKey,
				lparam);
			if (ChildselectedHwnd != nullptr)
				PostMessageW(ChildselectedHwnd, WM_KEYUP,
					MessageFilterHook::IsKeyboardButtonFilterEnabled() ? data.VKey | KeyboardButtonFilter::signature : data.VKey,
					lparam);
		}
	}
}
void RawInput::ProcessKeyboardInput(const RAWKEYBOARD& data, HANDLE deviceHandle)
{
	const bool released = (data.Flags & RI_KEY_BREAK) != 0;
	const bool pressed = !released;

	if (!XinputHook::TranslateMKBtoXinput)
		RawInput::SendKeyMessage(data, pressed);
	
	FakeMouseKeyboard::ReceivedKeyPressOrRelease(data.VKey, pressed);
}



void RawInput::ToggleLockInput() 
{
	RawInput::locked = !RawInput::locked;
	static unsigned int loopThreadId = 0;
	loopThreadId = LockInput(locked);
	// Add the looping thread to the ACL so it can still use ClipCursor, etc
	if (!RawInput::alreadyAddToACL && loopThreadId != 0)
	{
		RawInput::alreadyAddToACL = true;
		printf("Adding loop thread %d to ACL\n", loopThreadId);
		AddThreadToACL(loopThreadId);
	}
	if (locked)
		SuspendExplorer();
	else
		RestartExplorer();
}

void RawInput::ProcessRawInput(HRAWINPUT rawInputHandle, bool inForeground, const MSG& msg)
{
	// if (rawInputBypass)
	// {
	// 	for (const auto& hwnd : forwardingWindows)
	// 	{
	// 		PostMessageW(hwnd, WM_INPUT, msg.wParam, msg.lParam);
	// 	}
	// 	
	// 	return;
	// }
	
	RAWINPUT rawinput;
	UINT cbSize;
	
	if (0 != GetRawInputData(rawInputHandle, RID_INPUT, nullptr, &cbSize, sizeof(RAWINPUTHEADER)))
		return;

	// This seems to happen with a PS4 controller plugged in, giving a stack corruption (yay)
	// If we ever need HID input, create a large memory buffer, then reinterpret the pointer to the buffer as a RAWINPUT*
	// (HID input has variable size)
	if (cbSize > sizeof(RAWINPUT)) 
		return;
	
	if (cbSize != GetRawInputData(rawInputHandle, RID_INPUT, &rawinput, &cbSize, sizeof(RAWINPUTHEADER)))
		return;
		
	rawinput.header.wParam = RIM_INPUT; // Sent in the foreground

	const int index = StateInfo::info.instanceIndex;
	
	//fake input injection headers. for XtoMKB
	if (gotheaderm == false)
	{ 
		if (rawinput.header.dwType == RIM_TYPEMOUSE)
		{
			RawInput::FakeMouseDevice.header = rawinput.header;
			gotheaderm = true;
		}
	}
	if (gotheaderk == false)
	{
		if (rawinput.header.dwType == RIM_TYPEKEYBOARD)
		{
			RawInput::FakeKbDevice.header = rawinput.header;
			gotheaderk = true;
		}
	}

	// Shortcut to open UI (doesn't care about what keyboard is attached)
	if (rawinput.header.dwType == RIM_TYPEKEYBOARD && index >= 1 && index <= 9 && (rawinput.data.keyboard.VKey == 0x30 + index))
	{
		static bool keyDown = false;
		if (rawinput.data.keyboard.Flags == RI_KEY_MAKE && !keyDown)
		{
			
			keyDown = true;
	
			// Key just pressed
			if ((GetAsyncKeyState(VK_RCONTROL) & ~1) != 0 && (GetAsyncKeyState(VK_RMENU) & ~1) != 0)
			// if ((GetAsyncKeyState(VK_LCONTROL) & ~1) != 0 && (GetAsyncKeyState(VK_LMENU) & ~1) != 0)
			{
				//FakeCursor::Showmessage = 2;
				Proto::ToggleWindow();
			}			
		}
	
		if (rawinput.data.keyboard.Flags == RI_KEY_BREAK && keyDown)
		{
			keyDown = false;
		}
	}
	
	// Need to occasionally update the window is case the main window changes (e.g. because of a launcher) or the main window is resized
	if (rawinput.header.dwType == RIM_TYPEMOUSE && (rawinput.data.mouse.usButtonFlags & RI_MOUSE_LEFT_BUTTON_UP) != 0)
	{
		//TODO: This may waste CPU? (But need a way to update window otherwise)
		//if (HwndSelector::GetSelectedHwnd() == 0)
		HwndSelector::UpdateMainHwnd(false);
	
		HwndSelector::UpdateWindowBounds();
	}
	
	
	// Lock input toggle
	if (lockInputToggleEnabled && rawinput.header.dwType == RIM_TYPEKEYBOARD && rawinput.data.keyboard.VKey == VK_HOME && rawinput.data.keyboard.Message == WM_KEYUP)
	{
		printf(locked ? "Locking input\n" : "Unlocking input\n");
		RawInput::ToggleLockInput();
		//FakeCursor::Showmessage = 3;
	}
	
	
	//TODO: handle forwarding HID input

	//attempted:
	//std::byte type large, in array[inputbuffer]. then resize byte to size rawinput, 
	// and copy it over in getrawinputdatahook. worked for controller, but not mouse and keyboard.
	// used seperate signature on HID input so std::byte was only used on hid. example: 0xAB000000 for mouse+kb
	//then 0xAC000000 for HID. worked well on a pure raw controller game, but crashed on games with registered mouse+KB also.
	//could be because i did not seperate what window to send input message, as game was not meant to receive the messages,
	//or the custom Dinput8 that i built that polled rawinput for controller.
	//possible to try again, but then i think getting usages need to be array, so check each window seperatly what devices it is registered for
	
	if (
		(	
			(!rawInputState.externalFreezeInput && !rawInputState.freezeInput && (!rawInputState.freezeInputWhileGuiOpened || !rawInputState.guiOpened))
			||
			rawInputBypass
		)
		
		&& 
		
		forwardRawInput)
	{
		const bool dataIsMouse = rawinput.header.dwType == RIM_TYPEMOUSE;
		const bool dataIsKeyboard = rawinput.header.dwType == RIM_TYPEKEYBOARD;
		const bool selectedThisMouse = std::find(rawInputState.selectedMouseHandles.begin(), rawInputState.selectedMouseHandles.end(), rawinput.header.hDevice) != rawInputState.selectedMouseHandles.end();
		const bool selectedThisKeyboard = std::find(rawInputState.selectedKeyboardHandles.begin(), rawInputState.selectedKeyboardHandles.end(), rawinput.header.hDevice) != rawInputState.selectedKeyboardHandles.end();
		const bool allowMouse = dataIsMouse && (rawInputBypass || selectedThisMouse);
		const bool allowKeyboard = dataIsKeyboard && (rawInputBypass ||  selectedThisKeyboard);
		
		if (allowMouse || allowKeyboard)
		{
			if (!rawInputBypass) //!XinputHook::TranslateMKBtoXinput
			{
				if (allowMouse)
					ProcessMouseInput(rawinput.data.mouse, rawinput.header.hDevice);
				else if (allowKeyboard)
					ProcessKeyboardInput(rawinput.data.keyboard, rawinput.header.hDevice);
			}
	
			if ((allowMouse && usages[HID_USAGE_GENERIC_MOUSE]) || (allowKeyboard && usages[HID_USAGE_GENERIC_KEYBOARD]))
			// if ((allowMouse) || (allowKeyboard))
			{
				// The game is going to lag behind the data we get by a few times, so store in an array and pass the index as a message parameter
				static size_t inputBufferCounter = 0;
				inputBufferCounter = (inputBufferCounter + 1) % RawInputBufferSize;
				inputBuffer[inputBufferCounter] = rawinput;
				const LPARAM x = (inputBufferCounter) | 0xAB000000;

				//EnterCriticalSection(&RawInput::criticalSection);

				RawInput::BufferCounter = inputBufferCounter; // after copy. the number is set. to be used by rawinputbufferhook
				RawInput::InputQ = true;

				//LeaveCriticalSection(&RawInput::criticalSection);
				if (!XinputHook::TranslateMKBtoXinput && HookManager::IsInstalled(GetRawInputDataHookID))
				{
					for (const auto& hwnd : RawInput::forwardingWindows)
					{
							PostMessageW(hwnd, WM_INPUT, RIM_INPUT, x);
					}
				}
			}
		}
	}
}

LRESULT WINAPI RawInputWindowWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	// case WM_SYSCOMMAND:
	// 	if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
	// 		return 0;
	// 	break;
	case WM_DESTROY:
	{
		printf("Raw input window posting quit message\n");
		PostQuitMessage(0);
		return 0;
	}
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}

DWORD WINAPI RawInputWindowThread(LPVOID lpParameter)
{
	printf("Starting Raw Input window thread\n");

	AddThreadToACL(GetCurrentThreadId());

	const auto hinstance = GetModuleHandle(nullptr);

	WNDCLASS wc = { 0 };
	wc.lpfnWndProc = RawInputWindowWndProc;
	wc.hInstance = hinstance;
	wc.hbrBackground = (HBRUSH)(COLOR_BACKGROUND);
	const wchar_t* className = L"PROTORAWINPUT";
	wc.lpszClassName = className;
	wc.style = CS_OWNDC;

	if (RegisterClass(&wc))
	{
		RawInput::rawInputHwnd = CreateWindowW(
			wc.lpszClassName,
			L"Proto Input: Raw Input window",
			0,
			0, 0, 300, 300,
			nullptr, nullptr,
			hinstance,
			nullptr);

		UpdateWindow(RawInput::rawInputHwnd);

		//TODO: cleanup window
		// DestroyWindow(hwnd);
		// UnregisterClassW(className, wc.hInstance);
	}
	else { MessageBoxA(NULL, "rawinputwindow failed registerclass", "grave error. shutdown recommended", MB_OK);  } //great error


	MSG msg;
	ZeroMemory(&msg, sizeof(msg));
	while (msg.message != WM_QUIT)
	{
		
		//if (PeekMessage(&msg, RawInput::rawInputHwnd, 0U, 0U, PM_REMOVE))
		//if (GetMessage(&msg, RawInput::rawInputHwnd, 0U, 0U))
		if (GetMessage(&msg, RawInput::rawInputHwnd, WM_INPUT, WM_INPUT))
		{
			
			// if (msg.message == WM_INPUT)
			{
				RawInput::ProcessRawInput((HRAWINPUT)msg.lParam, GET_RAWINPUT_CODE_WPARAM(msg.wParam) == RIM_INPUT, msg);
			}

			TranslateMessage(&msg);
			DispatchMessage(&msg);
			continue;
		}
	}

	printf("End of raw input window thread\n");

	return 0;
}

void RawInput::RefreshDevices()
{
	unsigned int numDevices = 0;
	GetRawInputDeviceList(NULL, &numDevices, sizeof(RAWINPUTDEVICELIST));
	auto deviceArray = std::make_unique<RAWINPUTDEVICELIST[]>(numDevices);
	GetRawInputDeviceList(&deviceArray[0], &numDevices, sizeof(RAWINPUTDEVICELIST));

	const auto oldKbCount = rawInputState.keyboardHandles.size();
	const auto oldMouseCount = rawInputState.mouseHandles.size();

	rawInputState.keyboardHandles.clear();
	rawInputState.mouseHandles.clear();

	std::cout << "Raw input devices:\n";
	for (unsigned int i = 0; i < numDevices; ++i)
	{
		auto* device = &deviceArray[i];
		std::cout << (device->dwType == RIM_TYPEHID ? "HID" : device->dwType == RIM_TYPEKEYBOARD ? "Keyboard" : "Mouse")
			<< ": " << device->hDevice << std::endl;

		if (device->dwType == RIM_TYPEKEYBOARD)
		{
			rawInputState.keyboardHandles.push_back(device->hDevice);
		}
		else if (device->dwType == RIM_TYPEMOUSE)
		{
			rawInputState.mouseHandles.push_back(device->hDevice);
		}
	}

	// Device handle 0
	rawInputState.keyboardHandles.push_back(0);
	rawInputState.mouseHandles.push_back(0);

	// Add the new devices to the deselected list
	for (const auto mouse : rawInputState.mouseHandles)
	{
		if (std::find(rawInputState.selectedMouseHandles.begin(), rawInputState.selectedMouseHandles.end(), mouse) == rawInputState.selectedMouseHandles.end()
			&& std::find(rawInputState.deselectedMouseHandles.begin(), rawInputState.deselectedMouseHandles.end(), mouse) == rawInputState.deselectedMouseHandles.end())
		{
			rawInputState.deselectedMouseHandles.push_back(mouse);
		}
	}
	for (const auto keyboard : rawInputState.keyboardHandles)
	{
		if (std::find(rawInputState.selectedKeyboardHandles.begin(), rawInputState.selectedKeyboardHandles.end(), keyboard) == rawInputState.selectedKeyboardHandles.end()
			&& std::find(rawInputState.deselectedKeyboardHandles.begin(), rawInputState.deselectedKeyboardHandles.end(), keyboard) == rawInputState.deselectedKeyboardHandles.end())
		{
			rawInputState.deselectedKeyboardHandles.push_back(keyboard);
		}
	}

	// If any devices are unplugged, remove them //mouse
	for (int i = rawInputState.selectedMouseHandles.size() - 1; i >= 0; --i)
	{
		if (std::find(rawInputState.mouseHandles.begin(), rawInputState.mouseHandles.end(), rawInputState.selectedMouseHandles[i]) == rawInputState.mouseHandles.end())
			rawInputState.selectedMouseHandles.erase(rawInputState.selectedMouseHandles.begin() + i);
	}
	for (int i = rawInputState.deselectedMouseHandles.size() - 1; i >= 0; --i)
	{
		if (std::find(rawInputState.mouseHandles.begin(), rawInputState.mouseHandles.end(), rawInputState.deselectedMouseHandles[i]) == rawInputState.mouseHandles.end())
			rawInputState.deselectedMouseHandles.erase(rawInputState.deselectedMouseHandles.begin() + i);
	}
	//keyboard
	for (int i = rawInputState.selectedKeyboardHandles.size() - 1; i >= 0; --i)
	{
		if (std::find(rawInputState.keyboardHandles.begin(), rawInputState.keyboardHandles.end(), rawInputState.selectedKeyboardHandles[i]) == rawInputState.keyboardHandles.end())
			rawInputState.selectedKeyboardHandles.erase(rawInputState.selectedKeyboardHandles.begin() + i);
	}
	for (int i = rawInputState.deselectedKeyboardHandles.size() - 1; i >= 0; --i)
	{
		if (std::find(rawInputState.keyboardHandles.begin(), rawInputState.keyboardHandles.end(), rawInputState.deselectedKeyboardHandles[i]) == rawInputState.keyboardHandles.end())
			rawInputState.deselectedKeyboardHandles.erase(rawInputState.deselectedKeyboardHandles.begin() + i);
	}
}

void RawInput::AddSelectedMouseHandle(unsigned handle)
{
	if (std::find(rawInputState.selectedMouseHandles.begin(), rawInputState.selectedMouseHandles.end(), (void*)handle) == rawInputState.selectedMouseHandles.end())
		rawInputState.selectedMouseHandles.push_back((void*)handle);

	for (int i = rawInputState.deselectedMouseHandles.size() - 1; i >= 0; --i)
	{
		if (rawInputState.deselectedMouseHandles[i] == (void*)handle)
			rawInputState.deselectedMouseHandles.erase(rawInputState.deselectedMouseHandles.begin() + i);
	}
}

void RawInput::AddSelectedKeyboardHandle(unsigned handle)
{
	if (std::find(rawInputState.selectedKeyboardHandles.begin(), rawInputState.selectedKeyboardHandles.end(), (void*)handle) == rawInputState.selectedKeyboardHandles.end())
		rawInputState.selectedKeyboardHandles.push_back((void*)handle);

	for (int i = rawInputState.deselectedKeyboardHandles.size() - 1; i >= 0; --i)
	{
		if (rawInputState.deselectedKeyboardHandles[i] == (void*)handle)
			rawInputState.deselectedKeyboardHandles.erase(rawInputState.deselectedKeyboardHandles.begin() + i);
	}
}

void RawInput::AddWindowToForward(HWND hwnd)
{
	if (auto find = std::find(RawInput::forwardingWindows.begin(), RawInput::forwardingWindows.end(), hwnd) == RawInput::forwardingWindows.end())
	{
		printf("Adding hwnd 0x%X to forwarding list\n", hwnd);
		RawInput::forwardingWindows.push_back(hwnd);
	}
}

void RawInput::SetUsageBitField(std::bitset<9> _usages)
{	
	usages = _usages;
}

std::bitset<9> RawInput::GetUsageBitField()
{
	return usages;
}

bool initializedrawinput = false; //for X to MKB translation
void RawInput::InjectFakeRawInput(RAWINPUT& fakeInput) {

	if (fakeInput.header.dwType == RIM_TYPEMOUSE)
	{ 
		fakeInput.header = RawInput::FakeMouseDevice.header;
	}
	else if (fakeInput.header.dwType == RIM_TYPEKEYBOARD)
	{
		fakeInput.header = RawInput::FakeKbDevice.header;
	}
	else fakeInput.header.wParam = RIM_INPUT; // Sent in the foreground

	static size_t Counter = (Counter + 1) % 1024;
	RawInput::inputBuffer[Counter] = fakeInput;
	
	RawInput::BufferCounter = Counter;
	RawInput::InputQ = true;

	if (HookManager::IsInstalled(GetRawInputDataHookID))
	{
		const LPARAM magicLParam = (Counter) | 0xAB000000;
		for (const auto& hwnd : RawInput::forwardingWindows)
		{
			PostMessageW(hwnd, WM_INPUT, RIM_INPUT, magicLParam);
		}
	}
}

void RawInput::InitialiseRawInput()
{
	if (!initializedrawinput) //initalizeonlyonce
	{ 
		//InitializeCriticalSection(&RawInput::criticalSection);
		RefreshDevices();

		HANDLE hThread = CreateThread(nullptr, 0,
										  (LPTHREAD_START_ROUTINE)RawInputWindowThread, GetModuleHandle(nullptr), 0, 0);
		if (hThread != nullptr)
			CloseHandle(hThread);
		initializedrawinput = true;
	}
		return;
}



void RawInput::UnregisterGameFromRawInput()
{
	printf("Unregistering game from raw input\n");

		std::vector<RAWINPUTDEVICE> devices{};

		for (const auto& usage : usageTypesOfInterest)
		{
			RAWINPUTDEVICE dev;
			dev.usUsagePage = HID_USAGE_PAGE_GENERIC;
			dev.usUsage = usage;
			dev.dwFlags = RIDEV_REMOVE;
			dev.hwndTarget = NULL;
			devices.push_back(dev);

			auto res = RegisterRawInputDevices(&dev, 1, sizeof(RAWINPUTDEVICE));
			printf("Deregister usage 0x%X: Result 0x%X\n", usage, res);
		}
	return;
}

void RawInput::RegisterProtoForRawInput()
{
	int tryCount = 0;

	//TODO: use a mutex or something (this holds up the UI from updating). (Although it isn't really that important)
	do
	{
		if (rawInputHwnd == nullptr)
		{
			printf("Trying to register for raw input, but window hasn't opened yet. Waiting 0.5s\n");
			Sleep(500);
		}
	}
	while (tryCount++ < 20);

	if (rawInputHwnd == nullptr)
	{
		fprintf(stderr, "Raw input window hasn't opened. Giving up registering raw input\n");
		MessageBoxA(NULL, "Raw input window hasn't opened. Giving up registering raw input. report this error if encountered", "Protoinput Fatal Error!", MB_OK);
		return;
	}

	
	std::vector<RAWINPUTDEVICE> devices{};
	
	for (const auto& usage : usageTypesOfInterest)
	{
		RAWINPUTDEVICE dev;

		dev.usUsagePage = HID_USAGE_PAGE_GENERIC;
		dev.usUsage = usage;
		dev.dwFlags = RIDEV_INPUTSINK;
		dev.hwndTarget = rawInputHwnd;

		devices.push_back(dev);
	}
	//check for windows compability fixes//breaking rawinput registration
	if (RegisterRawInputDevices(&devices[0], devices.size(), sizeof(RAWINPUTDEVICE)) == FALSE)
	{
		if (GetModuleHandleA("AcGenral.dll"))
		{
			MessageBoxA(NULL, "protoinput failed to register rawinput. Windows compability dll detected and is propably the cause. try to rename game exe to avoid it", "Protoinput Fatal Error!", MB_OK);
		}
		else MessageBoxA(NULL, "protoinput failed registering rawinput. unknown cause. report this error if encountered", "Protoinput Fatal Error!", MB_OK);
	}
	else
		printf("Successfully register raw input\n");
}

}
