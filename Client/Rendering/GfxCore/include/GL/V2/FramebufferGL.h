#pragma once

#include <GfxCore/V2/Framebuffer.h>

namespace RBX {
namespace Graphics {

class TextureGL;

class FramebufferGL : public Framebuffer {
  friend class DeviceContextGL;

public:
  FramebufferGL(Device *device, unsigned int id);
  FramebufferGL(Device *device, const std::vector<Renderbuffer> &color,
                const Renderbuffer &depth);
  FramebufferGL(Device *device, unsigned int width, unsigned int height,
                unsigned int samples, unsigned int attachmentMask,
                Texture::Format colorFormat, unsigned int id);
  ~FramebufferGL();
  void updateDimensions(unsigned int width, unsigned int height);
  virtual void download(void *data, uint32_t size) override;
  unsigned int getId() const { return id; }

private:
  unsigned int id;
  bool external;
  std::vector<Renderbuffer> color;
  Renderbuffer depth;
};

} // namespace Graphics
} // namespace RBX