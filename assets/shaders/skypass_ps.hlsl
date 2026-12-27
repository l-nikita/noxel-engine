//----------------------------------------
TextureCube g_tSkyTexture  	    : register(t0);

//----------------------------------------
SamplerState g_sSampler         : register(s0);

//----------------------------------------
#include "color.hlsl"

//----------------------------------------
struct PS_INPUT
{
    float4 vPos     : SV_POSITION;
    float3 vUV      : TEXCOORD0;
};

float4 main(PS_INPUT input) : SV_TARGET
{
    return float4(ToDisplay(g_tSkyTexture.Sample(g_sSampler, input.vUV).rgb), 1.0);
}