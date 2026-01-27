#include <SDL3/SDL_properties.h>

#include <SDL_shadercross/SDL_shadercross.h>

#include <spirv_cross/spirv_glsl.hpp>
#include <xxh3.h>

#include <boost/filesystem.hpp>
#include <boost/json.hpp>

#include <fstream>
#include <sstream>

#include <map>
#include <vector>
#include <stdexcept>

struct PackEntryMemory {
  std::vector<char> xxhash;
  std::vector<char> data;
};

struct PackEntryFile {
  char name[64];
  char xxhash[16];
  uint32_t offset;
  uint32_t size;
  char reserved[8];
};

namespace {

std::string readFile(const std::string &path) {
  boost::filesystem::path p(path);
  if (!boost::filesystem::exists(p))
    throw std::runtime_error("Cannot read file: " + path);

  const auto size = boost::filesystem::file_size(p);
  std::ifstream in(path, std::ios::binary);
  if (!in)
    throw std::runtime_error("Cannot open file: " + path);

  std::string content(size, '\0');
  in.read(&content[0], size);
  return content;
}

bool writePack(const std::string &path, const std::map<std::string, PackEntryMemory> &data) {
  std::vector<PackEntryFile> entries;
  std::vector<char> entryData;
  
  const uint32_t baseDataOffset = 8 + data.size() * sizeof(PackEntryFile);

  for (const auto &kv : data) {
    PackEntryFile entry{};
    strncpy(entry.name, kv.first.c_str(), sizeof(entry.name) - 1);
    entry.offset = baseDataOffset + entryData.size();
    entry.size = kv.second.data.size();
    
    entries.push_back(entry);
    entryData.insert(entryData.end(), kv.second.data.begin(), kv.second.data.end());
  }

  std::ofstream out(path, std::ios::binary);
  if (!out) {
    fprintf(stderr, "Error: Cannot open shader pack %s for writing\n", path.c_str());
    return false;
  }

  const uint32_t count = entries.size();
  out.write("RBXS", 4);
  out.write(reinterpret_cast<const char*>(&count), sizeof(count));
  out.write(reinterpret_cast<const char*>(entries.data()), sizeof(PackEntryFile) * count);
  out.write(entryData.data(), entryData.size());

  return true;
}

std::vector<std::string> splitDefines(const std::string &str) {
  std::vector<std::string> result;
  std::istringstream iss(str);
  std::string item;
  while (iss >> item)
    result.push_back(item);
  return result;
}

bool isExcluded(const std::string &excludeList, const std::string &packName) {
  if (excludeList.empty())
    return false;
  
  std::istringstream iss(excludeList);
  std::string item;
  while (iss >> item) {
    if (item == packName)
      return true;
  }
  return false;
}

const char* getVertexAttributeName(uint32_t location) {
  static constexpr const char* names[] = {
    "vertex", "normal", "colour", "secondary_colour",
    "uv0", "uv1", "uv2", "uv3", "uv4", "uv5", "uv6", "uv7"
  };
  return (location < 12) ? names[location] : nullptr;
}

uint32_t getSemanticLocation(const std::string &semantic) {
  if (semantic.find("POSITION") == 0) return 0;
  if (semantic.find("NORMAL") == 0) return 1;
  if (semantic.find("COLOR") == 0) {
    return 2 + (semantic.length() > 5 ? semantic[5] - '0' : 0);
  }
  if (semantic.find("TEXCOORD") == 0) {
    return 4 + (semantic.length() > 8 ? semantic[8] - '0' : 0);
  }
  return ~0u;
}

void processVertexInputs(spirv_cross::CompilerGLSL &compiler, 
                        const spirv_cross::ShaderResources &resources) {
  for (const auto &resource : resources.stage_inputs) {
    std::string semantic = compiler.get_name(resource.id);
    semantic.erase(std::remove_if(semantic.begin(), semantic.end(),
                   [](char c) { return c == 'i' || c == 'n' || c == '.' || c == 'v' || c == 'a' || c == 'r'; }),
                   semantic.end());
    
    const uint32_t location = getSemanticLocation(semantic);
    const char *attrName = getVertexAttributeName(location);
    if (attrName) {
      compiler.unset_decoration(resource.id, spv::DecorationLocation);
      compiler.set_name(resource.id, attrName);
    }
  }
}

void processStageIO(spirv_cross::CompilerGLSL &compiler,
                   const spirv_cross::ShaderResources &resources,
                   bool isInput) {
  const auto &ioList = isInput ? resources.stage_inputs : resources.stage_outputs;
  
  for (const auto &resource : ioList) {
    std::string name = compiler.get_name(resource.id);
    name.erase(0, name.find_last_of('.') + 1);

    if (name == "POSITION" || name == "SV_Position") {
      compiler.unset_decoration(resource.id, spv::DecorationLocation);
      compiler.set_decoration(resource.id, spv::DecorationBuiltIn, spv::BuiltInPosition);
    } else if (name == "PSIZE" || name == "SV_PointSize") {
      compiler.unset_decoration(resource.id, spv::DecorationLocation);
      compiler.set_decoration(resource.id, spv::DecorationBuiltIn, spv::BuiltInPointSize);
    } else if (name.find("TEXCOORD") == 0) {
      const int index = (name.length() > 8) ? (name[8] - '0') : 0;
      compiler.unset_decoration(resource.id, spv::DecorationLocation);
      compiler.set_decoration(resource.id, spv::DecorationLocation, index);
      compiler.set_name(resource.id, "xlv_TEXCOORD" + std::to_string(index));
    } else if (name.find("COLOR") == 0) {
      const int index = (name.length() > 5) ? (name[5] - '0') : 0;
      compiler.unset_decoration(resource.id, spv::DecorationLocation);
      compiler.set_decoration(resource.id, spv::DecorationLocation, index);
      compiler.set_name(resource.id, "xlv_COLOR" + std::to_string(index));
    }
  }
}

void processCombinedSamplers(spirv_cross::CompilerGLSL &compiler) {
  for (const auto &remap : compiler.get_combined_image_samplers()) {
    const uint32_t slot = compiler.get_decoration(remap.image_id, spv::DecorationBinding);
    const std::string originalName = compiler.get_name(remap.image_id);
    compiler.set_name(remap.combined_id, originalName + "_" + std::to_string(slot));
  }
}

}

