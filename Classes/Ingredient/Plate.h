#ifndef OVERCOOKED_KITCHEN_PLATE_H
#define OVERCOOKED_KITCHEN_PLATE_H

#include "Food.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace kitchen {

    class Plate {
    private:
        std::vector<std::unique_ptr<Food>> foods_;  //盘里的食材

    public:
        static constexpr int kMaxFoodCount = 4;  //每盘最多四份食材

        Plate() {}

        //整盘可以转移，盘里的食材会一起移动
        Plate(const Plate& other) = delete;  //禁止用已有的盘复制一个新盘

        Plate& operator=(const Plate& other) = delete;  //禁止把一个盘复制给另一个已有的盘

        Plate(Plate&& other) = default;  //把已有的盘的内容转移到一个新盘

        Plate& operator=(Plate&& other) = default;  //把内容转移到一个已有的盘

        int size() const {
            return static_cast<int>(foods_.size());
        }

        //下标从0开始，必须小于盘内份数
        //清空餐盘后，之前取到的引用就不能再用
        //查看盘内的第index份食材(如是什么、切没切、熟没熟)
        const Food& foodAt(int index) const {
            return *foods_.at(index);
        }

        //装盘成功后原位置变空，失败时食材留在原处
        bool tryAdd(std::unique_ptr<Food>& food);
        void clear();  //清空盘里的食材
    };
}

#endif
