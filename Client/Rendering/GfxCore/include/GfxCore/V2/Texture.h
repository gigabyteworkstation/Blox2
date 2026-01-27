#pragma once

#include "Resource.h"

namespace RBX
{
    namespace Graphics
    {
        class Renderbuffer;

        struct TextureRegion
        {
            unsigned int x;
            unsigned int y;
            unsigned int z;

            unsigned int width;
            unsigned int height;
            unsigned int depth;

            TextureRegion();
            TextureRegion(unsigned int x, unsigned int y, unsigned int z, unsigned int width, unsigned int height,
                          unsigned int depth);
            TextureRegion(unsigned int x, unsigned int y, unsigned int width, unsigned int height);
        };



        class TextureDownloadBuffer : public Resource
        {
        public:
            TextureDownloadBuffer(Device* device);
            virtual ~TextureDownloadBuffer() = default;
            virtual bool copyData(void* data) = 0;
        };

        class Texture : public Resource
        {
        friend class Framebuffer;
        public:
            enum Type
            {
                Type_2D,
                Type_3D,
                Type_Cube,
                Type_Array2D,
                Type_Count
            };

            enum Usage
            {
                Usage_Static ,
                Usage_Dynamic,
                Usage_Render,
                Usage_RenderOnly ,
                Usage_Compute,
                Usage_DynamicAndRender,
                Usage_RenderMemoryless,
                Usage_Render_ESRAM
            };

            enum Format
            {
                Format_R8,
                Format_RG8,
                Format_RGB5A1,
                Format_RGBA8,
                Format_BGRA8,
                Format_RG16,
                Format_R16F,
                Format_RG16F,
                Format_RGBA16F,
                Format_R32F,
                Format_RG32F,
                Format_RGBA32F,
                Format_R16I,
                Format_R32I,
                Format_BC1,
                Format_BC2,
                Format_BC3,
                Format_PVRTC_2BPP,
                Format_PVRTC_4BPP,
                Format_ETC1,
                Format_ETC2_RGB,
                Format_ETC2_RGBA,
                Format_D16,
                Format_D24,
                Format_D24S8,
                Format_D32F,
                Format_D32FS8,
                Format_RGB10A2,
                Format_RG11B10F,
                Format_Count
            };

            struct LockResult
            {
                void* data;
                unsigned int rowPitch;
                unsigned int slicePitch;
            };

            ~Texture();

            virtual void upload(unsigned int index, unsigned int mip, const TextureRegion& region, const void* data,
                                size_t size) = 0;

            virtual bool download(unsigned int index, unsigned int mip, void* data, size_t size) = 0;

            virtual bool supportsLocking() const = 0;
            virtual LockResult lock(unsigned int index, unsigned int mip, const TextureRegion& region) = 0;
            virtual void unlock(unsigned int index, unsigned int mip) = 0;

            virtual shared_ptr<TextureDownloadBuffer> createAsyncDownloadBuffer(
                shared_ptr<TextureDownloadBuffer>& result, unsigned int index, unsigned int mip) = 0;
            virtual bool asyncDownload(const shared_ptr<TextureDownloadBuffer>& buffer) = 0;

            virtual void commitChanges() = 0;
            virtual void generateMipmaps() = 0;

            virtual bool supportsMipLevelReduction(unsigned int numMipsToRemove) = 0;
            virtual bool reduceMipLevels(unsigned int numMipsToRemove) = 0;

            static bool isFormatCompressed(Format format);
            static bool isFormatDepth(Format format);
            static bool isFormatStencil(Format format);
            static bool isFormatBlockCompressed(Format format);

            static unsigned int getFormatBits(Format format);
            static size_t getImageSize(Format format, unsigned int width, unsigned int height);

            static size_t getTextureSize(Type type, Format format, unsigned int width, unsigned int height,
                                               unsigned int depth, unsigned int mipLevels, unsigned int arraySize);

            static unsigned int getMipSide(unsigned int value, unsigned int mip);
            static unsigned int getMaxMipCount(unsigned int width, unsigned int height, unsigned int depth);

            Type getType() const {return type;}
            Format getFormat() const {return format;}
            Usage getUsage() const {return usage;}
            unsigned int getWidth() const {return width;}
            unsigned int getHeight() const {return height;}
            unsigned int getDepth() const {return depth;}
            unsigned int getMipLevels() const {return mipLevels;}
            unsigned int getArraySize() const {return arraySize;}
            unsigned int getSamples() const {return samples;}
            unsigned int getContentHash() const {return contentHash;}



        protected:
            Texture(Device* device, Type type, Format format, unsigned int width, unsigned int height,
                    unsigned int depth, unsigned int mipLevels, unsigned int arraySize, unsigned int samples,
                    Usage usage);

            Type type;
            Format format;
            unsigned int width;
            unsigned int height;
            unsigned int depth;
            unsigned int mipLevels;
            unsigned int arraySize;
            unsigned int samples;
            unsigned int contentHash;
            Usage usage;
        };
    }
}