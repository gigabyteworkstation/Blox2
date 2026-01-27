#pragma once

#include <boost/functional/hash_fwd.hpp>
#include <cstdint>

#include <array>


namespace RBX
{
    namespace Graphics
    {
        template <typename T>
        struct StateHasher
        {
            std::size_t operator()(const T& state) const
            {
                return state.getHashId();
            }
        };



        class Framebuffer;

        struct PassClear
        {
            uint32_t mask;
            std::array<std::array<float, 4>, 4> color;
            float depth;
            int stencil;
        };

        struct PassResolve
        {
            uint32_t mask;
            Framebuffer* target;
        };

        class RasterizerState
        {
        public:
            enum CullMode
            {
                Cull_None,
                Cull_Back,
                Cull_Front,
                Cull_Count
            };

            enum FillMode
            {
                Fill_Solid,
                Fill_Wireframe,
                Fill_Count
            };

            RasterizerState(CullMode cullMode, FillMode fillMode, int depthBias = 0, bool depthClampEnable = false, bool conservativeEnable = false)
                : cullMode(cullMode)
                  , fillMode(fillMode)
                  , depthBias(depthBias)
                  , depthClampEnable(depthClampEnable)
                  , conservativeEnable(conservativeEnable)
            {
            }

            CullMode getCullMode() const { return cullMode; }
            FillMode getFillMode() const { return fillMode; }
            int getDepthBias() const { return depthBias; }
            bool getDepthClampEnable() const { return depthClampEnable; }
            bool getConservativeEnable() const { return conservativeEnable; }


            bool operator==(const RasterizerState& other) const
            {
                return cullMode == other.cullMode && depthBias == other.depthBias && depthClampEnable == other.
                    depthClampEnable && conservativeEnable == other.conservativeEnable;
            }

            bool operator!=(const RasterizerState& other) const
            {
                return !(*this == other);
            }

            size_t getHashId() const
            {
                size_t seed = 0;
                boost::hash_combine(seed, cullMode);
                boost::hash_combine(seed, depthBias);
                boost::hash_combine(seed, depthClampEnable);
                boost::hash_combine(seed, conservativeEnable);
                return seed;
            }

        private:
            CullMode cullMode;
            FillMode fillMode;
            int depthBias;
            bool depthClampEnable;
            bool conservativeEnable;
        };

        class BlendState
        {
        public:
            enum Mode
            {
                Mode_None,
                Mode_Additive,
                Mode_Multiplicative,
                Mode_AlphaBlend,
                Mode_PremultipliedAlphaBlend,
                Mode_Count
            };

            enum Factor
            {
                Factor_One,
                Factor_Zero,
                Factor_DstColor,
                Factor_SrcAlpha,
                Factor_InvSrcAlpha,
                Factor_DstAlpha,
                Factor_InvDstAlpha,
                Factor_Count
            };

            enum ColorMask
            {
                Color_None = 0,
                Color_R = 1 << 0,
                Color_G = 1 << 1,
                Color_B = 1 << 2,
                Color_A = 1 << 3,
                Color_All = Color_R | Color_G | Color_B | Color_A
            };

            BlendState(Mode mode, uint32_t colorMask = Color_All)
            {
                struct Translation
                {
                    Factor src;
                    Factor dst;
                };

                static const Translation translation[Mode_Count] =
                {
                    {Factor_One, Factor_Zero},
                    {Factor_One, Factor_One},
                    {Factor_DstColor, Factor_Zero},
                    {Factor_SrcAlpha, Factor_InvSrcAlpha},
                    {Factor_One, Factor_InvSrcAlpha},
                };

                construct(translation[mode].src, translation[mode].dst, translation[mode].src, translation[mode].dst,
                          false, colorMask);
            }

            
            BlendState(Factor colorSrcIn, Factor colorDstIn, Factor alphaSrcIn, Factor alphaDstIn,
                       uint32_t colorMask = Color_All)
            {
                construct(colorSrcIn, colorDstIn, alphaSrcIn, alphaDstIn, false, colorMask);
            }


            BlendState(Factor colorSrcIn, Factor colorDstIn, Factor alphaSrcIn, Factor alphaDstIn, bool alphaToCoverageIn,
                       uint32_t colorMask = Color_All)
            {
                construct(colorSrcIn, colorDstIn, alphaSrcIn, alphaDstIn, alphaToCoverageIn, colorMask);
            }

            BlendState(Factor src, Factor dst, uint32_t colorMask = Color_All)
            {
                construct(src, dst, src, dst, false, colorMask);
            }

            bool blendingNeeded() const
            {
                return colorSrc != Factor_One || colorDst != Factor_Zero || alphaSrc != Factor_One || alphaDst !=
                    Factor_Zero;
            }

            bool separateAlphaBlend() const { return colorSrc != alphaSrc || colorDst != alphaDst; }
            uint32_t getColorMask() const { return colorMask; }

            uint32_t getColorSrc() const { return colorSrc; }
            uint32_t getColorDst() const { return colorDst; }
            uint32_t getAlphaSrc() const { return alphaSrc; }
            uint32_t getAlphaDst() const { return alphaDst; }
            bool getAlphaToCoverage() const { return alphaToCoverage; }

