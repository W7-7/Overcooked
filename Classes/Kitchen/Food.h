#ifndef OVERCOOKED_KITCHEN_FOOD_H
#define OVERCOOKED_KITCHEN_FOOD_H

//把厨房相关的类放入同一个命名空间中
namespace kitchen {
    //食材
    enum class FoodType { Lettuce, Tomato, Meat };

    //加热状态
    enum class HeatState { Unheated, Cooked, Burnt };

    class Food {
    private:
        FoodType type_;  //食物种类
        bool isCut_ = false;  //是否切过
        HeatState heatState_ = HeatState::Unheated;  //加热状态

    public:
        //构造函数
        Food(FoodType type) {
            type_ = type;
        }

        FoodType type() const {
            return type_;
        }

        bool isCut() const {
            return isCut_;
        }

        HeatState heatState() const {
            return heatState_;
        }

        bool canCut() const;  //检查是否可切
        bool canStartHeating() const;  //检查是否能加热

        //尝试改变状态，条件满足则更新数据并返回true
        bool tryCut();
        bool tryCook();
        bool tryBurn();
    };
}

#endif
