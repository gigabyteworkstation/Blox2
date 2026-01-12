#include <v8datamodel/ContentProvider.h>
#include <v8datamodel/DataModel.h>
#include <v8datamodel/DebugSettings.h>
#include <v8datamodel/GlobalSettings.h>
#include <v8datamodel/Workspace.h>

#include <util/SoundService.h>

#include <script/ScriptContext.h>
#include <script/script.h>

#include <rbx/TaskScheduler.h>
#include <rbx/make_shared.h>

#include <boost/atomic.hpp>

#include "FunctionMarshaller.h"
#include "View.h"

#include <SDL3/SDL.h>

struct NativeClient {
  shared_ptr<RBX::Game> Game;
  shared_ptr<RBX::View> View;
  boost::atomic<bool> Running;
};

#define SCRIPT_CODE R"(

print("AAA")

workspace.CurrentCamera = Instance.new("Camera")

local Baseplate = Instance.new("Part", workspace);
Baseplate.Size = Vector3.new(500, 12, 500);
Baseplate.Anchored = true
Baseplate.Name = "Baseplate"

workspace.CurrentCamera.CFrame = CFrame.lookAt(Vector3.new(500, 500, 500), Vector3.new(0,0,0))

for i = 1, 15 do
local brick = Instance.new("Part", workspace);
brick.Name = "dumbahhbrick"
brick.Size = Vector3.new(2, 2, 1)
brick.Color = Color3.new(math.random(), math.random(), math.random())
brick.CFrame = CFrame.new(i * brick.Size.X, 35, 0)
brick.Anchored = false;
brick.Velocity = Vector3.new(math.random()*10, math.random()*10, math.random()*10)
game:GetService("RunService").Heartbeat:wait()
end
)"

static NativeClient Client;

void mainLoopRender() {
  if (Client.View) {
    Client.View->Execute();
  }
}

namespace RBX {
class LeaveGameVerb : public RBX::Verb {
public:
  LeaveGameVerb(RBX::VerbContainer *container);
  virtual void doIt(RBX::IDataState *dataState);
};
LeaveGameVerb::LeaveGameVerb(RBX::VerbContainer *container)
    : Verb(container, "Exit") {}

void LeaveGameVerb::doIt(RBX::IDataState *dataState) {
  StandardOut::singleton()->print(MESSAGE_OUTPUT, "We want to leave!");
}
} // namespace RBX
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

int main(int argc, char *argv[]) {
  Client.Running = true;

  SDL_Init(SDL_INIT_VIDEO);

  SDL_Window *Window = SDL_CreateWindow(
      "NativeClient", 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);

  RBX::GlobalAdvancedSettings::singleton()->loadState("");
  RBX::GlobalBasicSettings::singleton()->loadState("");
  RBX::ContentProvider::setAssetFolder("./content/");

  RBX::Game::globalInit(false);

  FLog::SetValue("ScriptContext", "1");

  Client.View = rbx::make_shared<RBX::View>(Window);

  std::string scriptSource = SCRIPT_CODE;
  if (argc == 2) {
    std::stringstream ss;
    std::ifstream file(argv[1]);

    ss << file.rdbuf();
    scriptSource = ss.str();
  }

  boost::thread MainThread([&] {
    OutputLoggingFixture OutputLogger;

    Client.Game = rbx::make_shared<RBX::SecurePlayerGame>(
        nullptr, "https://roblox.com", false);
    const shared_ptr<RBX::DataModel> dataModel = Client.Game->getDataModel();

    RBX::TaskScheduler::singleton().setThreadCount(
        RBX::TaskSchedulerSettings::singleton().getThreadPoolConfig());

    {
      RBX::DataModel::LegacyLock lock(dataModel.get(),
                                      RBX::DataModelJob::Write);

      RBX::ServiceProvider::create<RBX::Soundscape::SoundService>(
          dataModel.get());

      RBX::ScriptContext *context =
          RBX::ServiceProvider::create<RBX::ScriptContext>(dataModel.get());
      ;
      RBX::RunService *runService =
          RBX::ServiceProvider::create<RBX::RunService>(dataModel.get());

      const shared_ptr<RBX::Script> script =
          RBX::Creatable<RBX::Instance>::create<RBX::Script>();
      script->setEmbeddedCode(
          RBX::ProtectedString::fromTrustedSource(scriptSource));
      script->setName("InputTest");
      script->setParent(dataModel->getWorkspace());
      runService->run();
    }

    Client.View->Start(Client.Game);
    G3D::System::sleep(15.0f);

    FLog::WriteFastLogDump("Log.txt", 15000);

    RBX::StandardOut::singleton()->printf(
        RBX::MESSAGE_INFO, "Log entry opened(%lu)", GetCurrentThreadId());
  });

  MainThread.detach();

  while (Client.Running) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
      case SDL_EVENT_QUIT:
        Client.Running = false;
        break;
      case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        Client.Running = false;
        break;
      default:
        break;
      }
    }
    mainLoopRender();
    G3D::System::sleep(0.01f);
  }

  return 0;
}