class ShaderCompiler {
public:
  ShaderCompiler() { SDL_ShaderCross_Init(); }
  ~ShaderCompiler() { SDL_ShaderCross_Quit(); }

  std::vector<char> compile(const std::string &source, const std::string &target,
                           const std::string &entry, const std::string &defines,
                           const std::string &name, const std::string &outputPath) {
    const bool isVertex = (target[0] == 'v');
    const auto shaderStage = isVertex ? SDL_SHADERCROSS_SHADERSTAGE_VERTEX
                                      : SDL_SHADERCROSS_SHADERSTAGE_FRAGMENT;

    const auto spirv = compileToSpirv(source, entry, defines, shaderStage, outputPath);
    const auto glsl = transpileToGLSL(spirv, isVertex);
    
    writeOutputFiles(spirv, glsl, name, outputPath);
    
    return {glsl.begin(), glsl.end()};
  }

private:
  std::vector<uint32_t> compileToSpirv(const std::string &source, const std::string &entry,
                                       const std::string &defines,
                                       SDL_ShaderCross_ShaderStage stage,
                                       const std::string &includePath) {
    auto defineList = splitDefines(defines);
    std::vector<SDL_ShaderCross_HLSL_Define> hlslDefines;
    
    for (size_t i = 0; i < defineList.size(); ++i) {
      const size_t eqPos = defineList[i].find('=');
      if (eqPos != std::string::npos) {
        defineList[i][eqPos] = '\0';
        hlslDefines.push_back({
          const_cast<char*>(defineList[i].c_str()),
          const_cast<char*>(defineList[i].c_str() + eqPos + 1)
        });
      } else {
        hlslDefines.push_back({const_cast<char*>(defineList[i].c_str()), (char*)"1"});
      }
    }
    hlslDefines.push_back({(char*)"DX11", (char*)"1"});
    hlslDefines.push_back({nullptr, nullptr});

    SDL_ShaderCross_HLSL_Info hlslInfo{};
    hlslInfo.source = source.c_str();
    hlslInfo.entrypoint = entry.c_str();
    hlslInfo.include_dir = includePath.c_str();
    hlslInfo.defines = hlslDefines.data();
    hlslInfo.shader_stage = stage;
    hlslInfo.props = SDL_CreateProperties();
    
    SDL_SetBooleanProperty(hlslInfo.props,
                          SDL_SHADERCROSS_PROP_SHADER_CULL_UNUSED_BINDINGS_BOOLEAN, true);

    size_t bytecodeSize;
    void *buffer = SDL_ShaderCross_CompileSPIRVFromHLSL(&hlslInfo, &bytecodeSize);
    
    if (!buffer)
      throw std::runtime_error(std::string("SPIR-V compilation failed: ") + SDL_GetError());

    std::vector<uint32_t> spirv(reinterpret_cast<const uint32_t*>(buffer),
                               reinterpret_cast<const uint32_t*>(buffer) + bytecodeSize / 4);
    SDL_free(buffer);
    SDL_DestroyProperties(hlslInfo.props);
    
    return spirv;
  }

