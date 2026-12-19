#ifndef OVERCOOKED_KITCHEN_STATION_PROGRESS_BAR_H
#define OVERCOOKED_KITCHEN_STATION_PROGRESS_BAR_H

#include "cocos2d.h"
#include "base/CCRefPtr.h"

namespace kitchen {
	class CuttingStation;
	class Stove;

	//场景统一推进工位时间。进度条只读工位状态，每次刷新时选择对应的贴图。
	class StationProgressBar : public cocos2d::Sprite {
	public:
		CREATE_FUNC(StationProgressBar);

		bool init() override;
		void refresh(const CuttingStation& station);
		void refresh(const Stove& stove);
        //洗碗时按当前这只盘子的进度显示，暂停时保留原来的进度
        void wash(double fraction) { if (fraction < 0) setVisible(false); else showProgress(fraction, false); }

	private:
		int shownFrame_ = 0;
		cocos2d::RefPtr<cocos2d::backend::ProgramState> warningProgram_;

		void showProgress(double progress, bool burningSoon);
	};
}

#endif
