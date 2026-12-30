/**
 * @file Skinning.hlsli
 * @brief 骨の行列を重みで混ぜる
 */
#ifndef SKINNING_HLSLI
#define SKINNING_HLSLI

// 逆バインド行列と骨のモデルの空間の行列の積。数はMAX_BONE_COUNTと同じ
cbuffer BoneMatricesConstants : register(b3)
{
	row_major float4x4 bones[64];
};

// TODO：キャラが増えたら、コンピュートシェーダーで先に1回だけスキニングする形とmsを比べる。
// ずれると影が体からずれるため、本描画と影で同じ式を使う。
float4x4 CalculateSkinMatrix(uint4 boneIndices, float4 boneWeights)
{
	return bones[boneIndices.x] * boneWeights.x
	     + bones[boneIndices.y] * boneWeights.y
	     + bones[boneIndices.z] * boneWeights.z
	     + bones[boneIndices.w] * boneWeights.w;
}

#endif // SKINNING_HLSLI
