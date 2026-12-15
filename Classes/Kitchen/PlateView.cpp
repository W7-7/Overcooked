#include "PlateView.h"
#include "PlateDelivery.h"

namespace kitchen {
	using cocos2d::Sprite;
	using cocos2d::Vec2;

	const char* foodImagePath(const Food& food) {
		switch (food.type()) {
		case FoodType::Lettuce:
			return food.isCut() ? "KitchenArt/Food/lettuce_chopped.png" : "KitchenArt/Food/lettuce_raw.png";
		case FoodType::Tomato:
			if (food.heatState() == HeatState::Burnt) return "KitchenArt/Food/tomato_burnt.png";
			if (food.heatState() == HeatState::Cooked) return "KitchenArt/Food/tomato_cooked.png";
			return food.isCut() ? "KitchenArt/Food/tomato_chopped.png" : "KitchenArt/Food/tomato_raw.png";
		case FoodType::Meat:
			if (food.heatState() == HeatState::Burnt) return "KitchenArt/Food/beef_burnt.png";
			if (food.heatState() == HeatState::Cooked) return "KitchenArt/Food/beef_cooked.png";
			return food.isCut() ? "KitchenArt/Food/beef_chopped.png" : "KitchenArt/Food/beef_raw.png";
		}
		return "";
	}

	bool PlateView::init() {
		if (!Node::init()) return false;
		base_ = Sprite::create("KitchenArt/Items/plate.png");
		if (!base_) return false;
		base_->setScale(2.5f);
		addChild(base_);
		for (int i = 0; i < Plate::MaxFoodCount; ++i) {
			layers_[i] = Sprite::create();
			if (!layers_[i]) return false;
			addChild(layers_[i], i + 1);
		}
		setVisible(false);
		return true;
	}

	void PlateView::refresh(const Plate* plate) {
		if (!plate) {
			setVisible(false);
			return;
		}

		// 只缓存贴图路径，不持有餐盘或食材。台面每帧刷新时避免重复识别菜谱。
		std::array<const char*, Plate::MaxFoodCount> paths{};
		for (int i = 0; i < plate->size(); ++i) {
			paths[i] = foodImagePath(plate->foodAt(i));
		}
		if (isVisible() && paths == previous_) return;
		previous_ = paths;
		setVisible(true);

		const char* image = "KitchenArt/Items/plate.png";
		int count = plate->size();
		restaurant::Dish dish{};
		if (restaurant::tryIdentifyKitchenDish(*plate, dish)) {
			if (dish == restaurant::Dish::Salad) {
				image = "KitchenArt/Dishes/dish_vegetable_salad.png";
				count = 0;
			} else if (dish == restaurant::Dish::TomatoMeatPlatter) {
				image = "KitchenArt/Dishes/dish_tomato_meat.png";
				count = 0;
			}
			// 单份煎肉沿用空盘叠熟肉。
		}
		base_->setTexture(image);

		// 按 40 × 40 的餐盘排布，上排先画，下排压在前面。
		static_assert(Plate::MaxFoodCount == 4, "Update plate layout when capacity changes");
		static const float scales[] = {0, 2.1f, 1.65f, 1.45f, 1.25f};
		static const Vec2 offsets[5][4] = {
			{}, {{0, 4}}, {{-5, 6}, {5, -2}},
			{{0, 8}, {-7, -2}, {7, -2}},
			{{-6, 6}, {6, 6}, {-6, -4}, {6, -4}}
		};
		for (int i = 0; i < Plate::MaxFoodCount; ++i) {
			auto layer = layers_[i];
			layer->setVisible(i < count);
			if (i >= count) continue;
			layer->setTexture(paths[i]);
			layer->setPosition(offsets[count][i]);
			layer->setScale(scales[count]);
		}
	}
}
