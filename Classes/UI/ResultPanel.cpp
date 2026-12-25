#include "ResultPanel.h"

USING_NS_CC;

namespace {
    constexpr int kResultLayer = 2000;
}

void ResultPanel::show(Node& parent, bool success, const Vec2& origin, const Size& size) {
    const char* path =
        success ? "KitchenArt/UI/result_success.png" : "KitchenArt/UI/result_failure.png";
    auto* texture = Director::getInstance()->getTextureCache()->addImage(path);
    if (!texture) {
        CCLOG("Cannot load result image: %s", path);
        return;
    }

    const Size imageSize = texture->getContentSize();
    if (imageSize.width <= 0.0f || imageSize.height <= 0.0f) {
        CCLOG("Invalid result image size: %s", path);
        return;
    }

    if (!overlay_) {
        overlay_ = Sprite::createWithTexture(texture);
        if (!overlay_) {
            CCLOG("Cannot create result overlay: %s", path);
            return;
        }
        texture->setAliasTexParameters();
        overlay_->setAnchorPoint(Vec2::ZERO);
        parent.addChild(overlay_, kResultLayer);
    } else {
        overlay_->setTexture(texture);
        overlay_->setTextureRect(Rect(0, 0, imageSize.width, imageSize.height));
    }

    overlay_->setPosition(origin);
    overlay_->setScaleX(size.width / imageSize.width);
    overlay_->setScaleY(size.height / imageSize.height);
    overlay_->setVisible(true);
}

void ResultPanel::hide() {
    if (overlay_) {
        overlay_->setVisible(false);
    }
}
