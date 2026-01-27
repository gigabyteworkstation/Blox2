#include <headers.h>

#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <sstream>
#include <cstring>
#include <stdexcept>

#include <map>
#include <cassert>

#include "rapidjson/document.h"



#define error(...) (fprintf(stderr, __VA_ARGS__), 1)

#ifdef _WIN32
#include <windows.h>
#include <direct.h>

static std::wstring utf8ToWide(const std::string& s)
{
    if (s.empty())
        return {};

    int size = MultiByteToWideChar(
        CP_UTF8, 0, s.c_str(), -1, nullptr, 0);

    std::wstring w(size - 1, L'\0');

    MultiByteToWideChar(
        CP_UTF8, 0, s.c_str(), -1, &w[0], size);

    return w;
}
#endif

std::string readFile(const std::string& path)
{
    std::ifstream in(path.c_str(), std::ios::in | std::ios::binary);
    if (!in)
        throw std::runtime_error("Can't read file: " + path);

    std::string result;
    while (in)
    {
        char buf[4096];
        in.read(buf, sizeof(buf));
        result.insert(result.end(), buf, buf + in.gcount());
    }
    return result;
}

static void createDirectories(const std::string& path)
{
    if (path.empty())
        return;

    std::string current;

    for (size_t i = 0; i < path.size(); ++i)
    {
        char c = path[i];
        current += c;

        if (c == '/' || c == '\\')
        {
#ifdef _WIN32
            _wmkdir(utf8ToWide(current).c_str());
#else
            mkdir(current.c_str(), 0755);
#endif
        }
    }

#ifdef _WIN32
    _wmkdir(utf8ToWide(current).c_str());
#else
    mkdir(current.c_str(), 0755);
#endif
}


void writeFile(const std::string& path, const std::vector<char>& data)
{
    auto slash = path.find_last_of("/\\");
    if (slash != std::string::npos)
        createDirectories(path.substr(0, slash));

#ifdef _WIN32
    std::wstring wpath = utf8ToWide(path);
    std::ofstream out(wpath, std::ios::binary);
#else
    std::ofstream out(path, std::ios::binary);
#endif

    if (!out)
        throw std::runtime_error("Can't write file: " + path);

    out.write(data.data(), data.size());
}

std::vector<std::string> split(const std::string& str, char delim = ' ')
{
    std::vector<std::string> result;
    std::istringstream iss(str);
    std::string item;
    while (std::getline(iss, item, delim))
    {
        size_t start = item.find_first_not_of(" \t\r\n");
        size_t end = item.find_last_not_of(" \t\r\n");
        if (start != std::string::npos)
            result.push_back(item.substr(start, end - start + 1));
    }
    return result;
}

enum class ShaderStage
{
    Vertex,
    Fragment,
    Compute
};

enum class ShaderFormat
{
    SPIRV,
    DXBC,
    DXIL,
    MSL,
    HLSL
};

struct ShaderEntry
{
    std::string name;
    std::string sourceFile;
    std::string target;        
    std::string entryPoint;
    std::string defines;
    std::string exclude;       
    
    ShaderStage getStage() const
    {
        if (target.size() >= 2)
        {
            if (target[0] == 'v' && target[1] == 's')
                return ShaderStage::Vertex;
            if (target[0] == 'p' && target[1] == 's')
                return ShaderStage::Fragment;
            if (target[0] == 'c' && target[1] == 's')
                return ShaderStage::Compute;
        }
        throw std::runtime_error("Unknown shader target: " + target);
    }
};

