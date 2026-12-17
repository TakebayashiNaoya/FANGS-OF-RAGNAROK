/**
 * @file UIScreen.h
 * @brief UIの1画面と、そこに置くUIObjectとパーツ
 */
#pragma once
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include "Core/Log.h"
#include "Core/Math/Vector.h"
#include "Core/Memory/MemoryObject.h"
#include "Core/Memory/StlAllocator.h"
#include "Core/Noncopyable.h"
#include "UI/UITransform.h"


namespace fangEngine::render
{
	class UIDrawList;
}


namespace fangEngine::resource
{
	class Texture;
}


namespace fangEngine::ui
{
	class UIObject;
	class IUIParts;


	/**
	 * @brief UIObjectを足した順に持ち、名前で探す入れ物
	 * 持ち主: UIScreenかUIObject
	 * 持つもの: UIObject
	 */
	class UIObjectList : private core::Noncopyable
	{
	public:
		UIObjectList(core::Memory& memory, UIObject* parent);
		~UIObjectList();

		/** @brief 作って後ろに足す */
		UIObject& Add(std::string_view name);

		/** @brief 子と孫から探す。なければ止める */
		UIObject& Find(std::string_view name) const;

		/** @brief 子と孫から探す。なければnullptr */
		UIObject* Search(std::string_view name) const;

		const std::unique_ptr<UIObject>* begin() const noexcept { return m_objects.data(); }
		const std::unique_ptr<UIObject>* end() const noexcept { return m_objects.data() + m_objects.size(); }


	private:
		core::Memory&	m_memory;
		UIObject*		m_parent;

		// 管理対象
		core::Vector<std::unique_ptr<UIObject>>	m_objects;	// 足した順
	};




	/*************************************************************/


	/**
	 * @brief UIの1画面
	 * 持ち主: UIScreenManager
	 * 持つもの: UIObject(画面の直下)
	 */
	class UIScreen : public core::MemoryObject, private core::Noncopyable
	{
	public:
		/**
		 * @param sortOrder 重なる順。大きいほど手前
		 * @param isCapturingInput いちばん手前にある間、ゲームの入力を止めてUIが受けるか
		 */
		UIScreen(core::Memory& memory, int sortOrder, bool isCapturingInput);
		virtual ~UIScreen();

		/** @brief 描き先のRectから、直下から下のすべてのRectを出し直す */
		void UpdateRect(const UIRect& backBufferRect, float scale);

		/**
		 * @brief 直下から下のパーツを、描く順に並べて覚える
		 * @details この後はパーツもUIObjectも足せない。
		 */
		void CollectUIParts();

		/** @brief 覚えたパーツを、描く順に描く。表示しないオブジェクトのパーツは飛ばす */
		void Render(render::UIDrawList& drawList) const;

		/**
		 * @brief レイアウトから階層を組んだ後に1回だけ呼ばれる
		 */
		virtual void OnCreate() {}

		/** @brief 開いている間、毎フレーム呼ばれる */
		virtual void OnUpdate() {}

		/**
		 * @brief 開いたときと閉じたとき
		 */
		virtual void OnOpen() {}
		virtual void OnClose() {}

		/**
		 * @brief 手前に別の画面が開いたときと、その画面が閉じて再びいちばん手前になったとき
		 */
		virtual void OnPause() {}
		virtual void OnResume() {}

		/**
		 * @brief 画面の直下のUIObjectの追加と検索
		 */
		UIObject& AddUIObject(std::string_view name);
		UIObject& FindUIObject(std::string_view name) const;
		const UIObjectList& GetUIObjects() const { return m_uiObjects; }

		int GetSortOrder() const { return m_sortOrder; }
		bool IsCapturingInput() const { return m_isCapturingInput; }


	private:
		void CheckCanAdd(std::string_view name) const; // パーツの並びを作った後なら止める


	private:
		// 管理対象
		UIObjectList	m_uiObjects;	// 画面の直下のUIObject

		core::Vector<IUIParts*>	m_uiParts;				// 描く順。持ち主はUIObject
		int						m_sortOrder;
		bool					m_isCapturingInput;
		bool					m_isCollected = false;	// パーツの並びを作ったか
	};




	/*************************************************************/


	/**
	 * @brief 画面に置くUIの1つ
	 * 持ち主: UIScreen(画面の直下)かUIObject(親)
	 * 持つもの: UIObject、IUIParts
	 * @details パーツの並びを作った後は、パーツも子も足せない。
	 */
	class UIObject final : public core::MemoryObject, private core::Noncopyable
	{
	public:
		/**
		 * @param parent 画面の直下ならnullptr
		 */
		UIObject(core::Memory& memory, std::string_view name, UIObject* parent);
		~UIObject();
		/** @brief 親のRectから、自分とパーツと子のRectを出し直す */
		void UpdateRect(const UIRect& parentRect, float scale);

		/**
		 * @brief 自分と子孫のパーツを、描く順に足す
		 */
		void CollectUIParts(core::Vector<IUIParts*>& uiParts);

		const std::string& GetName() const { return m_name; }
		UITransform& GetTransform() { return m_transform; }
		const UIRect& GetRect() const { return m_rect; }
		void SetVisible(bool isVisible) { m_isVisible = isVisible; }
		bool IsVisible() const { return m_isVisible; }

