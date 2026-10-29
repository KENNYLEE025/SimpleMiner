cbuffer CameraConstants : register(b2)
{
    float4x4 WorldToCameraTransform;
    float4x4 CameraToRenderTransform;
    float4x4 RenderToClipTransform;
};

cbuffer ModelConstants : register(b3)
{
    float4x4 ModelToWorldTransform;
    float4 ModelColor;
};

cbuffer WorldConstants : register(b4)
{
    float4 CameraPosition;
    float4 IndoorLightColor;
    float4 OutdoorLightColor;
    float4 SkyColor;
    float MinimumFogPercent;
    float MaximumFogPercent;
    float MinimumFogDistance;
    float MaximumFogDistance;
};

Texture2D diffuseTexture : register(t0);
SamplerState diffuseSampler : register(s0);

struct vs_input_t
{
    float3 modelSpacePosition : POSITION;
    float4 color : COLOR;
    float2 uv : TEXCOORD0;
};

struct v2p_t
{
    float4 clipSpacePosition : SV_Position;
    float4 worldSpacePosition : POSITION;
    float4 color : COLOR;
    float2 uv : TEXCOORD0;
};

v2p_t VertexMain(vs_input_t input)
{
    float4 modelPosition = float4(input.modelSpacePosition, 1.f);
    float4 worldPosition = mul(ModelToWorldTransform, modelPosition);
    float4 cameraPosition = mul(WorldToCameraTransform, worldPosition);
    float4 renderPosition = mul(CameraToRenderTransform, cameraPosition);
    float4 clipPosition = mul(RenderToClipTransform, renderPosition);

    v2p_t output;
    output.clipSpacePosition = clipPosition;
    output.worldSpacePosition = worldPosition;
    output.color = input.color;
    output.uv = input.uv;
    return output;
}

float4 PixelMain(v2p_t input) : SV_Target0
{
    float4 baseColor = diffuseTexture.Sample(diffuseSampler, input.uv) * ModelColor;
    baseColor.a *= input.color.a;
    clip(baseColor.a - 0.001f);

    float4 faceLightColor = input.color.bbbb;
    float4 indoorLightColor = IndoorLightColor * input.color.gggg;
    float4 outdoorLightColor = OutdoorLightColor * input.color.rrrr;

    float4 lightColor = 1.f - (1.f - indoorLightColor) * (1.f - outdoorLightColor);
    float4 litColor = baseColor * faceLightColor * lightColor;

    float distance = length(CameraPosition.xyz - input.worldSpacePosition.xyz);
    float fogRange = max(MaximumFogDistance - MinimumFogDistance, 0.0001f);
    float percentage = saturate((distance - MinimumFogDistance) / fogRange);
    percentage = lerp(MinimumFogPercent, MaximumFogPercent, percentage);
    percentage = saturate(percentage) * saturate(SkyColor.a);

    float4 color = lerp(litColor, SkyColor, percentage);
    color.a = baseColor.a;
    return color;
}