{
public:
    std::vector<ShaderEntry> parseShaderJSON(const std::string& jsonContent)
    {
        std::vector<ShaderEntry> entries;
        
        size_t arrayStart = jsonContent.find('[');
        size_t arrayEnd = jsonContent.rfind(']');
        
        if (arrayStart == std::string::npos || arrayEnd == std::string::npos)
            throw std::runtime_error("Invalid JSON: no array found");
        
        std::string arrayContent = jsonContent.substr(arrayStart + 1, arrayEnd - arrayStart - 1);
        
        size_t pos = 0;
        while ((pos = arrayContent.find('{', pos)) != std::string::npos)
        {
            size_t objEnd = findMatchingBrace(arrayContent, pos);
            if (objEnd == std::string::npos)
                break;
            
            std::string objContent = arrayContent.substr(pos + 1, objEnd - pos - 1);
            ShaderEntry entry = parseObject(objContent);
            entries.push_back(entry);
            
            pos = objEnd + 1;
        }
        
        return entries;
    }

private:
    size_t findMatchingBrace(const std::string& str, size_t start)
    {
        int depth = 1;
        for (size_t i = start + 1; i < str.length(); ++i)
        {
            if (str[i] == '{') depth++;
            if (str[i] == '}')
            {
                depth--;
                if (depth == 0)
                    return i;
            }
        }
        return std::string::npos;
    }
    
    ShaderEntry parseObject(const std::string& objContent)
    {
        ShaderEntry entry;
        entry.entryPoint = "main"; 
        
        std::vector<std::string> pairs = splitKeyValuePairs(objContent);
        
        for (const auto& pair : pairs)
        {
            size_t colonPos = pair.find(':');
            if (colonPos == std::string::npos)
                continue;
            
            std::string key = trim(unquote(pair.substr(0, colonPos)));
            std::string value = trim(unquote(pair.substr(colonPos + 1)));
            
            if (key == "name")
                entry.name = value;
            else if (key == "source")
                entry.sourceFile = value;
            else if (key == "target")
                entry.target = value;
           // else if (key == "entrypoint")
            //  entry.entryPoint = value;
            else if (key == "defines")
                entry.defines = value;
            else if (key == "exclude")
                entry.exclude = value;
        }
        
        return entry;
    }
    
    std::vector<std::string> splitKeyValuePairs(const std::string& str)
    {
        std::vector<std::string> result;
        std::string current;
        int quoteDepth = 0;
        
        for (size_t i = 0; i < str.length(); ++i)
        {
            char c = str[i];
            
            if (c == '"' && (i == 0 || str[i-1] != '\\'))
                quoteDepth = 1 - quoteDepth;
            
            if (c == ',' && quoteDepth == 0)
            {
                if (!current.empty())
                {
                    result.push_back(current);
                    current.clear();
                }
            }
            else
            {
                current += c;
            }
        }
        
        if (!current.empty())
            result.push_back(current);
        
        return result;
    }
    
    std::string trim(const std::string& str)
    {
        size_t first = str.find_first_not_of(" \t\n\r");
        if (first == std::string::npos)
            return "";
        size_t last = str.find_last_not_of(" \t\n\r");
        return str.substr(first, last - first + 1);
    }
    
    std::string unquote(const std::string& str)
    {
        std::string s = trim(str);
        if (s.length() >= 2 && s.front() == '"' && s.back() == '"')
            return s.substr(1, s.length() - 2);
        return s;
    }
};

struct PackEntryMemory
{
    std::vector<char> md5;
    std::vector<char> data;
};

struct PackEntryFile
{
    char name[64];
    char md5[16];
    unsigned int offset;
    unsigned int size;
    char reserved[8];
};

bool writePack(const std::string& path, const std::map<std::string, PackEntryMemory>& data)
{
    std::vector<PackEntryFile> entries;
    std::vector<char> entryData;

    unsigned int baseDataOffset = 8 + data.size() * sizeof(PackEntryFile);

    for (std::map<std::string, PackEntryMemory>::const_iterator it = data.begin(); it != data.end(); ++it)
    {
        PackEntryFile e;

        assert(it->first.length() < sizeof(e.name));
        strncpy(e.name, it->first.c_str(), sizeof(e.name));


        e.offset = baseDataOffset + entryData.size();
        e.size = it->second.data.size();

        memset(e.reserved, 0, sizeof(e.reserved));

        entries.push_back(e);

        entryData.insert(entryData.end(), it->second.data.begin(), it->second.data.end());
    }

    std::ofstream out(path.c_str(), std::ios::out | std::ios::binary);
    if (!out)
    {
        fprintf(stderr, "Error: can't open shader pack %s for writing\n", path.c_str());
        return false;
    }

    unsigned int count = entries.size();

    out.write("RBXS", 4);
    out.write(reinterpret_cast<char*>(&count), sizeof(count));
    out.write(reinterpret_cast<char*>(&entries[0]), sizeof(PackEntryFile) * count);
    out.write(reinterpret_cast<char*>(&entryData[0]), entryData.size());

    return true;
}


class BatchShaderCompiler
{
public:
    BatchShaderCompiler()
    {
        if (!SDL_ShaderCross_Init())
        {
            throw std::runtime_error("Failed to initialize SDL_shadercross");
        }
    }

    ~BatchShaderCompiler()
    {
        SDL_ShaderCross_Quit();
    }

