//
//  KeyCode.cpp
//  App
//
//  Created by Ben Tkacheff on 11/19/13.
//
//
#include "stdafx.h"

#include "util/KeyCode.h"
#include "reflection/EnumConverter.h"

namespace RBX {

namespace Reflection {
    
    template<>
    EnumDesc<KeyCode>::EnumDesc() : EnumDescriptor("KeyCode")
    {
        addPair(KC_UNKNOWN, "Unknown");
        addPair(KC_BACKSPACE, "Backspace");
        addPair(KC_TAB, "Tab");
        addPair(KC_CLEAR, "Clear");
        addPair(KC_RETURN, "Return");
        addPair(KC_PAUSE, "Pause");
        addPair(KC_ESCAPE, "Escape");
        addPair(KC_SPACE, "Space");
        addPair(KC_QUOTEDBL, "QuotedDouble");
        addPair(KC_HASH, "Hash");
        addPair(KC_DOLLAR, "Dollar");
        addPair(KC_PERCENT, "Percent");
        addPair(KC_AMPERSAND, "Ampersand");
        addPair(KC_QUOTE, "Quote");
        addPair(KC_LEFTPAREN, "LeftParenthesis");
        addPair(KC_RIGHTPAREN, "RightParenthesis");
        addPair(KC_ASTERISK, "Asterisk");
        addPair(KC_PLUS, "Plus");
        addPair(KC_COMMA, "Comma");
        addPair(KC_MINUS, "Minus");
        addPair(KC_PERIOD, "Period");
        addPair(KC_SLASH, "Slash");
        
        addPair(KC_0, "Zero");
        addPair(KC_1, "One");
        addPair(KC_2, "Two");
        addPair(KC_3, "Three");
        addPair(KC_4, "Four");
        addPair(KC_5, "Five");
        addPair(KC_6, "Six");
        addPair(KC_7, "Seven");
        addPair(KC_8, "Eight");
        addPair(KC_9, "Nine");
        
        addPair(KC_COLON, "Colon");
        addPair(KC_SEMICOLON, "Semicolon");
        addPair(KC_LESS, "LessThan");
        addPair(KC_EQUALS, "Equals");
        addPair(KC_GREATER, "GreaterThan");
        addPair(KC_QUESTION, "Question");
        addPair(KC_AT, "At");
        addPair(KC_LEFTBRACKET, "LeftBracket");
        addPair(KC_BACKSLASH, "BackSlash");
        addPair(KC_RIGHTBRACKET, "RightBracket");
        addPair(KC_CARET, "Caret");
        addPair(KC_UNDERSCORE, "Underscore");
        addPair(KC_BACKQUOTE, "Backquote");
        
        addPair(KC_A, "A");
        addPair(KC_B, "B");
        addPair(KC_C, "C");
        addPair(KC_D, "D");
        addPair(KC_E, "E");
        addPair(KC_F, "F");
        addPair(KC_G, "G");
        addPair(KC_H, "H");
        addPair(KC_I, "I");
        addPair(KC_J, "J");
        addPair(KC_K, "K");
        addPair(KC_L, "L");
        addPair(KC_M, "M");
        addPair(KC_N, "N");
        addPair(KC_O, "O");
        addPair(KC_P, "P");
        addPair(KC_Q, "Q");
        addPair(KC_R, "R");
        addPair(KC_S, "S");
        addPair(KC_T, "T");
        addPair(KC_U, "U");
        addPair(KC_V, "V");
        addPair(KC_W, "W");
        addPair(KC_X, "X");
        addPair(KC_Y, "Y");
        addPair(KC_Z, "Z");
        
        addPair(KC_LEFTCURLY, "LeftCurly");
        addPair(KC_PIPE, "Pipe");
        addPair(KC_RIGHTCURLY, "RightCurly");
        addPair(KC_TILDE, "Tilde");
        addPair(KC_DELETE, "Delete");
        
        addPair(KC_KP0, "KeypadZero");
        addPair(KC_KP1, "KeypadOne");
        addPair(KC_KP2, "KeypadTwo");
        addPair(KC_KP3, "KeypadThree");
        addPair(KC_KP4, "KeypadFour");
        addPair(KC_KP5, "KeypadFive");
        addPair(KC_KP6, "KeypadSix");
        addPair(KC_KP7, "KeypadSeven");
        addPair(KC_KP8, "KeypadEight");
        addPair(KC_KP9, "KeypadNine");
        addPair(KC_KP_PERIOD, "KeypadPeriod");
        addPair(KC_KP_DIVIDE, "KeypadDivide");
        addPair(KC_KP_MULTIPLY, "KeypadMultiply");
        addPair(KC_KP_MINUS, "KeypadMinus");
        addPair(KC_KP_PLUS, "KeypadPlus");
        addPair(KC_KP_ENTER, "KeypadEnter");
        addPair(KC_KP_EQUALS, "KeypadEquals");
        
        addPair(KC_UP, "Up");
        addPair(KC_DOWN, "Down");
        addPair(KC_RIGHT, "Right");
        addPair(KC_LEFT, "Left");
        addPair(KC_INSERT, "Insert");
        addPair(KC_HOME, "Home");
        addPair(KC_END, "End");
        addPair(KC_PAGEUP, "PageUp");
        addPair(KC_PAGEDOWN, "PageDown");
        
        addPair(KC_LSHIFT, "LeftShift");
        addPair(KC_RSHIFT, "RightShift");
        addPair(KC_LMETA, "LeftMeta");
        addPair(KC_RMETA, "RightMeta");
        addPair(KC_LALT, "LeftAlt");
        addPair(KC_RALT, "RightAlt");
        addPair(KC_LCTRL, "LeftControl");
        addPair(KC_RCTRL, "RightControl");
        addPair(KC_CAPSLOCK, "CapsLock");
        addPair(KC_NUMLOCK, "NumLock");
        addPair(KC_SCROLLOCK, "ScrollLock");

		addPair(KC_LSUPER, "LeftSuper");
		addPair(KC_RSUPER, "RightSuper");
		addPair(KC_MODE, "Mode");
		addPair(KC_COMPOSE, "Compose");

		addPair(KC_HELP, "Help");
		addPair(KC_PRINT, "Print");
		addPair(KC_SYSREQ, "SysReq");
		addPair(KC_BREAK, "Break");
		addPair(KC_MENU, "Menu");
		addPair(KC_POWER, "Power");
		addPair(KC_EURO, "Euro");
		addPair(KC_UNDO, "Undo");

		addPair(KC_F1, "F1");
		addPair(KC_F2, "F2");
		addPair(KC_F3, "F3");
		addPair(KC_F4, "F4");
		addPair(KC_F5, "F5");
		addPair(KC_F6, "F6");
		addPair(KC_F7, "F7");
		addPair(KC_F8, "F8");
		addPair(KC_F9, "F9");
		addPair(KC_F10, "F10");
		addPair(KC_F11, "F11");
		addPair(KC_F12, "F12");
		addPair(KC_F13, "F13");
		addPair(KC_F14, "F14");
		addPair(KC_F15, "F15");

		const std::string worldString("World");
		for (int i = KC_WORLD_0; i <= KC_WORLD_95; ++i)
		{
			int num = i - KC_WORLD_0;

			std::stringstream ss;
			ss << worldString;
			ss << num;

			addPair((RBX::KeyCode)i, ss.str().c_str());
		}

		addPair(KC_GAMEPAD_BUTTONX, "ButtonX");
		addPair(KC_GAMEPAD_BUTTONY, "ButtonY");
		addPair(KC_GAMEPAD_BUTTONA, "ButtonA");
		addPair(KC_GAMEPAD_BUTTONB, "ButtonB");
		addPair(KC_GAMEPAD_BUTTONR1, "ButtonR1");
		addPair(KC_GAMEPAD_BUTTONL1, "ButtonL1");
		addPair(KC_GAMEPAD_BUTTONR2, "ButtonR2");
		addPair(KC_GAMEPAD_BUTTONL2, "ButtonL2");
		addPair(KC_GAMEPAD_BUTTONR3, "ButtonR3");
        addPair(KC_GAMEPAD_BUTTONL3, "ButtonL3");
		addPair(KC_GAMEPAD_BUTTONSTART, "ButtonStart");
		addPair(KC_GAMEPAD_BUTTONSELECT, "ButtonSelect");
		addPair(KC_GAMEPAD_DPADLEFT, "DPadLeft");
		addPair(KC_GAMEPAD_DPADRIGHT, "DPadRight");
		addPair(KC_GAMEPAD_DPADUP, "DPadUp");
		addPair(KC_GAMEPAD_DPADDOWN, "DPadDown");
		addPair(KC_GAMEPAD_THUMBSTICK1, "Thumbstick1");
		addPair(KC_GAMEPAD_THUMBSTICK2, "Thumbstick2");
    }
    
    template<>
    KeyCode& Variant::convert<RBX::KeyCode>(void)
    {
        return genericConvert<RBX::KeyCode>();
    }
    
} // namespace Reflection

template<>
bool StringConverter<RBX::KeyCode>::convertToValue(const std::string& text, RBX::KeyCode& value)
{
    return Reflection::EnumDesc<RBX::KeyCode>::singleton().convertToValue(text.c_str(),value);
}

} // namespace RBX