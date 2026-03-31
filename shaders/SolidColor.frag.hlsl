#include "shader.hlsl"

// --------------------------------------------------
// Constants
// --------------------------------------------------
#define VOXEL_SCALE (8.0 / 8.0)
#define MAX_RAY_STEPS (64 / VOXEL_SCALE)
static const bool USE_BRANCHLESS_DDA = true;

// --------------------------------------------------
// SDFs
// --------------------------------------------------
float sdSphere(float3 p, float d)
{
    return length(p) - d;
}

float sdBox(float3 p, float3 b)
{
    float3 d = abs(p) - b;
    return min(max(d.x, max(d.y, d.z)), 0.0) +
           length(max(d, 0.0));
}

// --------------------------------------------------
// Scene voxel test
// --------------------------------------------------
bool getVoxel(int3 c)
{
    float3 p = (float3(c) + 0.5) * VOXEL_SCALE;

    float d = min(
        max(-sdSphere(p, 7.5), sdBox(p, float3(6.0, 6.0, 6.0))),
        -sdSphere(p, 25.0)
    );

    return d < 0.0;
}

// --------------------------------------------------
// Utility
// --------------------------------------------------
// GLSL lessThanEqual replacement
bool3 lessThanEqual3(float3 a, float3 b)
{
    return bool3(a.x <= b.x, a.y <= b.y, a.z <= b.z);
}

// --------------------------------------------------
// Pixel Shader
// --------------------------------------------------
float4 main(float4 position : SV_Position) : SV_Target
{
    float2 fragCoord = position.xy;

    float2 screenPos = (fragCoord / _resolution) * 2.0 - 1.0;

    // ======================================================
    float3 rayDir = normalize(
        _camera_dir +
        screenPos.x * _camera_right +
        screenPos.y * _camera_up
    );

    float3 rayPos = _camera_pos / VOXEL_SCALE;

    int3 mapPos = int3(floor(rayPos));

    float3 deltaDist = abs(length(rayDir) / rayDir);

    int3 rayStep = int3(sign(rayDir));

    float3 sideDist =
        (sign(rayDir) * (float3(mapPos) - rayPos) +
        (sign(rayDir) * 0.5) + 0.5) * deltaDist;

    bool3 mask = bool3(false, false, false);

    // --------------------------------------------------
    // DDA loop
    // --------------------------------------------------
    [loop]
    for (int i = 0; i < MAX_RAY_STEPS; i++)
    {
        if (getVoxel(mapPos))
            continue;

        if (USE_BRANCHLESS_DDA)
        {
            float3 m1 = min(sideDist.yzx, sideDist.zxy);
            mask = lessThanEqual3(sideDist, m1);

            float3 maskf = float3(mask.x ? 1.0 : 0.0,
                                  mask.y ? 1.0 : 0.0,
                                  mask.z ? 1.0 : 0.0);

            sideDist += maskf * deltaDist;
            mapPos   += int3(maskf) * rayStep;
        }
        else
        {
            if (sideDist.x < sideDist.y)
            {
                if (sideDist.x < sideDist.z)
                {
                    sideDist.x += deltaDist.x;
                    mapPos.x += rayStep.x;
                    mask = bool3(true, false, false);
                }
                else
                {
                    sideDist.z += deltaDist.z;
                    mapPos.z += rayStep.z;
                    mask = bool3(false, false, true);
                }
            }
            else
            {
                if (sideDist.y < sideDist.z)
                {
                    sideDist.y += deltaDist.y;
                    mapPos.y += rayStep.y;
                    mask = bool3(false, true, false);
                }
                else
                {
                    sideDist.z += deltaDist.z;
                    mapPos.z += rayStep.z;
                    mask = bool3(false, false, true);
                }
            }
        }
    }

    // --------------------------------------------------
    // Shading
    // --------------------------------------------------
    float3 color = float3(0.0, 0.0, 0.0);

    if (mask.x) color = float3(0.5, 0.5, 0.5);
    if (mask.y) color = float3(1.0, 1.0, 1.0);
    if (mask.z) color = float3(0.75, 0.75, 0.75);

    return float4(color, 1.0);
}