    bool compileBatch(const std::string& configFile, 
                     const std::string& sourceDir, 
                     const std::string& outputDir,
                     const std::vector<std::string>& targetPlatforms)
    {
        try
        {
            
            Document root;
            root.Parse<kParseDefaultFlags>(shaderDb.c_str());

            std::vector<ShaderEntry> entries = parser.parseShaderJSON(jsonContent);
            std::map<std::string, PackEntryMemory> shaderPack;
            std::string shaderPackPath = outputDir + "/shaders_" + targetPlatforms.front() + ".pack";

            int succeeded = 0;
            int failed = 0;
            int skipped = 0;

            fprintf(stderr, "Compiling %zu shaders for platforms:", entries.size());
            for (const auto& platform : targetPlatforms)
                fprintf(stderr, " %s", platform.c_str());
            fprintf(stderr, "\n\n");



            for (const auto& entry : entries)
            {
                if (!entry.exclude.empty())
                {
                    std::vector<std::string> excludeList = split(entry.exclude);
                    
                    bool allExcluded = true;
                    for (const auto& platform : targetPlatforms)
                    {
                        bool platformExcluded = false;
                        for (const auto& exclude : excludeList)
                        {
                            if (exclude == platform)
                            {
                                platformExcluded = true;
                                break;
                            }
                        }
                        if (!platformExcluded)
                        {
                            allExcluded = false;
                            break;
                        }
                    }
                    
                    if (allExcluded)
                    {
                        fprintf(stderr, "[SKIP] %s (excluded for all target platforms)\n", entry.name.c_str());
                        skipped++;
                        continue;
                    }
                }

                fprintf(stderr, "[%3d/%3zu] Compiling %s...\n", 
                       succeeded + failed + skipped + 1, entries.size(), entry.name.c_str());

                try
                {

                    std::vector<char> shaderBytecode = compileEntry(entry, sourceDir, outputDir, targetPlatforms);

                    PackEntryMemory eNew;
                    eNew.md5 = std::vector<char>(0, 0);
                    eNew.data = shaderBytecode;

                    shaderPack[entry.name] = eNew;

                    succeeded++;
                }
                catch (const std::exception& e)
                {
                    fprintf(stderr, "         ERROR: %s\n", e.what());
                    failed++;
                }
            }
            if (!writePack(shaderPackPath, shaderPack))
                throw std::runtime_error("Failed to write pack.");

            return failed == 0;
        }
        catch (const std::exception& e)
        {
            fprintf(stderr, "Fatal error: %s\n", e.what());
            return false;
        }
    }

private:
    std::vector<char> compileEntry(const ShaderEntry& entry, 
                     const std::string& sourceDir, 
                     const std::string& outputDir,
                     const std::vector<std::string>& targetPlatforms)
    {
        std::string sourcePath = sourceDir + "/" + entry.sourceFile;
        std::string source = readFile(sourcePath);

        ShaderStage stage = entry.getStage();

        std::vector<std::string> defineList = split(entry.defines);
        std::vector<char*> defineNamePtrs;
        std::vector<char*> defineValuePtrs;
        std::vector<std::string> defineStrings;
        
        for (const auto& def : defineList)
        {
            size_t eqPos = def.find('=');
            if (eqPos != std::string::npos)
            {
                defineStrings.push_back(def.substr(0, eqPos));
                defineStrings.push_back(def.substr(eqPos + 1));
            }
            else
            {
                defineStrings.push_back(def);
                defineStrings.push_back("1");
            }
        }
        
        for (size_t i = 0; i < defineStrings.size(); i += 2)
        {
            defineNamePtrs.push_back(const_cast<char*>(defineStrings[i].c_str()));
            defineValuePtrs.push_back(const_cast<char*>(defineStrings[i + 1].c_str()));
        }
        
        std::vector<SDL_ShaderCross_HLSL_Define> hlslDefines;
        for (size_t i = 0; i < defineNamePtrs.size(); ++i)
        {
            SDL_ShaderCross_HLSL_Define d;
            d.name = defineNamePtrs[i];
            d.value = defineValuePtrs[i];
            hlslDefines.push_back(d);
        }
        
        hlslDefines.push_back({const_cast<char*>("DX11"), const_cast<char*>("1")});

        SDL_ShaderCross_HLSL_Define nullDefine = {nullptr, nullptr};
        hlslDefines.push_back(nullDefine);
     
        SDL_ShaderCross_HLSL_Info hlslInfo = {};
        hlslInfo.source = source.c_str();
        hlslInfo.entrypoint = entry.entryPoint.c_str();
        hlslInfo.include_dir = sourceDir.c_str();
        hlslInfo.defines = defineList.empty() ? nullptr : hlslDefines.data();
        hlslInfo.shader_stage = convertStage(stage);
        hlslInfo.props = 0;

        for (const auto& platform : targetPlatforms)
        {
            if (!entry.exclude.empty())
            {
                std::vector<std::string> excludeList = split(entry.exclude);
                bool isExcluded = false;
                for (const auto& exclude : excludeList)
                {
                    if (exclude == platform)
                    {
                        isExcluded = true;
                        break;
                    }
                }
                if (isExcluded)
                    continue;
            }

            std::vector<ShaderFormat> formats = getFormatsForPlatform(platform);
            
            for (auto format : formats)
            {
                try
                {
                    std::vector<char> bytecode = compileToFormat(hlslInfo, format, entry.entryPoint, stage);
                    
                    std::string ext = getExtension(format);
                    std::string platformDir = outputDir + "/" + platform;
                    std::string outputPath = platformDir + "/" + entry.name + ext;
                    
                    //writeFile(outputPath, bytecode);
                    //fprintf(stderr, "         -> %s\n", outputPath.c_str());
                    return bytecode;
                }
                catch (const std::exception& e)
                {
                    fprintf(stderr, "         WARNING: Failed to compile %s for %s: %s\n", 
                           entry.name.c_str(), platform.c_str(), e.what());
                }
            }
        }
    }

