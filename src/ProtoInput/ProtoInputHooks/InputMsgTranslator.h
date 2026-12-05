#pragma once
#include "Hook.h"
#include "InstallHooks.h"

namespace Proto
{

	class InputMsgTranslator
	{
	public:
		static POINT getfactor(POINT pp);
		static LPARAM ProcessedLparam(LPARAM lParam, HWND hwnd, bool clienttoscreen, bool scale);
		static  WPARAM updatePointer(bool pressed, WPARAM button);

		static const WPARAM defaultmove;
		static const WPARAM primary;
		static const WPARAM secondary;
		static const WPARAM third;
		static const WPARAM fourth;
		static const WPARAM fifth;

		//custom messages. let messagefilter PointerMessageTranslator translate. toP is To Pointer
		static const unsigned int WM_MOUSEMOVEtoP;
		static const unsigned int WM_LBUTTONDOWNtoP;
		static const unsigned int WM_LBUTTONUPtoP;
		static const unsigned int WM_LBUTTONDBLCLKtoP;
		static const unsigned int WM_RBUTTONDOWNtoP;
		static const unsigned int WM_RBUTTONUPtoP;
		static const unsigned int WM_RBUTTONDBLCLKtoP;
		static const unsigned int WM_MBUTTONDOWNtoP;
		static const unsigned int WM_MBUTTONUPtoP;
		static const unsigned int WM_MBUTTONDBLCLKtoP;
		static const unsigned int WM_MOUSELASTtoP;
		static const unsigned int WM_MOUSEWHEELtoP;
		static const unsigned int WM_XBUTTONDOWNtoP;
		static const unsigned int WM_XBUTTONUPtoP;
		static const unsigned int WM_XBUTTONDBLCLKtoP;
		static const unsigned int WM_MOUSEHWHEELtoP;

		//checks
		static bool IsFirstTouch();
		//IsEnabled
		static bool ScalingEnabled;
		static bool PointerMessages;

		//Enable
		static void PointerInMouse(bool enable); //convert mouse message to pointer message
		static void Settings(int oldX, int oldY, int newX, int newY); //scale up or down messages //0.0.0.0 = disabling
	};

}
