#pragma once

#include <string>

namespace kitchenart {
    //食材箱、台面和餐盘共用同一套食材图
    constexpr const char* kBeefBurnt = "KitchenArt/Food/beef_burnt.png";
    constexpr const char* kBeefChopped = "KitchenArt/Food/beef_chopped.png";
    constexpr const char* kBeefCooked = "KitchenArt/Food/beef_cooked.png";
    constexpr const char* kBeefRaw = "KitchenArt/Food/beef_raw.png";
    constexpr const char* kLettuceChopped = "KitchenArt/Food/lettuce_chopped.png";
    constexpr const char* kLettuceRaw = "KitchenArt/Food/lettuce_raw.png";
    constexpr const char* kTomatoBurnt = "KitchenArt/Food/tomato_burnt.png";
    constexpr const char* kTomatoChopped = "KitchenArt/Food/tomato_chopped.png";
    constexpr const char* kTomatoCooked = "KitchenArt/Food/tomato_cooked.png";
    constexpr const char* kTomatoRaw = "KitchenArt/Food/tomato_raw.png";

    //装盘和打包后的成品菜
    constexpr const char* kDishTomatoMeat = "KitchenArt/Dishes/dish_tomato_meat.png";
    constexpr const char* kDishVegetableSalad = "KitchenArt/Dishes/dish_vegetable_salad.png";

    //厨房工位
    constexpr const char* kCounterSingle = "KitchenArt/Stations/counter_single.png";
    constexpr const char* kCuttingBoard = "KitchenArt/Stations/cutting_board.png";
    constexpr const char* kCuttingBoardChop = "KitchenArt/Stations/cutting_board_chop.png";
    constexpr const char* kIngredientCrate = "KitchenArt/Stations/ingredient_crate_v2.png";
    constexpr const char* kPlateRack = "KitchenArt/Stations/rack_new.png";
    constexpr const char* kDirtyPlateRack = "KitchenArt/Stations/return_new.png";
    constexpr const char* kServingPass = "KitchenArt/Stations/serving_pass.png";
    constexpr const char* kSink = "KitchenArt/Stations/sink_new.png";
    constexpr const char* kStoveOff = "KitchenArt/Stations/stove_off.png";
    constexpr const char* kStoveOn1 = "KitchenArt/Stations/stove_on_1.png";
    constexpr const char* kStoveOn2 = "KitchenArt/Stations/stove_on_2.png";
    constexpr const char* kStoveOn3 = "KitchenArt/Stations/stove_on_3.png";
    constexpr const char* kTrashBin = "KitchenArt/Stations/trash_bin.png";

    //餐盘和消防图集
    constexpr const char* kPlate = "KitchenArt/Items/plate.png";
    constexpr const char* kFireSheet = "KitchenArt/fire_sheet.png";

    //相邻操作台根据左右两边的连接情况选图
    inline std::string counter(const std::string& part) {
        return "KitchenArt/Stations/counter_" + part + ".png";
    }

    inline std::string progress(int frame) {
        return "KitchenArt/UI/progress_" + std::to_string(frame) + ".png";
    }
}
