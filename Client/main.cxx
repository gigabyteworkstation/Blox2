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
#include <boost/format.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>

#include "FastLog.h"
#include "View.h"

#include "v8datamodel/PlayerScripts.h"

#include <SDL3/SDL.h>

class Logger {
public:
    enum class Level {
        TRACE,
        DEBUG,
        INFO,
        WARNING,
        FAULT,
        FATAL
    };

private:
    static std::unique_ptr<Logger> instance_;
    static boost::mutex mutex_;
    
    std::ofstream fileStream_;
    Level minLevel_;
    bool consoleOutput_;
    bool fileOutput_;
    
    Logger(Level minLevel = Level::INFO, bool console = true, bool file = true)
        : minLevel_(minLevel), consoleOutput_(console), fileOutput_(file) {
        if (fileOutput_) {
            auto now = boost::posix_time::second_clock::local_time();
            std::string filename = (boost::format("client_%s.log") 
                % boost::posix_time::to_iso_string(now)).str();
            fileStream_.open(filename, std::ios::app);
        }
    }

    std::string levelToString(Level level) const {
        switch (level) {
            case Level::TRACE:   return "TRACE";
            case Level::DEBUG:   return "DEBUG";
            case Level::INFO:    return "INFO";
            case Level::WARNING: return "WARN";
            case Level::FAULT:   return "FAULT";
            case Level::FATAL:   return "FATAL";
            default:             return "UNKNOWN";
        }
    }

    std::string formatMessage(Level level, const std::string& category, 
                             const std::string& message) const {
        auto now = boost::posix_time::microsec_clock::local_time();
        std::stringstream ss;
        ss << "[" << boost::posix_time::to_simple_string(now) << "] "
           << "[" << std::setw(5) << levelToString(level) << "] "
           << "[" << category << "] "
           << message;
        return ss.str();
    }

public:
    static Logger& getInstance() {
        boost::lock_guard<boost::mutex> lock(mutex_);
        if (!instance_) {
            instance_.reset(new Logger());
        }
        return *instance_;
    }

    static void initialize(Level minLevel = Level::INFO, 
                          bool console = true, bool file = true) {
        boost::lock_guard<boost::mutex> lock(mutex_);
        instance_.reset(new Logger(minLevel, console, file));
    }

    void log(Level level, const std::string& category, 
             const std::string& message) {
        if (level < minLevel_) return;

        boost::lock_guard<boost::mutex> lock(mutex_);
        std::string formatted = formatMessage(level, category, message);

        if (consoleOutput_) {
            if (level >= Level::FAULT) {
                std::cerr << formatted << std::endl;
            } else {
                std::cout << formatted << std::endl;
            }
        }

        if (fileOutput_ && fileStream_.is_open()) {
            fileStream_ << formatted << std::endl;
            fileStream_.flush();
        }
    }

    template<typename... Args>
    void log(Level level, const std::string& category, 
             const std::string& format, Args... args) {
        try {
            boost::format fmt(format);
            using unpack = int[];
            (void)unpack{0, (fmt % args, 0)...};
            log(level, category, fmt.str());
        } catch (const RBX::base_exception& e) {
            log(Level::FAULT, "Logger", 
                std::string("Format error: ") + e.what());
        }
    }

    ~Logger() {
        if (fileStream_.is_open()) {
            fileStream_.close();
        }
    }
};

std::unique_ptr<Logger> Logger::instance_;
boost::mutex Logger::mutex_;

#define LOG_TRACE(category, ...) Logger::getInstance().log(Logger::Level::TRACE, category, __VA_ARGS__)
#define LOG_DEBUG(category, ...) Logger::getInstance().log(Logger::Level::DEBUG, category, __VA_ARGS__)
#define LOG_INFO(category, ...)  Logger::getInstance().log(Logger::Level::INFO, category, __VA_ARGS__)
#define LOG_WARN(category, ...)  Logger::getInstance().log(Logger::Level::WARNING, category, __VA_ARGS__)
#define LOG_ERROR(category, ...) Logger::getInstance().log(Logger::Level::FAULT, category, __VA_ARGS__)
#define LOG_FATAL(category, ...) Logger::getInstance().log(Logger::Level::FATAL, category, __VA_ARGS__)

