/**
 * @file UILayoutBuilder.cpp
 * @brief 読んだレイアウトから、UIObjectの階層を組む関数の実装
 */
#include "UILayoutBuilder.h"

#include <vector>

#include "Resource/UI/UILayout.h"
#include "UI/Screen/UIScreen.h"


namespace fangEngine::ui
{
	namespace
	{
		void ApplyTransform(const resource::UILayoutTransform& source, UITransform& transform)
		{
			transform.anchorMin = source.anchorMin;
			transform.anchorMax = source.anchorMax;
			transform.pivot = source.pivot;
			transform.position = source.position;
			transform.size = source.size;
		}


		// 親がなければ画面の直下に足す
		UIObject& AddToParent(UIScreen& screen, const std::vector<UIObject*>& createdObjects, const resource::UILayout::Object& layoutObject)
		{
			if (layoutObject.parentIndex == resource::UILayout::NO_PARENT) {
				return screen.AddUIObject(layoutObject.name);
			}
			return createdObjects[layoutObject.parentIndex]->AddUIObject(layoutObject.name);
		}


		void AddUIParts(const resource::UILayout& layout, const resource::UILayout::Object& layoutObject, UIObject& object)
		{
			for (uint32_t offset = 0; offset < layoutObject.uiPartsCount; ++offset) {
				const resource::UILayoutParts& uiParts = layout.GetUIParts()[layoutObject.firstUIPartsIndex + offset];
				if (const resource::UILayoutImage* image = std::get_if<resource::UILayoutImage>(&uiParts)) {
					UIImage& added = object.AddUIParts<UIImage>(image->color, image->texture);
					ApplyTransform(image->transform, added.GetTransform());
				}
				else if (const resource::UILayoutGauge* gauge = std::get_if<resource::UILayoutGauge>(&uiParts)) {
					UIGauge& added = object.AddUIParts<UIGauge>(gauge->backgroundColor, gauge->fillColor);
					ApplyTransform(gauge->transform, added.GetTransform());
				}
			}
		}
	} // namespace


	void BuildUIObjectTree(const resource::UILayout& layout, UIScreen& screen)
	{
		// レイアウトの何番目が、どのUIObjectになったか
		// 起動のときに画面の数だけ呼ぶだけのため、標準の確保で済ませる
		const core::Vector<resource::UILayout::Object>& layoutObjects = layout.GetObjects();
		std::vector<UIObject*> createdObjects(layoutObjects.size(), nullptr);

		// 親が子より前に並んでいるため、前から順に親へ足していく
		for (size_t index = 0; index < layoutObjects.size(); ++index) {
			const resource::UILayout::Object& layoutObject = layoutObjects[index];
			UIObject& object = AddToParent(screen, createdObjects, layoutObject);
			ApplyTransform(layoutObject.transform, object.GetTransform());
			AddUIParts(layout, layoutObject, object);
			createdObjects[index] = &object;
		}
	}
} // namespace fangEngine::ui
