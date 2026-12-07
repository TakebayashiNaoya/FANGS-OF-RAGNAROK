/**
 * @file DebugLineVertexShader.hlsl
 * @brief デバッグの線の頂点シェーダー
 */
struct VertexInput
{
	float3 position : POSITION;
	float3 color    : COLOR;
};

struct VertexOutput
{
	float4 position : SV_POSITION;
	float3 color    : COLOR;
};

cbuffer ViewProjectionConstants : register(b0)
{
	row_major float4x4 viewProjection;
};

VertexOutput main(VertexInput input)
{
	VertexOutput output;
	// 線の頂点はワールド座標で積むため、ワールド行列は掛けない
	output.position = mul(float4(input.position, 1.0f), viewProjection);
	output.color    = input.color;
	return output;
}