class RBXOutputBridge {
    rbx::signals::scoped_connection messageConnection_;

    static void handleMessage(const RBX::StandardOutMessage& message) {
        Logger::Level level;
        switch (message.type) {
            case RBX::MESSAGE_INFO:
                level = Logger::Level::INFO;
                break;
            case RBX::MESSAGE_WARNING:
                level = Logger::Level::WARNING;
                break;
            case RBX::MESSAGE_ERROR:
                level = Logger::Level::FAULT;
                break;
            default:
                level = Logger::Level::DEBUG;
                break;
        }
        Logger::getInstance().log(level, "RBX", message.message);
    }

public:
    RBXOutputBridge() {
        messageConnection_ = RBX::StandardOut::singleton()->messageOut.connect(
            &RBXOutputBridge::handleMessage);
        LOG_INFO("RBXOutputBridge", "Output bridge initialized");
    }

    ~RBXOutputBridge() {
        LOG_INFO("RBXOutputBridge", "Output bridge shutting down");
    }
};

const std::string EMBEDDED_SCRIPT = R"(
print("Initializing world...")

local Baseplate = Instance.new("Part", workspace)
Baseplate.Size = Vector3.new(500, 12, 500)
Baseplate.Anchored = true
Baseplate.Name = "Baseplate"

spawn(function()
    for i = 1, 100 do 
        wait(1)
        Baseplate.BrickColor = BrickColor.Random()
    end
end)
)";

struct NativeClient {
    shared_ptr<RBX::Game> game;
    shared_ptr<RBX::View> view;
    std::atomic<bool> active{false};
    std::atomic<bool> initialized{false};
};

class ScriptManager {
public:
    struct ScriptEntry {
        std::string name;
        std::string source;
        shared_ptr<RBX::Script> instance;
    };

private:
    shared_ptr<RBX::DataModel> dataModel_;
    boost::unordered_map<std::string, ScriptEntry> scripts_;
    mutable boost::mutex mutex_;

public:
    explicit ScriptManager(shared_ptr<RBX::DataModel> dm)
        : dataModel_(dm) {
        LOG_INFO("ScriptManager", "Initialized");
    }

    void load(const std::string& name, const std::string& source) {
        LOG_INFO("ScriptManager", "Loading script: %s", name);
        
        dataModel_->submitTask([=](...) {
            try {
                auto script = RBX::Creatable<RBX::Instance>::create<RBX::Script>();
                script->setName(name);
                script->setEmbeddedCode(
                    RBX::ProtectedString::fromTrustedSource(source));
                script->setParent(dataModel_->getWorkspace());

                boost::lock_guard<boost::mutex> lock(mutex_);
                scripts_[name] = {name, source, script};
                
                LOG_INFO("ScriptManager", "Script loaded successfully: %s", name);
            } catch (const std::exception& e) {
                LOG_ERROR("ScriptManager", "Failed to load script %s: %s", 
                         name, e.what());
            }
        }, RBX::DataModelJob::Write);
    }

    void reload(const std::string& name, const std::string& newSource) {
        LOG_INFO("ScriptManager", "Reloading script: %s", name);
        
        dataModel_->submitTask([=](...) {
            try {
                boost::lock_guard<boost::mutex> lock(mutex_);
                auto it = scripts_.find(name);
                if (it == scripts_.end()) {
                    LOG_WARN("ScriptManager", "Script not found for reload: %s", name);
                    return;
                }

                if (it->second.instance) {
                    it->second.instance->destroy();
                }

                auto script = RBX::Creatable<RBX::Instance>::create<RBX::Script>();
                script->setName(name);
                script->setEmbeddedCode(
                    RBX::ProtectedString::fromTrustedSource(newSource));
                script->setParent(dataModel_->getWorkspace());

                it->second.source = newSource;
                it->second.instance = script;
                
                LOG_INFO("ScriptManager", "Script reloaded successfully: %s", name);
            } catch (const std::exception& e) {
                LOG_ERROR("ScriptManager", "Failed to reload script %s: %s", 
                         name, e.what());
            }
        }, RBX::DataModelJob::Write);
    }

