#include "InputMsgTranslator.h"
#include "windowsx.h"


namespace Proto
{
    int scalewidth = 0;
    int scaleheight = 0;
    int origwidth = 0;
    int origheight = 0;

    const unsigned int InputMsgTranslator::WM_MOUSEMOVEtoP = 0x6000;

    const unsigned int InputMsgTranslator::WM_LBUTTONDOWNtoP = 0x6001;
    const unsigned int InputMsgTranslator::WM_LBUTTONUPtoP = 0x6002;
    const unsigned int InputMsgTranslator::WM_LBUTTONDBLCLKtoP = 0x6003;
    const unsigned int InputMsgTranslator::WM_RBUTTONDOWNtoP = 0x6004;
    const unsigned int InputMsgTranslator::WM_RBUTTONUPtoP = 0x6005;
    const unsigned int InputMsgTranslator::WM_RBUTTONDBLCLKtoP = 0x6006;
    const unsigned int InputMsgTranslator::WM_MBUTTONDOWNtoP = 0x6007;
        
    const unsigned int InputMsgTranslator::WM_MBUTTONUPtoP = 0x6008;
    const unsigned int InputMsgTranslator::WM_MBUTTONDBLCLKtoP = 0x6009;
    const unsigned int InputMsgTranslator::WM_MOUSELASTtoP = 0x600A;
    const unsigned int InputMsgTranslator::WM_MOUSEWHEELtoP = 0x600B;
    const unsigned int InputMsgTranslator::WM_XBUTTONDOWNtoP = 0x600C;
    const unsigned int InputMsgTranslator::WM_XBUTTONUPtoP = 0x600D;
    const unsigned int InputMsgTranslator::WM_XBUTTONDBLCLKtoP = 0x600E;
    const unsigned int InputMsgTranslator::WM_MOUSEHWHEELtoP = 0x600F;

    const WPARAM InputMsgTranslator::defaultmove = 0x00060001;
    const WPARAM InputMsgTranslator::primary = 0x00100000;
    const WPARAM InputMsgTranslator::secondary = 0x00200000;
    const WPARAM InputMsgTranslator::third = 0x00400000;
    const WPARAM InputMsgTranslator::fourth = 0x00800000;
    const WPARAM InputMsgTranslator::fifth = 0x01000000;

    bool leftdown, rightdown, tredown, firdown, femdown = false;

    bool InputMsgTranslator::ScalingEnabled = false;
    bool InputMsgTranslator::PointerMessages = false;

    bool InputMsgTranslator::IsFirstTouch(){
		return !leftdown && !rightdown && !tredown && !firdown && !femdown;
    }
    WPARAM InputMsgTranslator::updatePointer(bool pressed, WPARAM button)
    {
        if (button == 0) //mousemove
        {
            if (!rightdown && !leftdown && !tredown && !firdown && !femdown)
            {
                return 0x20020001;
			}
        }

        if (button == primary)
        {
            if (pressed) leftdown = true; 
            else  leftdown = false;

			if (!rightdown && !tredown && !firdown && !femdown)
			{
				if (pressed)
				{
					return 0x20160001;
				}
				else return 0x00020001;
			}
        }

        else if (button == secondary)
        {
            if (pressed) rightdown = true;
            else rightdown = false;

            if (!leftdown && !tredown && !firdown && !femdown)
            {
                if (pressed)
                {
                    return 0x20260001;
                }
                else return 0x00020001;
            }
        }

        else if (button == third)
        {
            if (pressed) tredown = true;  
            else tredown = false;

            if (!leftdown && !rightdown && !firdown && !femdown)
            {
                if (pressed)
                {
                    return 0x20460001;
                }
                else return 0x00020001;
            }
        }

        else if (button == fourth)
        {
            if (pressed) firdown = true;
            else firdown = false;

            if (!leftdown && !rightdown && !tredown && !femdown)
            {
                if (pressed)
                {
                    return 0x20860001;
                }
                else return 0x00020001;
            }

        }

        else if (button == fifth)
        {
            if (pressed) femdown = true;
            else femdown = false;

            if (!leftdown && !rightdown && !tredown && !firdown)
            {
                if (pressed)
                {
                    return 0x21060001;
                }
                else return 0x00020001;
            }

        }

        WPARAM returned = 0;
        if (leftdown) returned += primary;
        if (rightdown) returned += secondary;
        if (tredown) returned += third;
        if (firdown) returned += fourth;
        if (femdown) returned += fifth;
        return returned += defaultmove;
    }

    POINT InputMsgTranslator::getfactor(POINT pp)
    {
        if (pp.x != 0 && pp.y != 0 && InputMsgTranslator::ScalingEnabled)
        { 
            float scalex = float(origwidth) / float(scalewidth);
            float scaley = float(origheight) / float(scaleheight);
            pp.x = static_cast<int>(std::lround(pp.x * scalex));
            pp.y = static_cast<int>(std::lround(pp.y * scaley));
        }
		return pp;
    }

    LPARAM InputMsgTranslator::ProcessedLparam(LPARAM lParam, HWND hwnd, bool clienttoscreen, bool scale)
    {
        POINT clientPos = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
        if (scale)
            clientPos = InputMsgTranslator::getfactor(clientPos);
        if (clienttoscreen)
            ClientToScreen(hwnd, &clientPos);
        return MAKELPARAM(clientPos.x, clientPos.y);
    }



    void InputMsgTranslator::Settings(int oldX, int oldY, int newX, int newY)
    {
		scalewidth = newX;
	    scaleheight = newY;
        origwidth = oldX;
        origheight = oldY;

        //validating settings
        if (scalewidth > 5 && scaleheight > 5 && origwidth > 5 && origheight > 5)
        { 
            InputMsgTranslator::ScalingEnabled = true;
        } 
        else InputMsgTranslator::ScalingEnabled = false;
    }

    void InputMsgTranslator::PointerInMouse(bool enable) //convert mouse message to pointer message
    {
        if (enable)
            InputMsgTranslator::PointerMessages = true;
        else  InputMsgTranslator::PointerMessages = false;
    }

}  
