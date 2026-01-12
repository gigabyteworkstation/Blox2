#include "stdafx.h"
#include "UserInput.h"
#include "v8datamodel/UserInputService.h"
#include "View.h"
#include "util/KeyCode.h"
#include "util/standardout.h"

void* input_thing(void* data)
{
    return nullptr;
}

namespace RBX
{
    UserInput::UserInput(View* window, const shared_ptr<DataModel>& dataModel)
        : window(window),
          dataModel(dataModel),
          leftMouseButtonDown(false),
          middleMouseButtonDown(false),
          rightMouseButtonDown(false)
    {

        RBXASSERT(ServiceProvider::find<UserInputService>(dataModel.get()));
    }

    UserInput::~UserInput()
    {
    }

    void UserInput::sendEvent(const shared_ptr<InputObject>& event) const
    {
        if (UserInputService* uis = ServiceProvider::find<UserInputService>(dataModel.get()))
        {
            try
            {
                uis->dangerousFireInputEvent(event, nullptr);
            }
            catch (const std::runtime_error& e)
            {
                RBX::StandardOut::singleton()->printf(MESSAGE_ERROR, "UserInput error: %s", e.what());

                const std::string errorMsg = e.what();
                if (errorMsg.find("is not a valid Service name") != std::string::npos)
                {
                    RBX::StandardOut::singleton()->print(MESSAGE_ERROR,
                                                         "Service access error in input handling - continuing execution");
                }
            }
            catch (const RBX::base_exception& e)
            {
                RBX::StandardOut::singleton()->printf(MESSAGE_ERROR, "Unexpected error in input handling: %s",
                                                      e.what());
            }
            catch (...)
            {
                RBX::StandardOut::singleton()->print(MESSAGE_ERROR,
                                                     "Unknown error in input handling - continuing execution");
            }
        }
    }

    bool UserInput::safeProcessEvent(const SDL_Event& event) const
    {
        try
        {
            processEvent(event);
            return true;
        }
        catch (const std::runtime_error& e)
        {
            RBX::StandardOut::singleton()->printf(MESSAGE_ERROR, "Runtime error in processEvent: %s", e.what());
            return false;
        }
        catch (const RBX::base_exception& e)
        {
            RBX::StandardOut::singleton()->printf(MESSAGE_ERROR, "Exception in processEvent: %s", e.what());
            return false;
        }
        catch (...)
        {
            RBX::StandardOut::singleton()->print(MESSAGE_ERROR, "Unknown exception in processEvent");
            return false;
        }
    }

