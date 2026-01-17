#include <v8datamodel/ContentProvider.h>
#include <v8datamodel/DataModel.h>
#include <v8datamodel/DebugSettings.h>
#include <v8datamodel/GlobalSettings.h>
#include <v8datamodel/Workspace.h>

#include <Network/Players.h>

#include <util/SoundService.h>

#include <script/ScriptContext.h>
#include <script/script.h>

#include <rbx/TaskScheduler.h>
#include <rbx/make_shared.h>

#include <boost/thread.hpp>

#include "SDL3/SDL_video.h"
#include "View.h"

#include <SDL3/SDL.h>
#include <iostream>

struct NativeClient {
  shared_ptr<RBX::Game> Game;
  shared_ptr<RBX::View> View;
  std::atomic<bool> Active{false};
};

const std::string &EMBEDDED_SCRIPT = R"(
print("Initializing world...")

local Baseplate = Instance.new("Part", workspace)
Baseplate.Size = Vector3.new(500, 12, 500)
Baseplate.Anchored = true
Baseplate.Name = "Baseplate"

spawn(function()
for i = 1, 100 do 
wait(1)
Baseplate.BrickColor = BrickColor.Random();
end
end)
)";

class OutputLoggingFixture {
  rbx::signals::scoped_connection messageConnection;

  static void print(const RBX::StandardOutMessage &message) {
    switch (message.type) {
    case RBX::MESSAGE_INFO:
      std::cout << "RBX INFO: " << message.message << '\n';
      break;
    case RBX::MESSAGE_WARNING:
      std::cout << "RBX WARNING: " << message.message << '\n';
      break;
    case RBX::MESSAGE_ERROR:
      std::cout << "RBX ERROR: " << message.message << '\n';
      break;
    default:
      std::cout << "RBX: " << message.message << '\n';
      break;
    }
  }

public:
  OutputLoggingFixture() {
    messageConnection = RBX::StandardOut::singleton()->messageOut.connect(
        &OutputLoggingFixture::print);
  }
};

class ScriptManager {
public:
    struct ScriptEntry {
        std::string name;
        std::string source;
        shared_ptr<RBX::Script> instance;
    };

private:
    shared_ptr<RBX::DataModel> dataModel;
    boost::unordered_map<std::string, ScriptEntry> scripts;

public:
    ScriptManager(shared_ptr<RBX::DataModel> dm)
        : dataModel(dm) {}

    void load(const std::string& name, const std::string& source) {
        dataModel->submitTask([=](...) {
            auto script = RBX::Creatable<RBX::Instance>::create<RBX::Script>();
            script->setName(name);
            script->setEmbeddedCode(
                RBX::ProtectedString::fromTrustedSource(source));
            script->setParent(dataModel->getWorkspace());

            scripts[name] = {name, source, script};
        }, RBX::DataModelJob::Write);
    }

    void reload(const std::string& name, const std::string& newSource) {
        dataModel->submitTask([=](...) {
            auto& entry = scripts.at(name);

            if (entry.instance) {
                entry.instance->destroy();
            }

            auto script = RBX::Creatable<RBX::Instance>::create<RBX::Script>();
            script->setName(name);
            script->setEmbeddedCode(
                RBX::ProtectedString::fromTrustedSource(newSource));
            script->setParent(dataModel->getWorkspace());

            entry.source = newSource;
            entry.instance = script;
        }, RBX::DataModelJob::Write);
    }
};


class Application {
private:
    SDL_Window* handle; 
public:
    Application() : handle(nullptr) {
        RBX::GlobalAdvancedSettings::singleton()->loadState("");
        RBX::GlobalBasicSettings::singleton()->loadState("");
        RBX::ContentProvider::setAssetFolder("./content/");
        RBX::Game::globalInit(false);
        RBX::TaskScheduler::singleton().setThreadCount(
            RBX::TaskSchedulerSettings::singleton().getThreadPoolConfig());
    }
    
    ~Application() = default;
    
    void initiate() {
        handle = SDL_CreateWindow("NativeClient", 1920, 1080, 
                                   SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    }
    
    SDL_Window* retrieveHandle() const {
        return handle;
    }
};

class Bootstrapper {
private:   
    shared_ptr<Application> applicationHandle;  
    std::unique_ptr<NativeClient> client;
    const std::string& startScriptSource = EMBEDDED_SCRIPT;
    
public:
    Bootstrapper()
        : client(std::make_unique<NativeClient>()) {}

    void initialize() {
        applicationHandle = rbx::make_shared<Application>();
        applicationHandle->initiate();
        client->View = rbx::make_shared<RBX::View>(applicationHandle->retrieveHandle());
    }

    void bootstrap() const {
        client->Game = rbx::make_shared<RBX::SecurePlayerGame>(nullptr, "https://roblox.com", false);
        const shared_ptr<RBX::DataModel> dataModel = client->Game->getDataModel();
        const shared_ptr<ScriptManager> scriptManager = boost::make_shared<ScriptManager>(dataModel);

        dataModel->submitTask([=](...) -> void {
            RBX::Security::Impersonator impersonator(RBX::Security::RobloxGameScript_);
            scriptManager->load("StartScript", startScriptSource);

            const shared_ptr<RBX::Network::Player> player = 
                RBX::Instance::fastSharedDynamicCast<RBX::Network::Player>(
                    dataModel->create<RBX::Network::Players>()->createLocalPlayer(1));
            player->loadCharacter(true, "");

            dataModel->create<RBX::RunService>()->run();
            dataModel->gameLoaded();
        }, RBX::DataModelJob::Write);

        client->View->Start(client->Game);
    }

    NativeClient& retrieveClient() const {
        return *client;
    }

    const Application* retrieveApplication() const {
        return applicationHandle.get();
    }
};

int main(int argc, char *argv[]) {
    SDL_Init(SDL_INIT_VIDEO);

    Bootstrapper bootstrapper;  
    bootstrapper.initialize();
    
    NativeClient& client = bootstrapper.retrieveClient();
    client.Active = true;

    auto applicationHandle = bootstrapper.retrieveApplication();
    auto windowHandle = applicationHandle->retrieveHandle();

    boost::thread engineThread([&bootstrapper] { 
        OutputLoggingFixture outputLogger;
        bootstrapper.bootstrap();

        RBX::StandardOut::singleton()->printf(
            RBX::MESSAGE_INFO, "Engine initialized (thread %lu)",
            (unsigned long)::GetCurrentThreadId());
    });

    engineThread.detach();

    while (client.Active) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                client.Active = false;
                break;
            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                if (client.View) {
                    client.View->OnResize(event.window.data1, event.window.data2);
                }
                break;
            default:
                break;
            }
        }
        if (client.View) {
            client.View->Execute();
        }
        SDL_Delay(16);
    }
    
    if (client.View) {
        client.View->Stop();
    }
    SDL_DestroyWindow(windowHandle);
    SDL_Quit();
    return 0;
}