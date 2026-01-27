#include "stdafx.h"
#include "UserInput.h"
#include "View.h"
#include "v8datamodel/Game.h"
#include "v8datamodel/DataModel.h"
#include "v8datamodel/UserInputService.h"
#include "v8datamodel/Workspace.h"
#include "v8datamodel/GameBasicSettings.h"
#include "util/standardout.h"
#include "util/KeyCode.h"

namespace RBX {

UserInput::UserInput(View* window, const shared_ptr<Game>& game)
    : window(window)
    , game(game)
    , dataModel(game->getDataModel())
    , leftMouseButtonDown(false)
    , middleMouseButtonDown(false)
    , rightMouseButtonDown(false)
    , isMouseInside(false)
    , isMouseCaptured(false)
    , wrapMousePosition(0, 0)
    , previousCursorPosFraction(0, 0)
    , posToWrapTo(0, 0)
    , autoMouseMove(true)
    , externallyForcedKeyDown(0)
{
    RBXASSERT(ServiceProvider::find<UserInputService>(dataModel.get()));
    
    shared_ptr<RunService> runService = 
        shared_from(ServiceProvider::create<RunService>(dataModel.get()));
    
    steppedConnection = runService->earlyRenderSignal.connect(
        boost::bind(&UserInput::processInput, this));
}

UserInput::~UserInput()
{
    steppedConnection.disconnect();
}

// UserInputBase virtual implementations
Vector2 UserInput::getCursorPosition()
{
    return getCursorPositionInternal();
}

bool UserInput::keyDown(KeyCode code) const
{
    if (externallyForcedKeyDown && (code == externallyForcedKeyDown))
        return true;
    
    auto it = keyStates.find(code);
    return (it != keyStates.end() && it->second);
}

void UserInput::setKeyState(KeyCode code, ModCode modCode, char modifiedKey, bool isDown)
{
    externallyForcedKeyDown = isDown ? code : 0;
    keyStates[code] = isDown;
}

void UserInput::centerCursor()
{
    wrapMousePosition = Vector2::zero();
}

TextureProxyBaseRef UserInput::getGameCursor(Adorn* adorn)
{
    if (isMouseCaptured)
        return __super::getGameCursor(adorn);
    else
        return TextureProxyBaseRef();
}

// Event sending
void UserInput::sendEvent(const shared_ptr<InputObject>& event)
{
    if (UserInputService* uis = ServiceProvider::find<UserInputService>(dataModel.get()))
    {
        try
        {
            uis->fireInputEvent(event, NULL);
        }
        catch (const std::runtime_error& e)
        {
            StandardOut::singleton()->printf(MESSAGE_ERROR, "UserInput error: %s", e.what());
        }
        catch (...)
        {
            StandardOut::singleton()->print(MESSAGE_ERROR, 
                "Unknown error in input handling - continuing execution");
        }
    }
}

void UserInput::sendMouseEvent(InputObject::UserInputType mouseEventType,
                               InputObject::UserInputState mouseEventState,
                               const Vector3& position,
                               const Vector3& delta)
{
    shared_ptr<InputObject> mouseEventObject;
    
    if (inputObjectMap.find(mouseEventType) == inputObjectMap.end())
    {
        mouseEventObject = Creatable<Instance>::create<InputObject>(
            mouseEventType, mouseEventState, position, delta, dataModel.get());
        inputObjectMap[mouseEventType] = mouseEventObject;
    }
    else
    {
        mouseEventObject = inputObjectMap[mouseEventType];
        mouseEventObject->setInputState(mouseEventState);
        mouseEventObject->setPosition(position);
        mouseEventObject->setDelta(delta);
    }
    
    sendEvent(mouseEventObject);
}

KeyCode UserInput::sdlKeyToRbxKey(SDL_Keycode sdlKey) const
{
    switch (sdlKey)
    {
        case SDLK_A: return KC_A;
        case SDLK_B: return KC_B;
        case SDLK_C: return KC_C;
        case SDLK_D: return KC_D;
        case SDLK_E: return KC_E;
        case SDLK_F: return KC_F;
        case SDLK_G: return KC_G;
        case SDLK_H: return KC_H;
        case SDLK_I: return KC_I;
        case SDLK_J: return KC_J;
        case SDLK_K: return KC_K;
        case SDLK_L: return KC_L;
        case SDLK_M: return KC_M;
        case SDLK_N: return KC_N;
        case SDLK_O: return KC_O;
        case SDLK_P: return KC_P;
        case SDLK_Q: return KC_Q;
        case SDLK_R: return KC_R;
        case SDLK_S: return KC_S;
        case SDLK_T: return KC_T;
        case SDLK_U: return KC_U;
        case SDLK_V: return KC_V;
        case SDLK_W: return KC_W;
        case SDLK_X: return KC_X;
        case SDLK_Y: return KC_Y;
        case SDLK_Z: return KC_Z;
        
        // Numbers
        case SDLK_0: return KC_0;
        case SDLK_1: return KC_1;
        case SDLK_2: return KC_2;
        case SDLK_3: return KC_3;
        case SDLK_4: return KC_4;
        case SDLK_5: return KC_5;
        case SDLK_6: return KC_6;
        case SDLK_7: return KC_7;
        case SDLK_8: return KC_8;
        case SDLK_9: return KC_9;
        
        case SDLK_UP: return KC_UP;
        case SDLK_DOWN: return KC_DOWN;
        case SDLK_LEFT: return KC_LEFT;
        case SDLK_RIGHT: return KC_RIGHT;
        
        case SDLK_SPACE: return KC_SPACE;
        case SDLK_RETURN: return KC_RETURN;
        case SDLK_ESCAPE: return KC_ESCAPE;
        case SDLK_BACKSPACE: return KC_BACKSPACE;
        case SDLK_TAB: return KC_TAB;
        case SDLK_LSHIFT: return KC_LSHIFT;
        case SDLK_RSHIFT: return KC_RSHIFT;
        case SDLK_LCTRL: return KC_LCTRL;
        case SDLK_RCTRL: return KC_RCTRL;
        case SDLK_LALT: return KC_LALT;
        case SDLK_RALT: return KC_RALT;
        
        // Function keys
        case SDLK_F1: return KC_F1;
        case SDLK_F2: return KC_F2;
        case SDLK_F3: return KC_F3;
        case SDLK_F4: return KC_F4;
        case SDLK_F5: return KC_F5;
        case SDLK_F6: return KC_F6;
        case SDLK_F7: return KC_F7;
        case SDLK_F8: return KC_F8;
        case SDLK_F9: return KC_F9;
        case SDLK_F10: return KC_F10;
        case SDLK_F11: return KC_F11;
        case SDLK_F12: return KC_F12;
        
        default: return KC_UNKNOWN;
    }
}

ModCode UserInput::sdlModToRbxMod(SDL_Keymod sdlMod) const
{
    ModCode mod = static_cast<ModCode>(0);
    
    if (sdlMod & SDL_KMOD_LSHIFT) mod = static_cast<ModCode>(mod | KC_KMOD_LSHIFT);
    if (sdlMod & SDL_KMOD_RSHIFT) mod = static_cast<ModCode>(mod | KC_KMOD_RSHIFT);
    if (sdlMod & SDL_KMOD_LCTRL) mod = static_cast<ModCode>(mod | KC_KMOD_LCTRL);
    if (sdlMod & SDL_KMOD_RCTRL) mod = static_cast<ModCode>(mod | KC_KMOD_RCTRL);
    if (sdlMod & SDL_KMOD_LALT) mod = static_cast<ModCode>(mod | KC_KMOD_LALT);
    if (sdlMod & SDL_KMOD_RALT) mod = static_cast<ModCode>(mod | KC_KMOD_RALT);
    
    return mod;
}
// Event processing
void UserInput::processKeyboardEvent(const SDL_Event& event)
{
    const bool isDown = (event.type == SDL_EVENT_KEY_DOWN);
    const KeyCode rbxKey = sdlKeyToRbxKey(event.key.key);
    const ModCode mod = sdlModToRbxMod(static_cast<SDL_Keymod>(event.key.mod));
    const char modifiedKey = UserInputService::getModifiedKey(rbxKey, mod);
    
    keyStates[rbxKey] = isDown;
    
    if (UserInputService* uis = ServiceProvider::find<UserInputService>(dataModel.get()))
    {
        uis->setKeyState(rbxKey, mod, modifiedKey, isDown);
    }
    
    InputObject::UserInputState state = isDown ? 
        InputObject::INPUT_STATE_BEGIN : InputObject::INPUT_STATE_END;
    
    shared_ptr<InputObject> keyInput = Creatable<Instance>::create<InputObject>(
        InputObject::TYPE_KEYBOARD, state, rbxKey, mod, modifiedKey, dataModel.get());
    
    sendEvent(keyInput);
}

void UserInput::processMouseButtonEvent(const SDL_Event& event)
{
    const bool isDown = (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
    InputObject::UserInputType buttonType;
    
    switch (event.button.button)
    {
        case SDL_BUTTON_LEFT:
            buttonType = InputObject::TYPE_MOUSEBUTTON1;
            leftMouseButtonDown = isDown;
            autoMouseMove = !isDown;
            isMouseCaptured = isDown;
            break;
        case SDL_BUTTON_RIGHT:
            buttonType = InputObject::TYPE_MOUSEBUTTON2;
            rightMouseButtonDown = isDown;
            break;
        case SDL_BUTTON_MIDDLE:
            buttonType = InputObject::TYPE_MOUSEBUTTON3;
            middleMouseButtonDown = isDown;
            break;
        default:
            return;
    }
    
    InputObject::UserInputState state = isDown ? 
        InputObject::INPUT_STATE_BEGIN : InputObject::INPUT_STATE_END;
    
    Vector3 pos(static_cast<float>(event.button.x), 
                static_cast<float>(event.button.y), 0);
    
    sendMouseEvent(buttonType, state, pos, Vector3::zero());
}

void UserInput::processMouseMotionEvent(const SDL_Event& event)
{
    onMouseInside();
    
    if (!isMouseCaptured)
    {
        Vector3 pos(static_cast<float>(event.motion.x), 
                   static_cast<float>(event.motion.y), 0);
        Vector3 delta(static_cast<float>(event.motion.xrel), 
                     static_cast<float>(event.motion.yrel), 0);
        
        sendMouseEvent(InputObject::TYPE_MOUSEMOVEMENT, 
                      InputObject::INPUT_STATE_CHANGE, pos, delta);
    }
    else
    {
        Vector2 delta(static_cast<float>(event.motion.xrel), 
                     static_cast<float>(event.motion.yrel));
        
        previousCursorPosFraction += delta * GameBasicSettings::singleton().getMouseSensitivity();
        Vector2 intDelta(static_cast<int>(previousCursorPosFraction.x),
                        static_cast<int>(previousCursorPosFraction.y));
        previousCursorPosFraction -= intDelta;
        
        Vector2 wrapDelta;
        doWrapMouse(intDelta, wrapDelta);
        
        if (wrapDelta != Vector2::zero())
        {
            Vector3 pos3(getCursorPositionInternal(), 0);
            Vector3 delta3(wrapDelta.x, wrapDelta.y, 0);
            
            sendMouseEvent(InputObject::TYPE_MOUSEDELTA, 
                          InputObject::INPUT_STATE_CHANGE, pos3, delta3);
            sendMouseEvent(InputObject::TYPE_MOUSEMOVEMENT, 
                          InputObject::INPUT_STATE_CHANGE, pos3, delta3);
        }
    }
}

void UserInput::processMouseWheelEvent(const SDL_Event& event)
{
    float mouseX, mouseY;
    SDL_GetMouseState(&mouseX, &mouseY);
    
    Vector3 pos(mouseX, mouseY, event.wheel.y);
    
    sendMouseEvent(InputObject::TYPE_MOUSEWHEEL, 
                  InputObject::INPUT_STATE_CHANGE, pos, Vector3::zero());
}

void UserInput::processFocusEvent(const SDL_Event& event)
{
    if (event.window.type == SDL_EVENT_WINDOW_FOCUS_GAINED)
    {
        shared_ptr<InputObject> focusEvent = Creatable<Instance>::create<InputObject>(
            InputObject::TYPE_FOCUS, InputObject::INPUT_STATE_BEGIN, dataModel.get());
        sendEvent(focusEvent);
    }
    else if (event.window.type == SDL_EVENT_WINDOW_FOCUS_LOST)
    {
        shared_ptr<InputObject> focusEvent = Creatable<Instance>::create<InputObject>(
            InputObject::TYPE_FOCUS, InputObject::INPUT_STATE_END, dataModel.get());
        sendEvent(focusEvent);
    }
}

void UserInput::processEvent(const SDL_Event& event)
{
    try
    {
        switch (event.type)
        {
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
                processKeyboardEvent(event);
                break;
                
            case SDL_EVENT_MOUSE_MOTION:
                processMouseMotionEvent(event);
                break;
                
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                processMouseButtonEvent(event);
                break;
                
            case SDL_EVENT_MOUSE_WHEEL:
                processMouseWheelEvent(event);
                break;
                
            case SDL_EVENT_WINDOW_FOCUS_GAINED:
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                processFocusEvent(event);
                break;
                
            case SDL_EVENT_WINDOW_MOUSE_ENTER:
                onMouseInside();
                break;
                
            case SDL_EVENT_WINDOW_MOUSE_LEAVE:
                onMouseLeave();
                break;
        }
    }
    catch (const std::exception& e)
    {
        StandardOut::singleton()->printf(MESSAGE_ERROR, 
            "Error processing input event: %s", e.what());
    }
}

void UserInput::processInput()
{
    // This is called from the render loop via the stepped connection
    // SDL event polling is done in the main loop, not here
}

// Mouse wrapping and positioning
void UserInput::doWrapMouse(const Vector2& delta, Vector2& wrapMouseDelta)
{
    UserInputService* uis = ServiceProvider::find<UserInputService>(dataModel.get());
    if (!uis) return;
    
    switch (uis->getMouseWrapMode())
    {
        case UserInputService::WRAP_NONE:
        case UserInputService::WRAP_NONEANDCENTER:
            wrapMouseDelta = delta;
            wrapMousePosition += delta;
            break;
            
        case UserInputService::WRAP_CENTER:
            wrapMouseDelta = delta;
            wrapMousePosition += delta;
            // Reset to center
            wrapMousePosition = Vector2::zero();
            break;
            
        case UserInputService::WRAP_AUTO:
        case UserInputService::WRAP_HYBRID:
            // Implement border locking or fullscreen wrapping
            wrapMouseDelta = delta;
            wrapMousePosition += delta;
            
            Vector2int16 winSize = getWindowSize();
            Vector2 halfSize(winSize.x / 2.0f, winSize.y / 2.0f);
            
            // Clamp to window bounds
            if (wrapMousePosition.x < -halfSize.x) wrapMousePosition.x = -halfSize.x;
            if (wrapMousePosition.x > halfSize.x) wrapMousePosition.x = halfSize.x;
            if (wrapMousePosition.y < -halfSize.y) wrapMousePosition.y = -halfSize.y;
            if (wrapMousePosition.y > halfSize.y) wrapMousePosition.y = halfSize.y;
            break;
    }
}

void UserInput::postProcessUserInput(bool cursorMoved, bool leftMouseUp,
                                     const Vector2& wrapMouseDelta,
                                     const Vector2& mouseDelta)
{
    UserInputService* uis = ServiceProvider::find<UserInputService>(dataModel.get());
    if (!uis) return;
    
    if (uis->getMouseWrapMode() == UserInputService::WRAP_HYBRID && 
        !dataModel->getMouseOverGui())
    {
        // Handle hybrid wrap mode
    }
    
    if (wrapMouseDelta != Vector2::zero())
    {
        if (Workspace* workspace = dataModel->getWorkspace())
        {
            if (Camera* camera = workspace->getCamera())
            {
                if (camera->getCameraType() != Camera::CUSTOM_CAMERA)
                {
                    workspace->onWrapMouse(wrapMouseDelta);
                }
            }
        }
    }
}

bool UserInput::movementKeysDown() const
{
    return keyDown(KC_W) || keyDown(KC_S) || keyDown(KC_A) || keyDown(KC_D) ||
           keyDown(KC_UP) || keyDown(KC_DOWN) || keyDown(KC_LEFT) || keyDown(KC_RIGHT);
}

Vector2 UserInput::getGameCursorPositionInternal() const
{
    Vector2int16 winSize = getWindowSize();
    Vector2 center(winSize.x / 2.0f, winSize.y / 2.0f);
    return center + wrapMousePosition;
}

Vector2 UserInput::getWindowsCursorPositionInternal() const
{
    float x, y;
    SDL_GetMouseState(&x, &y);
    return Vector2(x, y);
}

Vector2 UserInput::getCursorPositionInternal() const
{
    return isMouseCaptured ? getGameCursorPositionInternal() : 
                             getWindowsCursorPositionInternal();
}

Vector2int16 UserInput::getWindowSize() const
{
    int width = window->getWidth();
    int height = window->getHeight();
    return Vector2int16(static_cast<G3D::int16>(width), static_cast<G3D::int16>(height));
}

bool UserInput::isFullScreenMode() const
{
    return window->IsFullscreen();
}

void UserInput::onMouseInside()
{
    if (isMouseInside)
        return;
    
    isMouseInside = true;
}

void UserInput::onMouseLeave()
{
    if (!isMouseInside)
        return;
    
    isMouseInside = false;
    
    if (!isMouseCaptured)
    {
        // Mouse left the window
    }
}

} // namespace RBX