    std::vector<ShaderFormat> getFormatsForPlatform(const std::string& platform)
    {
        std::vector<ShaderFormat> formats;
        
        if (platform == "d3d11" || platform == "d3d11_durango")
        {
            formats.push_back(ShaderFormat::DXBC);
        }
        else if (platform == "d3d12" || platform == "xbox")
        {
            formats.push_back(ShaderFormat::DXIL);
        }
        else if (platform == "vulkan" || platform == "glsl")
        {
            formats.push_back(ShaderFormat::SPIRV);
        }
        else if (platform == "metal" || platform == "ios" || platform == "macos")
        {
            formats.push_back(ShaderFormat::MSL);
        }
        else if (platform == "glsles" || platform == "glsles3" || platform == "gl3")
        {
            formats.push_back(ShaderFormat::SPIRV);
        }
        else
        {
            formats.push_back(ShaderFormat::SPIRV);
        }
        
        return formats;
    }

    std::vector<char> compileToFormat(const SDL_ShaderCross_HLSL_Info& hlslInfo, 
                                      ShaderFormat format,
                                      const std::string& entryPoint,
                                      ShaderStage stage)
    {
        size_t bytecodeSize = 0;
        void* bytecode = nullptr;

        switch (format)
        {
        case ShaderFormat::SPIRV:
            bytecode = SDL_ShaderCross_CompileSPIRVFromHLSL(&hlslInfo, &bytecodeSize);
            break;
        case ShaderFormat::DXBC:
            bytecode = SDL_ShaderCross_CompileDXBCFromHLSL(&hlslInfo, &bytecodeSize);
            break;
        case ShaderFormat::DXIL:
            bytecode = SDL_ShaderCross_CompileDXILFromHLSL(&hlslInfo, &bytecodeSize);
            break;
        case ShaderFormat::MSL:
        {
            size_t spirvSize = 0;
            void* spirv = SDL_ShaderCross_CompileSPIRVFromHLSL(&hlslInfo, &spirvSize);
            if (!spirv)
            {
                const char* err = SDL_GetError();
                throw std::runtime_error(std::string("Failed to compile to SPIRV: ") + (err ? err : "unknown"));
            }

            SDL_ShaderCross_SPIRV_Info spirvInfo = {};
            spirvInfo.bytecode = static_cast<const Uint8*>(spirv);
            spirvInfo.bytecode_size = spirvSize;
            spirvInfo.entrypoint = "main";
            spirvInfo.shader_stage = convertStage(stage);
            spirvInfo.props = 0;

            
            bytecode = SDL_ShaderCross_TranspileMSLFromSPIRV(&spirvInfo);
            SDL_free(spirv);
            
            if (!bytecode)
            {
                const char* err = SDL_GetError();
                throw std::runtime_error(std::string("Failed to transpile to MSL: ") + (err ? err : "unknown"));
            }
            bytecodeSize = strlen(static_cast<char*>(bytecode)) + 1;
            break;
        }
        case ShaderFormat::HLSL:
        {
            size_t spirvSize = 0;
            void* spirv = SDL_ShaderCross_CompileSPIRVFromHLSL(&hlslInfo, &spirvSize);
            if (!spirv)
            {
                const char* err = SDL_GetError();
                throw std::runtime_error(std::string("Failed to compile to SPIRV: ") + (err ? err : "unknown"));
            }

            SDL_ShaderCross_SPIRV_Info spirvInfo = {};
            spirvInfo.bytecode = static_cast<const Uint8*>(spirv);
            spirvInfo.bytecode_size = spirvSize;
            spirvInfo.entrypoint = "main";
            spirvInfo.shader_stage = convertStage(stage);
            spirvInfo.props = 0;

            bytecode = SDL_ShaderCross_TranspileHLSLFromSPIRV(&spirvInfo);
            SDL_free(spirv);
            
            if (!bytecode)
            {
                const char* err = SDL_GetError();
                throw std::runtime_error(std::string("Failed to transpile to HLSL: ") + (err ? err : "unknown"));
            }
            
            bytecodeSize = strlen(static_cast<char*>(bytecode)) + 1;
            break;
        }
        }

        if (!bytecode)
        {
            const char* err = SDL_GetError();
            throw std::runtime_error(std::string("Compilation failed: ") + (err ? err : "unknown error"));
        }

        std::vector<char> result(static_cast<char*>(bytecode), static_cast<char*>(bytecode) + bytecodeSize);
        SDL_free(bytecode);
        return result;
    }

