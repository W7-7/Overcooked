#pragma once

#include "cocos2d.h"

#include <cstring>
#include <unordered_set>

namespace gameart {
    //订单卡会反复刷新，同一张坏图只检查一次，换回资源后重启游戏再加载
    inline cocos2d::Texture2D* load(const std::string& path, int width, int height) {
        static std::unordered_set<std::string> failed;
        if (failed.count(path)) {
            return nullptr;
        }

        auto fail = [&](const char* reason) -> cocos2d::Texture2D* {
            failed.insert(path);
            cocos2d::log("Image %s: %s", reason, path.c_str());
            return nullptr;
        };

        auto cache = cocos2d::Director::getInstance()->getTextureCache();
        if (auto texture = cache->getTextureForKey(path)) {
            return texture;
        }

        auto files = cocos2d::FileUtils::getInstance();
        if (!files->isFileExist(path)) {
            return fail("missing");
        }

        //先检查文件头和结束块，避免把空文件或截断的图片交给解码器
        auto data = files->getDataFromFile(path);
        auto bytes = data.getBytes();
        auto size = data.getSize();
        if (size < 45 || std::memcmp(bytes, "\x89PNG\r\n\x1a\n", 8) ||
            std::memcmp(bytes + size - 8, "IEND\xae\x42\x60\x82", 8)) {
            return fail("invalid PNG");
        }

        cocos2d::Image image;
        if (!image.initWithImageData(bytes, size) || !image.getData()) {
            return fail("decode failed");
        }

        //角色和火焰都要按固定位置截取动画帧
        if (image.getWidth() < width || image.getHeight() < height) {
            return fail("too small");
        }

        auto texture = cache->addImage(&image, files->fullPathForFilename(path));
        return texture ? texture : fail("upload failed");
    }
}