    void unload(const std::string& name) {
        LOG_INFO("ScriptManager", "Unloading script: %s", name);
        
        dataModel_->submitTask([=](...) {
            boost::lock_guard<boost::mutex> lock(mutex_);
            auto it = scripts_.find(name);
            if (it != scripts_.end()) {
                if (it->second.instance) {
                    it->second.instance->destroy();
                }
                scripts_.erase(it);
                LOG_INFO("ScriptManager", "Script unloaded: %s", name);
            }
        }, RBX::DataModelJob::Write);
    }
};

class Application {
private:
    SDL_Window* window_;
    bool initialized_;

public:
    Application() : window_(nullptr), initialized_(false) {
        LOG_INFO("Application", "Initializing global settings");
        
        try {
            RBX::GlobalAdvancedSettings::singleton()->loadState("");
            RBX::GlobalBasicSettings::singleton()->loadState("");
            RBX::ContentProvider::setAssetFolder("./content/");
            RBX::Game::globalInit(false);
            
            auto threadCount = RBX::TaskSchedulerSettings::singleton()
                .getThreadPoolConfig();
            RBX::TaskScheduler::singleton().setThreadCount(threadCount);
            
            LOG_INFO("Application", "Global settings initialized, thread count: %d", 
                    threadCount);
        } catch (const std::exception& e) {
            LOG_FATAL("Application", "Failed to initialize: %s", e.what());
            throw;
        }
    }

    ~Application() {
        if (window_) {
            SDL_DestroyWindow(window_);
            LOG_INFO("Application", "Window destroyed");
        }
    }

    bool initialize() {
        if (initialized_) {
            LOG_WARN("Application", "Already initialized");
            return true;
        }

        LOG_INFO("Application", "Creating window");
        window_ = SDL_CreateWindow("NativeClient", 1920, 1080,
                                   SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
        
        if (!window_) {
            LOG_ERROR("Application", "Failed to create window: %s", SDL_GetError());
            return false;
        }

        initialized_ = true;
        LOG_INFO("Application", "Window created successfully");
        return true;
    }

    SDL_Window* getWindow() const {
        return window_;
    }

    bool isInitialized() const {
        return initialized_;
    }
};



class GameBootstrapper {
private:
    shared_ptr<Application> application_;
    std::unique_ptr<NativeClient> client_;
    std::unique_ptr<RBXOutputBridge> outputBridge_;
    std::string startScript_;

public:
    GameBootstrapper(const std::string& script = EMBEDDED_SCRIPT)
        : client_(std::make_unique<NativeClient>())
        , startScript_(script) {
        LOG_INFO("GameBootstrapper", "Created");
    }

    bool initialize() {
        LOG_INFO("GameBootstrapper", "Initializing application");
        
        application_ = rbx::make_shared<Application>();
        if (!application_->initialize()) {
            LOG_ERROR("GameBootstrapper", "Application initialization failed");
            return false;
        }

        client_->view = rbx::make_shared<RBX::View>(application_->getWindow());
        LOG_INFO("GameBootstrapper", "View created");
        
        return true;
    }

