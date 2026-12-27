// ACES filmic approximation (Narkowicz)
float3 TonemapACES(float3 color)
{
    return saturate(color * (2.51 * color + 0.03) / (color * (2.43 * color + 0.59) + 0.14));
}

// Khronos PBR Neutral: keeps base colors, compresses only highlights.
// https://github.com/KhronosGroup/ToneMapping/tree/main/PBR_Neutral
float3 TonemapPBRNeutral(float3 color)
{
    const float startCompression = 0.8 - 0.04;
    const float desaturation = 0.15;

    float x = min(color.r, min(color.g, color.b));
    float offset = x < 0.08 ? x - 6.25 * x * x : 0.04;
    color -= offset;

    float peak = max(color.r, max(color.g, color.b));
    if (peak >= startCompression)
    {
        float d = 1.0 - startCompression;
        float newPeak = 1.0 - d * d / (peak + d - startCompression);
        color *= newPeak / peak;

        float g = 1.0 - 1.0 / (desaturation * (peak - newPeak) + 1.0);
        color = lerp(color, newPeak.xxx, g);
    }

    return color;
}

float3 LinearToSRGB(float3 color)
{
    float3 c = saturate(color);
    return lerp(1.055 * pow(c, 1.0 / 2.4) - 0.055, c * 12.92, step(c, 0.0031308));
}

// Linear HDR color -> sRGB value for the UNORM back buffer.
// shortcut: tonemaps inside each pass, move to a separate pass over an RGBA16F target once blending or bloom is added.
float3 ToDisplay(float3 color)
{
    return LinearToSRGB(TonemapACES(color));
}
