#pragma once
#include "MessageFilterBase.h"
#include "protoloader.h"
#include "FakeMouseKeyboard.h"
#include "InputMsgTranslator.h"
#include "windowsx.h"
#include <WinUser.h>
namespace Proto
{

	class PointerMessageTranslator : public Proto::MessageFilterBase<ProtoMessageFilterIDs::PointerMessageTranslatorID, 0x6000, 0x600F>
	{
	public:
		static bool Filter(unsigned int* message, unsigned int* lparam, unsigned int* wparam, intptr_t hwnd)
		{

			if (*message == InputMsgTranslator::WM_MOUSEMOVEtoP)
			{ 
				*lparam = InputMsgTranslator::ProcessedLparam(*lparam, (HWND)hwnd, true, InputMsgTranslator::ScalingEnabled);
				*wparam = InputMsgTranslator::updatePointer(false, 0);
				*message = WM_POINTERUPDATE;
				return true;
			}

			if (*message == InputMsgTranslator::WM_LBUTTONDOWNtoP)
			{
				//MessageBoxA(NULL, "WM_LBUTTONDOWNtoP", "PointerMessageTranslator", MB_OK);
				*wparam = InputMsgTranslator::updatePointer(true, InputMsgTranslator::primary);
				if (*wparam == 0x20160001) //first button down
				{
					*message = WM_POINTERDOWN;
				}
				
				else
				{
					*message = WM_POINTERUPDATE;
				}
			}
			if (*message == InputMsgTranslator::WM_LBUTTONUPtoP)
			{
				*wparam = InputMsgTranslator::updatePointer(false, InputMsgTranslator::primary);
				if (*wparam == 0x00020001) //last button up
					*message = WM_POINTERUP;
				else *message = WM_POINTERUPDATE;
			}

			if (*message == InputMsgTranslator::WM_RBUTTONDOWNtoP)
			{
				*wparam = InputMsgTranslator::updatePointer(true, InputMsgTranslator::secondary);

				if (*wparam == 0x20260001) //first button down
					*message = WM_POINTERDOWN;
				else *message = WM_POINTERUPDATE;
			}
			if (*message == InputMsgTranslator::WM_RBUTTONUPtoP)
			{
				*wparam = InputMsgTranslator::updatePointer(false, InputMsgTranslator::secondary);

				if (*wparam == 0x00020001) //last button up
					*message = WM_POINTERUP;
				else *message = WM_POINTERUPDATE;
			}

			if (*message == InputMsgTranslator::WM_MBUTTONDOWNtoP)
			{
				*wparam = InputMsgTranslator::updatePointer(true, InputMsgTranslator::third);

				if (*wparam == 0x20460001) //first button down
					*message = WM_POINTERDOWN;
				else *message = WM_POINTERUPDATE;
			}

			if (*message == InputMsgTranslator::WM_MBUTTONUPtoP)
			{
				*wparam = InputMsgTranslator::updatePointer(false, InputMsgTranslator::third);

				if (*wparam == 0x00020001) //last button up
					*message = WM_POINTERUP;
				else *message = WM_POINTERUPDATE;
			}

			if (*message == InputMsgTranslator::WM_XBUTTONDOWNtoP)
			{
				int fwButton = GET_XBUTTON_WPARAM(*wparam);
				if (fwButton == XBUTTON1)
				{
					*wparam = InputMsgTranslator::updatePointer(true, InputMsgTranslator::fourth);
					if (*wparam == 0x20860001) //first button down
						*message = WM_POINTERDOWN;
					else *message = WM_POINTERUPDATE;
				}
				if (fwButton == XBUTTON2)
				{
					*wparam = InputMsgTranslator::updatePointer(true, InputMsgTranslator::fifth);
					if (*wparam == 0x21060001) //first button down
						*message = WM_POINTERDOWN;
					else *message = WM_POINTERUPDATE;
				}
			}

			if (*message == InputMsgTranslator::WM_XBUTTONUPtoP)
			{
				int fwButton = GET_XBUTTON_WPARAM(*wparam);
				if (fwButton == XBUTTON1)
				{
					*wparam = InputMsgTranslator::updatePointer(false, InputMsgTranslator::fourth);
				}
				if (fwButton == XBUTTON2)
				{
					*wparam = InputMsgTranslator::updatePointer(false, InputMsgTranslator::fifth);
				}
				if (*wparam == 0x00020001) //last button up
					*message = WM_POINTERUP;
				else *message = WM_POINTERUPDATE;
			}

			if (*message == InputMsgTranslator::WM_MOUSEWHEELtoP)
			{
				*message = WM_POINTERWHEEL;
				int zDelta = GET_WHEEL_DELTA_WPARAM(*wparam);

				if (zDelta == -120)
					*wparam = 0xFF880001;
				else *wparam = 0x00780001;
			}

			return true;
		}

		static const char* Name() { return "PointerMessages"; }
		static const char* Description()
		{
			return
				"Pointermessages. ";
		}
	};

}