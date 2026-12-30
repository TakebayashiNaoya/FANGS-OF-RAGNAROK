/**
 * @file DeferredLightingVertexShader.hlsl
 * @brief 画面を覆う三角形を出す頂点シェーダー
 * @details 頂点バッファを使わず、頂点の番号から位置とuvを作る。ライティングとGバッファの表示が使う。
 */
struct VertexOutput
{
	float4 position : SV_POSITION;
	float2 uv       : TEXCOORD0;
};

VertexOutput main(uint vertexId : SV_VertexID)
{
	// 番号0、1、2を、uvの(0,0)、(2,0)、(0,2)にする
	// 画面の2倍の三角形にすると、画面の中は1枚の三角形で埋まる。
	VertexOutput output;
	output.uv       = float2((vertexId << 1) & 2, vertexId & 2);
	output.position = float4(output.uv.x * 2.0f - 1.0f, 1.0f - output.uv.y * 2.0f, 0.0f, 1.0f);
	return output;
}