            bool operator==(const BlendState& other) const
            {
                return colorSrc == other.colorSrc && colorDst == other.colorDst && alphaSrc == other.alphaSrc &&
                    alphaDst == other.alphaDst && colorMask == other.colorMask && alphaToCoverage == other.
                    alphaToCoverage;
            }

            bool operator!=(const BlendState& other) const
            {
                return !(*this == other);
            }

            size_t getHashId() const
            {
                size_t seed = 0;
                boost::hash_combine(seed, colorSrc);
                boost::hash_combine(seed, colorDst);
                boost::hash_combine(seed, alphaSrc);
                boost::hash_combine(seed, alphaDst);
                boost::hash_combine(seed, colorMask);
                boost::hash_combine(seed, alphaToCoverage);

                return seed;
            }

        private:
            void construct(Factor colorSrcIn, Factor colorDstIn, Factor alphaSrcIn, Factor alphaDstIn, bool alphaToCoverageIn,
                           uint32_t colorMask)
            {
                this->colorSrc = colorSrcIn;
                this->colorDst = colorDstIn;
                this->alphaSrc = alphaSrcIn;
                this->alphaDst = alphaDstIn;
                this->alphaToCoverage = alphaToCoverageIn;
                this->colorMask = colorMask;
            }

           uint32_t colorMask;

            Factor colorSrc;
            Factor colorDst;
            Factor alphaSrc;
            Factor alphaDst;
            bool alphaToCoverage;
        };

        class DepthState
        {
        public:
            enum Function
            {
                Function_Always,
                Function_Less,
                Function_LessEqual,
                Function_Greater,
                Function_GreaterEqual,
                Function_Equal,
                Function_NotEqual,
                Function_Count
            };

            enum StencilMode
            {
                Stencil_None,
                Stencil_IsNotZero,
                Stencil_IsZero,
                Stencil_IsOne,
                Stencil_WriteOne,
                Stencil_Count
            };

            DepthState(Function function, bool write, StencilMode stencilMode = Stencil_None)
                : function(function)
                  , write(write)
                  , stencilMode(stencilMode)
            {
            }

            Function getFunction() const { return function; }
            bool getWrite() const { return write; }
            StencilMode getStencilMode() const { return stencilMode; }

            bool operator==(const DepthState& other) const
            {
                return function == other.function && write == other.write && stencilMode == other.stencilMode;
            }

            bool operator!=(const DepthState& other) const
            {
                return !(*this == other);
            }

            size_t getHashId() const
            {
                size_t seed = 0;
                boost::hash_combine(seed, function);
                boost::hash_combine(seed, write);
                boost::hash_combine(seed, stencilMode);
                return seed;
            }

        private:
            Function function;
            bool write;
            StencilMode stencilMode;
        };

        class SamplerState
        {
        public:
            enum Filter
            {
                Filter_Point,
                Filter_Linear,
                Filter_Anisotropic,

                Filter_Count
            };

            enum Address
            {
                Address_Wrap,
                Address_Clamp,

                Address_Count
            };

            enum Comparison
            {
                Comparison_None,
                Comparison_Less,
                Comparison_Count
            };

            enum BorderColor
            {
                BorderColor_TransparentBlack,
                BorderColor_OpaqueBlack,
                BorderColor_OpaqueWhite,
                BorderColor_Count
            };

            SamplerState(Filter filter, Address address = Address_Wrap, uint32_t anisotropy = 0,
                         Comparison comparison = Comparison_None,
                         BorderColor borderColor = BorderColor_TransparentBlack)
                : filter(filter)
                  , address(address)
                  , anisotropy(anisotropy)
                  , comparison(comparison)
                  , borderColor(borderColor)
            {
            }

            Filter getFilter() const { return filter; }
            Address getAddress() const { return address; }
            uint32_t getAnisotropy() const { return anisotropy; }
            Comparison getComparison() const { return comparison; }
            BorderColor getBorderColor() const { return borderColor; }

            bool operator==(const SamplerState& other) const
            {
                return filter == other.filter && address == other.address && anisotropy == other.anisotropy &&
                    comparison == other.comparison && borderColor == other.borderColor;
            }

            bool operator!=(const SamplerState& other) const
            {
                return !(*this == other);
            }

            size_t getHashId() const
            {
                size_t seed = 0;
                boost::hash_combine(seed, filter);
                boost::hash_combine(seed, address);
                boost::hash_combine(seed, anisotropy);
                return seed;
            }

        private:
            Filter filter;
            Address address;
            uint32_t anisotropy;
            Comparison comparison;
            BorderColor borderColor;
        };
    }
}

namespace std {
    template<>
    struct hash<RBX::Graphics::SamplerState>
    {
        std::size_t operator()(const RBX::Graphics::SamplerState& state) const noexcept
        {
            return state.getHashId();
        }
    };

    template<>
    struct hash<RBX::Graphics::RasterizerState>
    {
        std::size_t operator()(const RBX::Graphics::RasterizerState& state) const noexcept
        {
            return state.getHashId();
        }
    };

    template<>
    struct hash<RBX::Graphics::BlendState>
    {
        std::size_t operator()(const RBX::Graphics::BlendState& state) const noexcept
        {
            return state.getHashId();
        }
    };

    template<>
    struct hash<RBX::Graphics::DepthState>
    {
        std::size_t operator()(const RBX::Graphics::DepthState& state) const noexcept
        {
            return state.getHashId();
        }
    };
}