		/** @brief 自分と親のすべてが表示する設定か */
		bool IsVisibleInHierarchy() const;

		/**
		 * @brief 子の追加と検索
		 */
		UIObject& AddUIObject(std::string_view name);
		UIObject& FindUIObject(std::string_view name) const;
		const UIObjectList& GetUIObjects() const { return m_uiObjects; }

		/**
		 * @brief パーツの追加と検索
		 */
		template <typename T, typename... Args> T& AddUIParts(Args&&... args);
		template <typename T> T& FindUIParts() const;	// なければ止める
		template <typename T> T* SearchUIParts() const;	// なければnullptr


	private:
		void CheckCanAdd() const; // パーツの並びを作った後なら止める


	private:
		core::Memory&	m_memory;

		std::string		m_name;
		UIObject*		m_parent;					// 画面の直下ならnullptr
		UITransform		m_transform;				// 親のRectに対する置き方
		UIRect			m_rect;						// 単位はバックバッファのピクセル
		bool			m_isVisible = true;			// 親が非表示なら描かない
		bool			m_isCollected = false;		// パーツの並びを作ったか

		// 管理対象
		UIObjectList					m_uiObjects;	// 子
		core::Vector<std::unique_ptr<IUIParts>>	m_uiParts;
	};




	/*************************************************************/


	/**
	 * @brief UIObjectに付けるパーツ
	 * 持ち主: UIObject
	 * 持つもの: なし
	 */
	class IUIParts : public core::MemoryObject, private core::Noncopyable
	{
	public:
		IUIParts();
		virtual ~IUIParts() = default;

		/** @brief 自分のRectに描くQuadを描く順に足す */
		virtual void Render(render::UIDrawList& drawList) const {}

		UIObject& GetOwner() const { return *m_owner; }
		UITransform& GetTransform() { return m_transform; }
		const UIRect& GetRect() const { return m_rect; }


	private:
		friend class UIObject;

		/** @brief 持ち主のRectから自分のRectを出す */
		void UpdateRect(const UIRect& ownerRect, float scale);


	private:
		UIObject*	m_owner = nullptr;	// 持ち主
		UITransform	m_transform;		// 持ち主のRectに対する置き方
		UIRect		m_rect;
	};




	/*************************************************************/


	/**
	 * @brief 持ち主のRectを塗るパーツ
	 * @details 色はsRGBの値。
	 */
	class UIImage final : public IUIParts
	{
	public:
		explicit UIImage(const core::Vector4& color = core::Vector4::ONE, const resource::Texture* texture = nullptr);
		void Render(render::UIDrawList& drawList) const override;

		void SetColor(const core::Vector4& color) { m_color = color; }
		const core::Vector4& GetColor() const { return m_color; }
		void SetTexture(const resource::Texture* texture) { m_texture = texture; }


	private:
		core::Vector4				m_color;	// テクスチャに掛ける色
		const resource::Texture*	m_texture;	// なければ色だけで塗る
	};




	/*************************************************************/


	/**
	 * @brief 背景を塗り、その上に左から割合ぶんを塗るパーツ。HPバーなどに使う
	 * @details 色はsRGBの値。
	 */
	class UIGauge final : public IUIParts
	{
	public:
		UIGauge(const core::Vector4& backgroundColor, const core::Vector4& fillColor);
		void Render(render::UIDrawList& drawList) const override;

		void SetRatio(float ratio);
		float GetRatio() const { return m_ratio; }


	private:
		core::Vector4	m_backgroundColor;
		core::Vector4	m_fillColor;
		float			m_ratio = 1.0f;	// 塗る割合（0〜1）
	};




	/*************************************************************/


	// パーツの中に触るため、パーツを書いた後に置く
	template <typename T, typename... Args> T& UIObject::AddUIParts(Args&&... args)
	{
		static_assert(std::is_base_of_v<IUIParts, T>, "IUIPartsの派生クラスを指定してください");
		CheckCanAdd();
		std::unique_ptr<IUIParts> uiParts(new (m_memory, core::enMemoryCategory_Other, "UI") T(std::forward<Args>(args)...));
		T* ptr = static_cast<T*>(uiParts.get());
		uiParts->m_owner = this;
		m_uiParts.push_back(std::move(uiParts));
		return *ptr;
	}


	template <typename T> T& UIObject::FindUIParts() const
	{
		T* found = SearchUIParts<T>();
		if (found == nullptr) {
			const std::string typeName = typeid(T).name();
			const std::wstring text = L"パーツが見つかりません: " + std::wstring(m_name.begin(), m_name.end()) + L" の " + std::wstring(typeName.begin(), typeName.end());
			core::Fatal(text.c_str());
		}
		return *found;
	}


	template <typename T> T* UIObject::SearchUIParts() const
	{
		static_assert(std::is_base_of_v<IUIParts, T>, "IUIPartsの派生クラスを指定してください");
		for (const std::unique_ptr<IUIParts>& uiParts : m_uiParts) {
			if (T* found = dynamic_cast<T*>(uiParts.get())) return found;
		}
		return nullptr;
	}
} // namespace fangEngine::ui
