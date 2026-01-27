#include "common.h"

struct Appdata
{
    float4 Position	    : POSITION;
    float2 Uv	        : TEXCOORD0;
    float4 Color        : COLOR0;
};

struct VertexOutput
{
    float4 HPosition    : POSITION;
    float PSize         : PSIZE;

    float2 Uv           : TEXCOORD0;
    float4 Color        : COLOR0;
};

WORLD_MATRIX(WorldMatrix);

cbuffer Sky : register(b2)
{
    float4 Color;
	float4 Color2;
};

VertexOutput SkyVS(Appdata IN)
{
    VertexOutput OUT = (VertexOutput)0;

    // Remove translation from world matrix for cubemap
    float4x4 world = WorldMatrix;
    world[3].xyz = float3(0, 0, 0); // zero translation

    float4 wpos = mul(world, IN.Position);   // world position
    float4 clip = mul(ViewProjection, wpos); // view-projection

    // Snap to far plane
    clip.z = clip.w - 1.0 / 16.0;

    OUT.HPosition = clip;
    OUT.PSize = 2.0;

    OUT.Uv = IN.Uv;
    OUT.Color = IN.Color * lerp(Color2, Color, wpos.y / 1700.0);

    return OUT;
}

TEX_DECLARE2D(DiffuseMap, 0);

float4 SkyPS(VertexOutput IN): SV_Target0
{
    return tex2D(DiffuseMap, IN.Uv) * IN.Color;
}
