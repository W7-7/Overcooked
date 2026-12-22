#ifndef OVERCOOKED_KITCHEN_PLATE_H
#define OVERCOOKED_KITCHEN_PLATE_H

#include "Food.h"
#include <utility>

#include <cstddef>
#include <memory>
#include <vector>

namespace kitchen {

    class Plate {
    private:
        friend class WashingStation;
        friend class PlateReturnManager;
        bool dirty_ = false;  //这只盘子是否需要清洗
        std::vector<std::unique_ptr<Food>> foods_;  //盘里的食材

    public:
        static constexpr int kMaxFoodCount = 4;  //每盘最多四份食材

        Plate() = default;  //构造函数

        //整盘可以转移，盘里的食材会一起移动
        Plate(const Plate& other) = delete;  //禁止用已有的盘复制一个新盘

        Plate& operator=(const Plate& other) = delete;  //禁止把一个盘复制给另一个已有的盘

        Plate(Plate&& other) = default;  //把已有的盘的内容转移到一个新盘

        Plate& operator=(Plate&& other) = default;  //把内容转移到一个已有的盘

        bool dirty() const {
            return dirty_;
        }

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

        //把另一只盘里的食材全部移到本盘，失败时两盘保持原样。
        bool tryMergeFrom(Plate& other);

        //向空锅转移第一份可加热食材，盘中其他食材顺序不变。
        bool tryTakeForHeating(std::unique_ptr<Food>& pot);

        void clear();  //清空盘里的食材
    };
}

namespace kitchen {
    //一叠脏盘里保存每一只原盘，洗完后逐个放回盘架
    using DirtyStack = std::vector<std::unique_ptr<Plate>>;

    //把原来的一整叠盘子移到另一叠上，移完后原位置清空
    inline void stackAll(DirtyStack& dest, DirtyStack& src) {
        if (&dest == &src) {
            return;
        }
        for (auto& dish : src) {
            dest.push_back(std::move(dish));
        }
        src.clear();
    }
}
#endif
