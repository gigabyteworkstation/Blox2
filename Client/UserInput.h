#pragma once

#include "boost/shared_ptr.hpp"
#include "v8datamodel/DataModel.h"
#include "util/UserInputBase.h"
#include "rbx/signal.h"
#include <SDL3/SDL.h>
#include <boost/unordered_map.hpp>

namespace RBX {

class View;
class InputObject;
class Game;

class UserInput : public UserInputBase {
private:
    View* window;
    boost::shared_ptr<Game> game;
    boost::shared_ptr<DataModel> dataModel;
    
    // Mouse state
    bool leftMouseButtonDown;
    bool middleMouseButtonDown;
    bool rightMouseButtonDown;
    bool isMouseInside;
    bool isMouseCaptured;
    Vector2 wrapMousePosition;
    Vector2 previousCursorPosFraction;
    Vector2 posToWrapTo;
    bool autoMouseMove;
    
    // Keyboard state
    boost::unordered_map<KeyCode, bool> keyStates;
    int externallyForcedKeyDown;
    
    // Input object cache
    boost::unordered_map<InputObject::UserInputType, shared_ptr<InputObject>> inputObjectMap;
    
    // Event processing
    rbx::signals::scoped_connection steppedConnection;
    
    // Helper methods
    void sendEvent(const shared_ptr<InputObject>& event);
    void sendMouseEvent(InputObject::UserInputType mouseEventType,
                       InputObject::UserInputState mouseEventState,
                       const Vector3& position,
                       const Vector3& delta);
    
    void processMouseButtonEvent(const SDL_Event& event);
    void processMouseMotionEvent(const SDL_Event& event);
    void processMouseWheelEvent(const SDL_Event& event);
    void processKeyboardEvent(const SDL_Event& event);
    void processFocusEvent(const SDL_Event& event);
    
    void doWrapMouse(const Vector2& delta, Vector2& wrapMouseDelta);
    void postProcessUserInput(bool cursorMoved, bool leftMouseUp, 
                             const Vector2& wrapMouseDelta, 
                             const Vector2& mouseDelta);
    
    bool movementKeysDown() const;
    Vector2 getGameCursorPositionInternal() const;
    Vector2 getWindowsCursorPositionInternal() const;
    Vector2 getCursorPositionInternal() const;
    Vector2int16 getWindowSize() const;
    bool isFullScreenMode() const;
    
    KeyCode sdlKeyToRbxKey(SDL_Keycode sdlKey) const;
    ModCode sdlModToRbxMod(SDL_Keymod sdlMod) const;

public:
    UserInput(View* window, const shared_ptr<Game>& game);
    virtual ~UserInput();
    
    // UserInputBase virtual implementations
    virtual Vector2 getCursorPosition() override;
    virtual bool keyDown(KeyCode code) const override;
    virtual void setKeyState(KeyCode code, ModCode modCode, char modifiedKey, bool isDown) override;
    virtual void centerCursor() override;
    virtual TextureProxyBaseRef getGameCursor(Adorn* adorn) override;
    
    // Event processing
    void processEvent(const SDL_Event& event);
    void processInput();
    
    // Mouse state queries
    bool isLeftMouseButtonDown() const { return leftMouseButtonDown; }
    bool isMiddleMouseButtonDown() const { return middleMouseButtonDown; }
    bool isRightMouseButtonDown() const { return rightMouseButtonDown; }
    bool getIsMouseInside() const { return isMouseInside; }
    
    // Focus handling
    void onMouseInside();
    void onMouseLeave();
};

} // namespace RBX