    void bootstrap() {
        LOG_INFO("GameBootstrapper", "Starting bootstrap sequence");
        
        try {
            outputBridge_ = std::make_unique<RBXOutputBridge>();
            
            client_->game = rbx::make_shared<RBX::SecurePlayerGame>(
                nullptr, "https://roblox.com", false);
            
            auto dataModel = client_->game->getDataModel();
            auto scriptManager = boost::make_shared<ScriptManager>(dataModel);

            dataModel->submitTask([=](...) {
                try {
                    LOG_INFO("GameBootstrapper", "Setting up game environment");
                    
                    RBX::Security::Impersonator impersonator(
                        RBX::Security::RobloxGameScript_);
                    
                    scriptManager->load("StartScript", startScript_);

                    auto player = RBX::Instance::fastSharedDynamicCast<RBX::Network::Player>(
                        dataModel->create<RBX::Network::Players>()->createLocalPlayer(1));
                    
                    if (player) {
                        player->loadCharacter(true, "");
                        LOG_INFO("GameBootstrapper", "Player character loaded");
                    }

                    dataModel->create<RBX::RunService>()->run();
                    
                    dataModel->gameLoaded();
                    dataModel->startCoreScripts(true);
                    FLog::WriteFastLogDump("Log.txt", 9999);
                 
                    client_->initialized = true;
                    LOG_INFO("GameBootstrapper", "Game environment ready");
                } catch (const std::exception& e) {
                    LOG_ERROR("GameBootstrapper", "Bootstrap task failed: %s", 
                             e.what());
                }
            }, RBX::DataModelJob::Write);

            client_->view->Start(client_->game);
            LOG_INFO("GameBootstrapper", "View started");
            
        } catch (const std::exception& e) {
            LOG_FATAL("GameBootstrapper", "Bootstrap failed: %s", e.what());
            throw;
        }
    }

    NativeClient& getClient() {
        return *client_;
    }

    const Application& getApplication() const {
        return *application_;
    }
};

class EventLoop {
private:
    NativeClient& client_;
    SDL_Window* window_;

    void handleEvent(const SDL_Event& event) {
        
        switch (event.type) {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                LOG_INFO("EventLoop", "Window close requested");
                client_.active = false;
                break;

            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                if (client_.view) {
                    LOG_DEBUG("EventLoop", "Window resized: %dx%d",
                            event.window.data1, event.window.data2);
                    client_.view->OnResize(event.window.data1, event.window.data2);
                }
                break;

            default:
                break;
        }
    }

public:
    EventLoop(NativeClient& client, SDL_Window* window)
        : client_(client), window_(window) {
        LOG_INFO("EventLoop", "Initialized");
    }

    void run() {
        LOG_INFO("EventLoop", "Starting main loop");
        
        while (client_.active) {
            SDL_Event event;
            while (SDL_PollEvent(&event)) {
                handleEvent(event);
                client_.view->PollEvent(event);
            }

            if (client_.view && client_.initialized) {
                client_.view->Execute();
            }

            SDL_Delay(16);
        }

        LOG_INFO("EventLoop", "Main loop ended");
    }

    void shutdown() {
        LOG_INFO("EventLoop", "Shutting down");
        
        if (client_.view) {
            client_.view->Stop();
        }
    }
};

int main(int argc, char* argv[]) {
    Logger::initialize(Logger::Level::DEBUG, true, true);
    LOG_INFO("Main", "Application starting");

    try {
        if (SDL_Init(SDL_INIT_VIDEO) != 1) {
            LOG_FATAL("Main", "SDL initialization failed: %s", SDL_GetError());
            return 1;
        }
        LOG_INFO("Main", "SDL initialized");

        GameBootstrapper bootstrapper;
        
        if (!bootstrapper.initialize()) {
            LOG_FATAL("Main", "Bootstrapper initialization failed");
            return 1;
        }

        NativeClient& client = bootstrapper.getClient();
        client.active = true;

        boost::thread engineThread([&bootstrapper]() {
            try {
                LOG_INFO("EngineThread", "Thread started (ID: %lu)",
                        (unsigned long)::GetCurrentThreadId());
                bootstrapper.bootstrap();
            } catch (const RBX::base_exception& e) {
                LOG_FATAL("EngineThread", "Exception: %s", e.what());
            }
        });

        engineThread.detach();

        EventLoop eventLoop(client, bootstrapper.getApplication().getWindow());
        eventLoop.run();
        eventLoop.shutdown();

        SDL_Quit();
        LOG_INFO("Main", "Application terminated successfully");
        return 0;

    } catch (const std::exception& e) {
        LOG_FATAL("Main", "Unhandled exception: %s", e.what());
        return 1;
    }
}