    SDL_ShaderCross_ShaderStage convertStage(ShaderStage stage)
    {
        switch (stage)
        {
        case ShaderStage::Vertex:   return SDL_SHADERCROSS_SHADERSTAGE_VERTEX;
        case ShaderStage::Fragment: return SDL_SHADERCROSS_SHADERSTAGE_FRAGMENT;
        case ShaderStage::Compute:  return SDL_SHADERCROSS_SHADERSTAGE_COMPUTE;
        default:
            throw std::runtime_error("Invalid shader stage");
        }
    }

    std::string getExtension(ShaderFormat format)
    {
        switch (format)
        {
        case ShaderFormat::SPIRV: return ".spv";
        case ShaderFormat::DXBC:  return ".dxbc";
        case ShaderFormat::DXIL:  return ".dxil";
        case ShaderFormat::MSL:   return ".metal";
        case ShaderFormat::HLSL:  return ".hlsl";
        default: return ".bin";
        }
    }
};

void printUsage(const char* programName)
{
    fprintf(stderr, "Batch Shader Compiler - Legacy JSON Format Support\n");
    fprintf(stderr, "Usage: %s <shaders.json> <source_dir> <output_dir> <platform1> [platform2] ...\n", programName);
    fprintf(stderr, "\nPlatforms:\n");
    fprintf(stderr, "  d3d11         - Direct3D 11 (DXBC)\n");
    fprintf(stderr, "  d3d12         - Direct3D 12 (DXIL)\n");
    fprintf(stderr, "  vulkan        - Vulkan (SPIRV)\n");
    fprintf(stderr, "  metal         - Metal (MSL)\n");
    fprintf(stderr, "  glsl          - OpenGL (SPIRV)\n");
    fprintf(stderr, "  glsles        - OpenGL ES (SPIRV)\n");
    fprintf(stderr, "  glsles3       - OpenGL ES 3 (SPIRV)\n");
    fprintf(stderr, "  gl3           - OpenGL 3+ (SPIRV)\n");
    fprintf(stderr, "\nExample:\n");
    fprintf(stderr, "  %s shaders.json ./source ./output d3d11 vulkan metal\n", programName);
}

int main(int argc, char** argv)
{
    if (argc < 5)
    {
        printUsage(argv[0]);
        return 1;
    }

    std::string configFile = argv[1];
    std::string sourceDir = argv[2];
    std::string outputDir = argv[3];
    
    std::vector<std::string> platforms;
    for (int i = 4; i < argc; ++i)
        platforms.push_back(argv[i]);

    try
    {
        BatchShaderCompiler compiler;
        if (!compiler.compileBatch(configFile, sourceDir, outputDir, platforms))
            return 1;
    }
    catch (const std::exception& e)
    {
        fprintf(stderr, "Fatal error: %s\n", e.what());
        return 1;
    }

    return 0;
}