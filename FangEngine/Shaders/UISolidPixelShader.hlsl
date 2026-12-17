/**
 * @file UISolidPixelShader.hlsl
 * @brief UIのQuadを色だけで塗るピクセルシェーダー
 */
struct VertexOutput
{
	float4 position : SV_POSITION;
	float2 uv       : TEXCOORD;
	float4 color    : COLOR;
};

float4 main(VertexOutput input) : SV_TARGET
{
	return input.color;
}
