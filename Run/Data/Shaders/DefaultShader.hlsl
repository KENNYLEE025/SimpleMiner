cbuffer CameraConstants : register(b2)
{
    float4x4 WorldToCameraTransform;    // View transform
	float4x4 CameraToRenderTransform;   // Non-standard transform from game to DirectX conventions
	float4x4 RenderToClipTransform;     // Projection transform
};
    
cbuffer ModelConstants : register(b2)
{
    float4x4 ModelToWorldTransform;    // View transform
    float4 ModelColor[4];
};

Texture2D diffuseTexture : register(t0);

SamplerState diffuseSampler : register(s0);

struct vs_input_t
{
    float3 modelSpacePosition : POSITION;
    float4 color : COLOR;
    float2 uv : TEXCOORD;
};

struct v2p_t
{
    float4 clipSpacePosition : SV_Position;
    float4 color : COLOR;
    float2 uv : TEXCOORD;
};


v2p_t VertexMain(vs_input_t input)
{
    float4 modelPosition = float4(input.modelSpacePosition, 1);
    float4 worldPosition = mul(ModelToWorldTransform, modelPosition);
    float4 cameraPosition = mul(WorldToCameraTransform, worldPosition);
    float4 renderPosition = mul(CameraToRenderTransform, cameraPosition);
    float4 clipPosition = mul(RenderToClipTransform, renderPosition);

     v2p_t v2p;
     v2p.clipSpacePosition = clipPosition;
     v2p.color = input.color;
     v2p.uv = input.uv;
     return v2p;
}

float4 PixelMain(v2p_t input) : SV_Target0
{
    float2 uv = input.uv;  
    uv.y = 1.f - input.uv.y;
    float4 textureColor = diffuseTexture.Sample(diffuseSampler, uv);
    float4 vertexColor = input.color;
    float4 modelColor = modelColor;
    float4 color = textureColor * vertexColor * modelColor;
    clip(color.a - 0.01f);
    return color;
}
