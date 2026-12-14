/**
 * @file Skeleton.cpp
 * @brief .skeletonから読んだ骨格の実装
 */
#include "Skeleton.h"
#include <ozz/base/io/archive.h>
#include <ozz/base/io/stream.h>
#include "Core/Log.h"
#include "OzzResource.h"


namespace fangEngine::resource
{
	// unique_ptr<Impl>を作ったり壊したりするにはImplの定義が要るため、ここに書く
	Skeleton::Skeleton(core::Memory& memory) : m_memory(memory) {}
	Skeleton::~Skeleton() = default;


	void Skeleton::Load(const std::filesystem::path& path, const core::IResourceFinder&)
	{
		ozz::io::File file(path.string().c_str(), "rb");
		if (file.opened() == false) {
			core::Fatal((L"骨格のファイルを開けませんでした: " + path.native()).c_str());
		}

		// ozzは版の違うファイルを読むと、止まらずに空の骨格を返すため、関節の数で確かめる
		m_impl.reset(new (m_memory, core::enMemoryCategory_Animation, "Skeleton") Impl());
		ozz::io::IArchive archive(&file);
		if (archive.TestTag<ozz::animation::Skeleton>() == false) {
			core::Fatal((L"骨格の形式ではありません: " + path.native()).c_str());
		}
		archive >> m_impl->skeleton;
		if (m_impl->skeleton.num_joints() == 0) {
			core::Fatal((L"骨格に関節がありません: " + path.native()).c_str());
		}
	}


	int Skeleton::GetJointCount() const
	{
		return m_impl->skeleton.num_joints();
	}


	std::string_view Skeleton::GetJointName(int jointIndex) const
	{
		return m_impl->skeleton.joint_names()[jointIndex];
	}
} // namespace fangEngine::resource