    void UserInput::processEvent(const SDL_Event& event) const
    {
        shared_ptr<InputObject> inputObject;
        InputObject::UserInputState state = InputObject::INPUT_STATE_NONE;

        switch (event.type)
        {
        case SDL_EVENT_KEY_DOWN:
        case SDL_EVENT_KEY_UP:
            {
                try
                {
                    state = (event.type == SDL_EVENT_KEY_DOWN) ? InputObject::INPUT_STATE_BEGIN : InputObject::INPUT_STATE_END;
                    SDL_Keycode sdlKey = event.key.key;

                    const auto rbxKey = static_cast<KeyCode>(sdlKey);
                    const auto mod = static_cast<ModCode>(event.key.mod);
                    const char modifiedKey = UserInputService::getModifiedKey(rbxKey, mod);

                    inputObject = Creatable<Instance>::create<InputObject>(
                        InputObject::TYPE_KEYBOARD, state, rbxKey, mod, modifiedKey, dataModel.get());

                    if (UserInputService* uis = ServiceProvider::find<UserInputService>(dataModel.get()))
                    {
                        uis->setKeyState(rbxKey, mod, modifiedKey, (state == InputObject::INPUT_STATE_BEGIN));
                    }
                }
                catch (const RBX::base_exception& e)
                {
                    RBX::StandardOut::singleton()->printf(MESSAGE_SENSITIVE, "Error processing keyboard event: %s",
                                                          e.what());
                    return; 
                }
                break;
            }

        case SDL_EVENT_MOUSE_MOTION:
            {
                try
                {
                    state = InputObject::INPUT_STATE_CHANGE;
                    const Vector3 pos(event.motion.x, event.motion.y, 0);
                    const Vector3 delta(event.motion.xrel, event.motion.yrel, 0);
                    inputObject = Creatable<Instance>::create<InputObject>(
                        InputObject::TYPE_MOUSEMOVEMENT, state, pos, delta, dataModel.get());
                }
                catch (const RBX::base_exception e)
                {
                    RBX::StandardOut::singleton()->printf(MESSAGE_SENSITIVE, "Error processing mouse motion event: %s",
                                                          e.what());
                    return;
                }
                break;
            }

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
        case SDL_EVENT_MOUSE_BUTTON_UP:
            {
                try
                {
                    state = (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
                                ? InputObject::INPUT_STATE_BEGIN
                                : InputObject::INPUT_STATE_END;
                    InputObject::UserInputType buttonType = InputObject::TYPE_NONE;

                    switch (event.button.button)
                    {
                    case SDL_BUTTON_LEFT: buttonType = InputObject::TYPE_MOUSEBUTTON1;
                        break;
                    case SDL_BUTTON_RIGHT: buttonType = InputObject::TYPE_MOUSEBUTTON2;
                        break;
                    case SDL_BUTTON_MIDDLE: buttonType = InputObject::TYPE_MOUSEBUTTON3;
                        break;
                    default: buttonType = InputObject::TYPE_MOUSEBUTTON1;
                        break;
                    }


                    const Vector3 pos(event.button.x, event.button.y, 0);
                    inputObject = Creatable<Instance>::create<InputObject>(
                        buttonType, state, pos, Vector3::zero(), dataModel.get());
                }
                catch (const RBX::base_exception& e)
                {
                    RBX::StandardOut::singleton()->printf(MESSAGE_SENSITIVE, "Error processing mouse button event: %s",
                                                          e.what());
                    return;
                }
                break;
            }

        case SDL_EVENT_MOUSE_WHEEL:
            {
                try
                {
                    state = InputObject::INPUT_STATE_CHANGE;
                    float mouseX, mouseY;
                    SDL_GetMouseState(&mouseX, &mouseY);
                    const Vector3 pos(mouseX, mouseY, event.wheel.y);
                    inputObject = Creatable<Instance>::create<InputObject>(
                        InputObject::TYPE_MOUSEWHEEL, state, pos, Vector3::zero(), dataModel.get());
                }
                catch (const RBX::base_exception& e)
                {
                    RBX::StandardOut::singleton()->printf(MESSAGE_SENSITIVE, "Error processing mouse wheel event: %s",
                                                          e.what());
                    return;
                }
                break;
            }

        default:
            break;
        }

        if (inputObject)
        {
            sendEvent(inputObject);
        }
    }

    class ErrorCircuitBreaker
    {
    private:
        int errorCount;
        int maxErrors;
        boost::chrono::steady_clock::time_point lastErrorTime;
        boost::chrono::seconds resetTime;
        bool isOpen;

    public:
        ErrorCircuitBreaker(int maxErrors = 10, boost::chrono::seconds resetTime = boost::chrono::seconds(60))
            : errorCount(0), maxErrors(maxErrors), resetTime(resetTime), isOpen(false)
        {
        }

        bool shouldProcess()
        {
            const auto now = boost::chrono::steady_clock::now();
            if (isOpen && (now - lastErrorTime) > resetTime)
            {
                errorCount = 0;
                isOpen = false;
                RBX::StandardOut::singleton()->print(MESSAGE_WARNING,
                                                     "Circuit breaker reset - resuming input processing");
            }

            return !isOpen;
        }

        void recordError()
        {
            errorCount++;
            lastErrorTime = boost::chrono::steady_clock::now();

            if (errorCount >= maxErrors)
            {
                isOpen = true;
                RBX::StandardOut::singleton()->print(MESSAGE_WARNING,
                                                     "Circuit breaker opened - temporarily stopping input processing due to too many errors");
            }
        }

        void recordSuccess()
        {
            if (errorCount > 0)
            {
                errorCount = std::max(0, errorCount - 1);
            }
        }
    };

    void UserInput::sendEventWithCircuitBreaker(const shared_ptr<InputObject>& event) const
    {
        static ErrorCircuitBreaker circuitBreaker;

        if (!circuitBreaker.shouldProcess())
        {
            return;
        }

        if (UserInputService* uis = ServiceProvider::find<UserInputService>(dataModel.get()))
        {
            window->marshaller->proxyAsync(window->mainThread, [uis, event]()
            {
                try
                {
                    uis->dangerousFireInputEvent(event, nullptr);
                    circuitBreaker.recordSuccess();
                }
                catch (const std::runtime_error& e)
                {
                    circuitBreaker.recordError();
                    RBX::StandardOut::singleton()->printf(MESSAGE_ERROR, "UserInput error: %s", e.what());

                    const std::string errorMsg = e.what();
                    if (errorMsg.find("is not a valid Service name") != std::string::npos)
                    {
                        RBX::StandardOut::singleton()->print(MESSAGE_ERROR,
                                                             "Service access error in input handling - continuing execution");
                    }
                }
                catch (const RBX::base_exception& e)
                {
                    circuitBreaker.recordError();
                    RBX::StandardOut::singleton()->printf(MESSAGE_ERROR, "Unexpected error in input handling: %s",
                                                          e.what());
                }
                catch (...)
                {
                    circuitBreaker.recordError();
                    RBX::StandardOut::singleton()->print(MESSAGE_ERROR,
                                                         "Unknown error in input handling - continuing execution");
                }
            });
        }
    }
} // namespace RBX