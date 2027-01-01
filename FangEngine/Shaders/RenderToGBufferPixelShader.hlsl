/**
 * @file RenderToGBufferPixelShader.hlsl
 * @brief モデルの表面の情報をGバッファに書くピクセルシェーダー
 */
#include "GBuffer.hlsli"
#include "ModelSurface.hlsli"

GBufferOutput main(VertexOutput input)
{
	float   alpha;
	Surface surface = SampleSurface(input, alpha);
	return EncodeGBuffer(surface);
}
