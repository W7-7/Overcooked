#include "StationProgressBar.h"
#include "ResourcePaths.h"

#include "ManualStation.h"
#include "Stove.h"

#include "GameTexture.h"

#include <algorithm>

namespace kitchen {
    namespace {
        const int kLastProgressFrame = 8;  //0为空条，8为满条
    }

    bool StationProgressBar::init() {
        auto texture = gameart::load(kitchenart::progress(0), 16, 16);
        if (texture) {
            if (!Sprite::initWithTexture(texture)) {
                return false;
            }
            texture->setAliasTexParameters();
        } else {
            if (!Sprite::init()) {
                return false;
            }
            setContentSize(cocos2d::Size(16, 16));
            drawProgress_ = true;
        }

        heatBar_ = cocos2d::DrawNode::create();
        addChild(heatBar_);
        setVisible(false);
        return true;
    }

    void StationProgressBar::refresh(const ManualStation& station) {
        //三个手动工位共用进度条，各自计算这一份物品的加工进度
        if (!station.showProgress()) {
            setVisible(false);
            return;
        }

        showProgress(station.progress());
    }

    void StationProgressBar::refresh(const Stove& stove, bool fireEnabled) {
        using namespace cocos2d;
        const auto state = stove.state();
        if (state == StoveState::Empty || state == StoveState::OnFire ||
            state == StoveState::Extinguished) {
            setVisible(false);
            return;
        }

        const bool red = state == StoveState::Burnt;
        if (red && !fireEnabled) {
            setVisible(false);
            return;
        }

        const bool yellow = state == StoveState::Cooked;
        const double seconds = stove.fireTime();

        //烧焦后改用灶台的起火计时，红条填满时正好起火
        const double ratio = red ? seconds / Stove::kFireDelay : stove.progress();

        //最后两秒加快红条闪烁
        const bool dim = red && static_cast<int>(seconds * (seconds < 3 ? 4 : 8)) % 2;
        const Color4F fill = red      ? (dim ? Color4F(.65, .04, .16, 1) : Color4F(1, .08, .17, 1))
                             : yellow ? Color4F(1, .76, .04, 1)
                                      : Color4F(.17, .79, .07, 1);

        drawBar(ratio, fill, red);
    }

    void StationProgressBar::drawBar(double ratio, const cocos2d::Color4F& fill, bool red) {
        using namespace cocos2d;

        //只隐藏原来的绿色贴图，保留子节点绘制的进度条
        setOpacity(0);
        setCascadeOpacityEnabled(false);
        heatBar_->setOpacity(255);

        heatBar_->clear();
        heatBar_->drawSolidRect({0, 6}, {16, 10}, Color4F(.14, .07, .17, 1));
        heatBar_->drawSolidRect({.5f, 6.5f}, {15.5f, 9.5f},
                                red ? Color4F(.42, .10, .17, 1) : Color4F(.25, .19, .28, 1));

        //边框内可填充的宽度是15像素
        const float end = .5f + 15.f * static_cast<float>(ratio);
        if (end > .5f) {
            heatBar_->drawSolidRect({.5f, 6.5f}, {end, 9.5f}, fill);
            heatBar_->drawSolidRect({.5f, 8.5f}, {end, 9.5f}, Color4F(1, 1, 1, .32f));
        }

        setVisible(true);
    }

    void StationProgressBar::showProgress(double progress) {
        //取最接近的进度帧，例如0.5显示第4张。
        const double ratio = std::max(0.0, std::min(1.0, progress));
        const int frame = static_cast<int>(ratio * kLastProgressFrame + 0.5);
        if (!drawProgress_ && frame != shownFrame_) {
            const auto path = kitchenart::progress(frame);
            auto texture = gameart::load(path, 16, 16);
            if (texture) {
                texture->setAliasTexParameters();
                setTexture(texture);
                shownFrame_ = frame;
            } else {
                drawProgress_ = true;
            }
        }

        //中途缺帧也从当前进度接着画，工位计时不变
        if (drawProgress_) {
            drawBar(ratio, cocos2d::Color4F(.17f, .79f, .07f, 1), false);
            return;
        }

        setVisible(true);
    }
}
