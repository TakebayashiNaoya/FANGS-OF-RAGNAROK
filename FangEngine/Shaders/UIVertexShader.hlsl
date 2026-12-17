/**
 * @file UIVertexShader.hlsl
 * @brief UIのQuadの頂点シェーダー
 */
struct VertexInput
{
	float2 position : POSITION;
	float2 uv       : TEXCOORD;
	float4 color    : COLOR;
};

struct VertexOutput
{
	float4 position : SV_POSITION;
	float2 uv       : TEXCOORD;
	float4 color    : COLOR;
};

VertexOutput main(VertexInput input)
{
	VertexOutput output;
	// 位置はCPUでNDCに直してあるため、そのまま渡す
	output.position = float4(input.position, 0.0f, 1.0f);
	output.uv       = input.uv;
	output.color    = input.color;
	return output;
}
