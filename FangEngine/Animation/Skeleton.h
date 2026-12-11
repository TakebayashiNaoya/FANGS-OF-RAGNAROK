/**
 * @file Skeleton.h
 * @brief .skeletonから読んだ骨格
 */
#pragma once
#include <filesystem>
#include <memory>
#include <string_view>
#include "Core/Memory/MemoryObject.h"
#include "Core/Noncopyable.h"


namespace fangEngine::animation
{
	/**
	 * @brief .skeletonから読んだ骨格。関節の名前と親子と休みの姿勢を持つ
	 */
	class Skeleton : public core::MemoryObject, private core::Noncopyable
	{
	public:
		struct Impl;

		explicit Skeleton(core::Memory& memory);
		~Skeleton();

		/** @brief .skeletonを読む。読めなければ止める */
		void Load(const std::filesystem::path& path);

		int GetJointCount() const;
		std::string_view GetJointName(int jointIndex) const;
		const Impl& GetImpl() const { return *m_impl; }


	private:
		core::Memory&         m_memory;
		std::unique_ptr<Impl> m_impl;
	};
} // namespace fangEngine::animation