  std::string transpileToGLSL(const std::vector<uint32_t> &spirv, bool isVertex) {
    spirv_cross::CompilerGLSL compiler(spirv);
    
    spirv_cross::CompilerGLSL::Options options;
    options.version = 330;
    options.es = false;
    options.enable_420pack_extension = false;
    options.emit_push_constant_as_uniform_buffer = false;
    options.force_flattened_io_blocks = false;
    compiler.set_common_options(options);

    compiler.build_combined_image_samplers();
    
    const auto resources = compiler.get_shader_resources();
    
    if (isVertex) {
      processVertexInputs(compiler, resources);
      processStageIO(compiler, resources, false);
    } else {
      processStageIO(compiler, resources, true);
      processStageIO(compiler, resources, false);
    }
    
    processCombinedSamplers(compiler);
    
    return compiler.compile();
  }

  void writeOutputFiles(const std::vector<uint32_t> &spirv, const std::string &glsl,
                       const std::string &name, const std::string &basePath) {
    SDL_CreateDirectory((basePath + "/spirv").c_str());
    SDL_CreateDirectory((basePath + "/glsl").c_str());

    if (auto *file = SDL_IOFromFile((basePath + "/spirv/" + name + ".spv").c_str(), "wb")) {
      SDL_WriteIO(file, spirv.data(), spirv.size() * sizeof(uint32_t));
      SDL_CloseIO(file);
    }

    if (auto *file = SDL_IOFromFile((basePath + "/glsl/" + name + ".glsl").c_str(), "w")) {
      SDL_WriteIO(file, glsl.data(), glsl.size());
      SDL_CloseIO(file);
    }
  }
};

bool compilePack(const std::string &folder, const std::string &packTarget) {
  const std::string packPath = folder + "/shaders_" + packTarget + ".pack";
  const std::string sourceFolder = folder + "/source";

  uint32_t succeeded = 0, failed = 0;
  std::map<std::string, PackEntryMemory> shaderPack;

  boost::system::error_code ec;
  const auto root = boost::json::parse(readFile(folder + "/shaders.json"), ec);
  
  if (ec) {
    fprintf(stderr, "Failed to parse shaders.json: %s\n", ec.message().c_str());
    return false;
  }

  if (!root.is_array()) {
    fprintf(stderr, "shaders.json must be an array\n");
    return false;
  }

  ShaderCompiler compiler;
  
  for (const auto &item : root.as_array()) {
    if (!item.is_object())
      continue;
      
    const auto &shader = item.as_object();
    
    const auto getName = [&](const char *key) -> std::string {
      if (const auto *val = shader.if_contains(key))
        if (val->is_string())
          return std::string(val->as_string().c_str());
      return "";
    };

    const std::string name = getName("name");
    const std::string source = getName("source");
    const std::string target = getName("target");
    const std::string entry = getName("entrypoint");
    const std::string defines = getName("defines");
    const std::string exclude = getName("exclude");

    if (name.empty() || source.empty() || target.empty() || entry.empty()) {
      fprintf(stderr, "%s: Invalid shader entry\n", packTarget.c_str());
      ++failed;
      continue;
    }

    if (isExcluded(exclude, packTarget))
      continue;

    try {
      const auto sourceCode = readFile(sourceFolder + "/" + source);
      const auto bytecode = compiler.compile(sourceCode, target, entry, defines, name, sourceFolder);

      XXH3_state_t *state = XXH3_createState();
      XXH3_128bits_reset(state);
      XXH3_128bits_update(state, source.c_str(), source.length());
      XXH3_128bits_update(state, target.c_str(), target.length());
      XXH3_128bits_update(state, entry.c_str(), entry.length());
      
      const XXH128_hash_t hash = XXH3_128bits_digest(state);
      XXH3_freeState(state);

      PackEntryMemory entry;
      entry.xxhash.resize(sizeof(hash));
      entry.data = bytecode;
      memcpy(entry.xxhash.data(), &hash, sizeof(hash));

      shaderPack[name] = std::move(entry);
      ++succeeded;
    } catch (const std::exception &e) {
      fprintf(stderr, "%s: Error compiling %s\n%s\n", packTarget.c_str(), name.c_str(), e.what());
      ++failed;
    }
  }

  if (failed) {
    fprintf(stderr, "%s: Failed to compile %d shader(s)\n", packTarget.c_str(), failed);
    return false;
  }

  if (!writePack(packPath, shaderPack))
    return false;

  fprintf(stderr, "%s: Successfully compiled %d shader(s)\n", packTarget.c_str(), succeeded);
  return true;
}

int main() {
  if (!compilePack("./shaders", "glsl3")) {
    fprintf(stderr, "Compilation failed\n");
    return 1;
  }
  printf("Compilation successful\n");
  return 0;
}