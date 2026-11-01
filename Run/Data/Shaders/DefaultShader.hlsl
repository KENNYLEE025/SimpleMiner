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
    float3 lighting : TANGENT;
};

struct v2p_t
{
    float4 clipSpacePosition : SV_Position;
    float4 worldSpacePosition : POSITION;
    float4 color : COLOR;
    float4 tint : COLOR1;
    float2 uv : TEXCOORD0;
};

v2p_t VertexMain(vs_input_t input)
{
    float4 worldPosition = mul(ModelToWorldTransform, float4(input.modelSpacePosition, 1.f));
    float4 cameraPosition = mul(WorldToCameraTransform, worldPosition);
    float4 renderPosition = mul(CameraToRenderTransform, cameraPosition);

    v2p_t output;
    output.clipSpacePosition = mul(RenderToClipTransform, renderPosition);
    output.worldSpacePosition = worldPosition;
    output.color = float4(input.lighting, 1.f);
    output.tint = input.color;
    output.uv = float2(input.uv.x, 1.f - input.uv.y);
    return output;
}

float4 PixelMain(v2p_t input) : SV_Target0
{
    float4 baseColor = diffuseTexture.Sample(diffuseSampler, input.uv) * ModelColor * input.tint;
    clip(baseColor.a - 0.001f);

    float4 inputColor = input.color;
    float3 faceLightColor = inputColor.bbb;
    float3 indoorLightColor = IndoorLightColor.rgb * inputColor.rrr;
    float3 outdoorLightColor = OutdoorLightColor.rgb * inputColor.ggg;
    float3 lightColor = 1.f - (1.f - indoorLightColor) * (1.f - outdoorLightColor);
    float3 litColor = baseColor.rgb * faceLightColor * lightColor;

    float cameraDistance = length(CameraPosition.xyz - input.worldSpacePosition.xyz);
    float fogDistanceRange = max(MaximumFogDistance - MinimumFogDistance, 0.0001f);
    float fogFraction = saturate((cameraDistance - MinimumFogDistance) / fogDistanceRange);
    float fogPercent = saturate(lerp(MinimumFogPercent, MaximumFogPercent, fogFraction));
    fogPercent *= saturate(SkyColor.a);

    return float4(lerp(litColor, SkyColor.rgb, fogPercent), baseColor.a);
}