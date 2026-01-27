#pragma once

#include "Resource.h"
#include "Texture.h"

#include <vector>

namespace RBX
{
    namespace Graphics
    {
        class Renderbuffer
        {
            friend class Framebuffer;

        public:
            ~Renderbuffer();
            Renderbuffer(const shared_ptr<Texture>& texture);
            Renderbuffer(const shared_ptr<Texture>& texture, uint32_t index, uint32_t mip);
            Renderbuffer();

            shared_ptr<Texture> texture;
            uint32_t index;
            uint32_t count;
            uint32_t mip;
        };

        class Framebuffer : public Resource
        {
        public:
            ~Framebuffer();

            virtual void download(void* data, uint32_t size);

            uint32_t getWidth() const { return width; }
            uint32_t getHeight() const { return height; }
            uint32_t getSamples() const { return samples; }
            uint32_t getAttachmentMask() const { return attachmentMask; }
            uint32_t getColorFormat() const { return colorFormat; }

        protected:
            Framebuffer(Device* device, uint32_t width, uint32_t height, uint32_t samples, uint32_t attachmentMask,
                        Texture::Format colorFormat);
            Framebuffer(Device* device, const std::vector<Renderbuffer>& color,
                        const Renderbuffer& depth);

            uint32_t width;
            uint32_t height;
            uint32_t samples;
            uint32_t attachmentMask;
            Texture::Format colorFormat;
        };
    }
}