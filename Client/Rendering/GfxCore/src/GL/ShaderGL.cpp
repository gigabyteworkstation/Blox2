#include "GL/ShaderGL.h"

#include "GL/DeviceGL.h"
#include "GL/GeometryGL.h"

#include <map>
#include <set>

LOGGROUP(Graphics)

namespace RBX {
namespace Graphics {

static int getShaderParameter(GLuint shader, GLenum pname) {
  GLint result;
  glGetShaderiv(shader, pname, &result);
  return result;
}

static int getProgramParameter(GLuint program, GLenum pname) {
  GLint result;
  glGetProgramiv(program, pname, &result);
  return result;
}

template <typename GetParameter, typename GetLog>
static std::string getInfoLog(unsigned int id, GetParameter getParameter,
                              GetLog getLog) {
  int infoLength = getParameter(id, GL_INFO_LOG_LENGTH);

  if (infoLength > 0) {
    std::vector<char> buffer(infoLength);

    getLog(id, infoLength, NULL, &buffer[0]);

    return std::string(&buffer[0]);
  } else {
    return "";
  }
}

template <typename GetParameter, typename GetLog>
static void dumpInfoLog(unsigned int id, GetParameter getParameter,
                        GetLog getLog) {
  std::string log = getInfoLog(id, getParameter, getLog);

  if (strstr(log.c_str(), "warn") || strstr(log.c_str(), "Warn") ||
      strstr(log.c_str(), "WARN")) {
    FASTLOG2(FLog::Graphics, "Shader %d has a non-empty infolog (length %d)",
             id, log.length());

    ShaderProgram::dumpToFLog(log, FLog::Graphics);
  }
}

static unsigned int compileShader(const std::string &source, GLenum type) {
  unsigned int id = glCreateShader(type);
  RBXASSERT(id);

  int length = source.length();
  const char *data = source.c_str();

  glShaderSource(id, 1, &data, &length);

  glCompileShader(id);

  if (getShaderParameter(id, GL_COMPILE_STATUS) != 1) {
    std::string infoLog =
        getInfoLog(id, getShaderParameter, glGetShaderInfoLog);

    glDeleteShader(id);

    throw std::runtime_error(infoLog);
  }

  dumpInfoLog(id, getShaderParameter, glGetShaderInfoLog);

  return id;
}

static unsigned int parseAttribs(const std::string &source,
                                 const char *prefix) {
  std::set<std::string> attribs;

  size_t offset = 0;

  while (offset < source.length()) {
    std::string::size_type start = source.find(prefix, offset);
    if (start == std::string::npos)
      break;

    std::string::size_type eol = source.find('\n', start);
    if (eol == std::string::npos)
      break;

    offset = eol;

    std::string::size_type semi = source.find(';', start);
    std::string::size_type space = source.find_last_of(' ', eol);

    if ((start == 0 || source[start - 1] == '\n') &&
        semi != std::string::npos && space != std::string::npos && space < semi)
      attribs.insert(source.substr(space + 1, semi - space - 1));
  }

  unsigned int result = 0;

  for (unsigned int attr = 0; attr < 16; ++attr) {
    const char *name = VertexLayoutGL::getShaderAttributeName(attr);

    if (name && attribs.count(name))
      result |= 1 << attr;
  }

  return result;
}
static void applyAttribs(unsigned int id, unsigned int attribMask) {
  for (unsigned int attr = 0; attr < 16; ++attr) {
    if (attribMask & (1 << attr)) {
      const char *name = VertexLayoutGL::getShaderAttributeName(attr);
      if (name) {
        glBindAttribLocation(id, attr, name);
        printf("Binding attribute '%s' to location %d\n", name, attr);
      }
    }
  }
}

static std::vector<FragmentShaderGL::Sampler>
parseSamplers(const std::string &source) {
  std::vector<FragmentShaderGL::Sampler> result;
  size_t offset = 0;

  while (offset < source.length()) {
    std::string::size_type uniform_pos = source.find("uniform sampler", offset);
    if (uniform_pos == std::string::npos)
      break;

    std::string::size_type space = source.find(' ', uniform_pos + 16);
    std::string::size_type semi = source.find(';', space);
    if (space == std::string::npos || semi == std::string::npos)
      break;

    std::string name = source.substr(space + 1, semi - space - 1);

    size_t underscore = name.rfind('_');
    if (underscore != std::string::npos) {
      int slot = atoi(name.c_str() + underscore + 1);
      FragmentShaderGL::Sampler entry = {name, slot};
      result.push_back(entry);
    }

    offset = semi;
  }

  return result;
}

static int getSamplerLocation(unsigned int id, const std::string &name) {
  int location;

  if ((location = glGetUniformLocation(id, name.c_str())) >= 0)
    return location;

  if ((location = glGetUniformLocation(id, ("xlu_" + name).c_str())) >= 0)
    return location;

  return -1;
}

static unsigned int
applySamplers(unsigned int id,
              const std::vector<FragmentShaderGL::Sampler> &samplers) {
  unsigned int mask = 0;

  glUseProgram(id);

  for (size_t i = 0; i < samplers.size(); ++i) {
    int location = getSamplerLocation(id, samplers[i].name);

    if (location >= 0) {
      glUniform1i(location, samplers[i].slot);

      mask |= 1 << samplers[i].slot;
    }
  }

  glUseProgram(0);

  return mask;
}

static ShaderProgramGL::Uniform::Type getUniformType(GLenum type) {
  switch (type) {
  case GL_FLOAT:
    return ShaderProgramGL::Uniform::Type_Float;
  case GL_FLOAT_VEC2:
    return ShaderProgramGL::Uniform::Type_Float2;
  case GL_FLOAT_VEC3:
    return ShaderProgramGL::Uniform::Type_Float3;
  case GL_FLOAT_VEC4:
    return ShaderProgramGL::Uniform::Type_Float4;
  case GL_FLOAT_MAT4:
    return ShaderProgramGL::Uniform::Type_Float4x4;
  default:
    return ShaderProgramGL::Uniform::Type_Unknown;
  }
}

static inline void transposeMatrix(float *dest, const float *source,
                                   const float *lastColumn) {
  dest[0] = source[0];
  dest[1] = source[4];
  dest[2] = source[8];
  dest[3] = lastColumn[0];
  dest[4] = source[1];
  dest[5] = source[5];
  dest[6] = source[9];
  dest[7] = lastColumn[1];
  dest[8] = source[2];
  dest[9] = source[6];
  dest[10] = source[10];
  dest[11] = lastColumn[2];
  dest[12] = source[3];
  dest[13] = source[7];
  dest[14] = source[11];
  dest[15] = lastColumn[3];
}

VertexShaderGL::VertexShaderGL(Device *device, const std::string &source)
    : VertexShader(device), id(0), attribMask(0) {
  id = compileShader(source, GL_VERTEX_SHADER);

  attribMask = parseAttribs(
      source,
      static_cast<DeviceGL *>(device)->getCapsGL().ext3 ? "in " : "attribute ");
}

VertexShaderGL::~VertexShaderGL() { glDeleteShader(id); }

void VertexShaderGL::reloadBytecode(const std::vector<char> &bytecode) {
  throw std::runtime_error("Bytecode reloading is not supported");
}

FragmentShaderGL::FragmentShaderGL(Device *device, const std::string &source)
    : FragmentShader(device), id(0) {
  id = compileShader(source, GL_FRAGMENT_SHADER);
  samplers = parseSamplers(source);
}

FragmentShaderGL::~FragmentShaderGL() { glDeleteShader(id); }

void FragmentShaderGL::reloadBytecode(const std::vector<char> &bytecode) {
  throw std::runtime_error("Bytecode reloading is not supported");
}

ShaderProgramGL::ShaderProgramGL(
    Device *device, const shared_ptr<VertexShader> &vertexShader,
    const shared_ptr<FragmentShader> &fragmentShader)
    : ShaderProgram(device, vertexShader, fragmentShader), id(0),
      uniformWorldMatrix(-1), uniformWorldMatrixArray(-1),
      cachedGlobalVersion(0), maxWorldTransforms(0), samplerMask(0) {
  id = glCreateProgram();
  RBXASSERT(id);

  glAttachShader(id,
                 static_cast<VertexShaderGL *>(vertexShader.get())->getId());
  glAttachShader(
      id, static_cast<FragmentShaderGL *>(fragmentShader.get())->getId());

  applyAttribs(
      id, static_cast<VertexShaderGL *>(vertexShader.get())->getAttribMask());

  glLinkProgram(id);

  if (getProgramParameter(id, GL_LINK_STATUS) != 1) {
    std::string infoLog =
        getInfoLog(id, getProgramParameter, glGetProgramInfoLog);

    glDeleteProgram(id);

    throw std::runtime_error(infoLog);
  }

  dumpInfoLog(id, getProgramParameter, glGetProgramInfoLog);

  static_cast<DeviceGL *>(device)
      ->getImmediateContextGL()
      ->invalidateCachedProgram();

  samplerMask = applySamplers(
      id, static_cast<FragmentShaderGL *>(fragmentShader.get())->getSamplers());

  const std::vector<ShaderGlobalConstant> &globalConstants =
      static_cast<DeviceGL *>(device)->getGlobalConstants();

  GLint numBlocks = 0;
  glGetProgramiv(id, GL_ACTIVE_UNIFORM_BLOCKS, &numBlocks);

  for (GLuint blockIndex = 0; blockIndex < (GLuint)numBlocks; ++blockIndex) {
    GLint nameLen = 0;
    glGetActiveUniformBlockiv(id, blockIndex, GL_UNIFORM_BLOCK_NAME_LENGTH,
                              &nameLen);
    std::vector<char> nameBuffer(nameLen);
    GLsizei actualLen = 0;
    glGetActiveUniformBlockName(id, blockIndex, nameLen, &actualLen,
                                nameBuffer.data());
    std::string blockName(nameBuffer.data(), actualLen);

    if (blockName == "type_Globals") {
      glUniformBlockBinding(id, blockIndex, 0);
      continue;
    }

    UniformBufferObject ubo;
    ubo.name = blockName;

    GLint blockSize = 0;
    glGetActiveUniformBlockiv(id, blockIndex, GL_UNIFORM_BLOCK_DATA_SIZE,
                              &blockSize);
    ubo.size = static_cast<std::size_t>(blockSize);
    ubo.data.resize(ubo.size);

    glGenBuffers(1, &ubo.id);
    glBindBuffer(GL_UNIFORM_BUFFER, ubo.id);
    glBufferData(GL_UNIFORM_BUFFER, ubo.size, nullptr, GL_DYNAMIC_DRAW);

    GLuint bindingPoint = static_cast<DeviceGL *>(device)
                              ->getImmediateContextGL()
                              ->getNextBindingPoint();
    ubo.binding = bindingPoint;
    glUniformBlockBinding(id, blockIndex, bindingPoint);

    GLint numUniforms = 0;
    glGetActiveUniformBlockiv(id, blockIndex, GL_UNIFORM_BLOCK_ACTIVE_UNIFORMS,
                              &numUniforms);

    std::vector<GLuint> uniformIndices(numUniforms);
    glGetActiveUniformBlockiv(id, blockIndex,
                              GL_UNIFORM_BLOCK_ACTIVE_UNIFORM_INDICES,
                              reinterpret_cast<GLint *>(uniformIndices.data()));

    std::vector<GLint> offsets(numUniforms), sizes(numUniforms),
        types(numUniforms);
    glGetActiveUniformsiv(id, numUniforms, uniformIndices.data(),
                          GL_UNIFORM_OFFSET, offsets.data());
    glGetActiveUniformsiv(id, numUniforms, uniformIndices.data(),
                          GL_UNIFORM_SIZE, sizes.data());
    glGetActiveUniformsiv(id, numUniforms, uniformIndices.data(),
                          GL_UNIFORM_TYPE, types.data());

    for (GLint i = 0; i < numUniforms; ++i) {
      char memberName[256];
      GLsizei nameLength = 0;
      GLint size;
      GLenum type;
      glGetActiveUniform(id, uniformIndices[i], sizeof(memberName), &nameLength,
                         &size, &type, memberName);

      UniformMember member;
      member.offset = offsets[i];
      member.size = sizes[i];
      member.type = static_cast<GLenum>(types[i]);

      std::string memberNameStr(memberName, nameLength);

      size_t bracket = memberNameStr.find('[');
      if (bracket != std::string::npos)
        memberNameStr = memberNameStr.substr(0, bracket);

      ubo.members[memberNameStr] = member;
    }
    programUBOs.push_back(ubo);
  }
  for (auto &ubo : programUBOs) {
    for (auto &member : ubo.members) {
      UniformHandle handle;
      handle.ubo = &ubo;
      handle.member = &member.second;
      uniformTable[member.first] = handle;
    }
  }
}

ShaderProgramGL::~ShaderProgramGL() {
  glDeleteProgram(id);

  static_cast<DeviceGL *>(device)
      ->getImmediateContextGL()
      ->invalidateCachedProgram();
}

unsigned int ShaderProgramGL::getMaxWorldTransforms() const {
  return maxWorldTransforms;
}

unsigned int ShaderProgramGL::getSamplerMask() const { return samplerMask; }

void ShaderProgramGL::bind(const void *globalData, unsigned int globalVersion,
                           ShaderProgramGL **cache) {
  if (*cache != this) {
    *cache = this;
    glUseProgram(id);

    for (UniformBufferObject &ubo : programUBOs) {
      glBindBufferBase(GL_UNIFORM_BUFFER, ubo.binding, ubo.id);
    }
  }

  if (globalData && cachedGlobalVersion != globalVersion) {
    cachedGlobalVersion = globalVersion;
  }
}

void ShaderProgramGL::setWorldTransforms4x3(const float *data,
                                            size_t matrixCount) {
  if (matrixCount == 0)
    return;

  if (matrixCount == 1) {
    float transposed[16];
    for (int row = 0; row < 4; ++row) {
      for (int col = 0; col < 4; ++col) {
        transposed[col * 4 + row] = data[row * 4 + col];
      }
    }
    setUniform("type_WorldMatrixCB.WorldMatrix", transposed,
               sizeof(float) * 16);
  } else {
    setUniform("type_WorldMatrixCB.WorldMatrixArray", data,
               matrixCount * sizeof(float) * 12);
  }
}

void ShaderProgramGL::setUniform(const char *name, const void *data,
                                 size_t size) {
  auto it = uniformTable.find(name);
  if (it == uniformTable.end())
    return;

  UniformHandle &handle = it->second;
  UniformBufferObject *ubo = handle.ubo;
  UniformMember *member = handle.member;

  RBXASSERT(size <= member->size);

  memcpy(ubo->data.data() + member->offset, data, size);

  glBindBuffer(GL_UNIFORM_BUFFER, ubo->id);
  glBufferSubData(GL_UNIFORM_BUFFER, member->offset, size,
                  ubo->data.data() + member->offset);
}

} // namespace Graphics
} // namespace RBX