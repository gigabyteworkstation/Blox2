#pragma once

#include <GfxCore/V2/States.h>
#include <GfxCore/V2/Texture.h>

#include <boost/enable_shared_from_this.hpp>

#include <GL/HeadersGL.h>

namespace RBX {
namespace Graphics {

class DeviceGL;
class RenderbufferGL;

class TextureGL : public Texture,
                  public boost::enable_shared_from_this<TextureGL> {
  friend class RenderbufferGL;

public:
  class DownloadBuffer : public TextureDownloadBuffer {
    friend class TextureGL;

  public:
    DownloadBuffer(Device *device, GLuint pboId, unsigned int size,
                   unsigned int mip);
    virtual ~DownloadBuffer();
    virtual bool copyData(void *data) override;

  private:
    GLuint pboId;
    unsigned int bufferSize;
    unsigned int mipLevel;
  };

  TextureGL(Device *device, Type type, Format format, unsigned int width,
            unsigned int height, unsigned int depth, unsigned int mipLevels,
            unsigned int arraySize, unsigned int samples, Usage usage);
  ~TextureGL();
  virtual void upload(unsigned int index, unsigned int mip,
                      const TextureRegion &region, const void *data,
                      size_t size) override;
  virtual bool download(unsigned int index, unsigned int mip, void *data,
                        size_t size) override;
  virtual bool supportsLocking() const override;
  virtual LockResult lock(unsigned int index, unsigned int mip,
                          const TextureRegion &region) override;
  virtual void unlock(unsigned int index, unsigned int mip) override;
  virtual shared_ptr<TextureDownloadBuffer>
  createAsyncDownloadBuffer(shared_ptr<TextureDownloadBuffer> &result,
                            unsigned int index, unsigned int mip) override;
  virtual bool
  asyncDownload(const shared_ptr<TextureDownloadBuffer> &buffer) override;
  virtual void commitChanges() override;
  virtual void generateMipmaps() override;
  virtual bool supportsMipLevelReduction(unsigned int numMipsToRemove) override;
  virtual bool reduceMipLevels(unsigned int numMipsToRemove) override;
  void bind(unsigned int stage, const SamplerState &state, TextureGL **cache);
  GLuint getId() const { return id; }
  GLuint getRenderbufferId() const { return renderbuffer; }
  GLenum getTarget() const;
  static GLenum getInternalFormat(Format format);

private:
  GLuint id = 0;
  GLuint renderbuffer = 0;
  SamplerState cachedState;
  bool external = false;
  GLuint scratchId = 0;
  size_t scratchSize = 0;
  size_t scratchOffset = 0;
};

} // namespace Graphics
} // namespace RBX