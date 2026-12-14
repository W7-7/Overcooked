#include "StationProgressBar.h"

#include "CuttingStation.h"
#include "Stove.h"

#include "renderer/ccShaders.h"

#include <algorithm>

namespace kitchen {
	namespace {
		const int LastProgressFrame = 8;//0为空条，8为满条

		//将绿色填充转成橙色，边框变暖，空条时也能看出已经变熟。
		const char* WarningFragment = R"(
#ifdef GL_ES
precision mediump float;
varying lowp vec4 v_fragmentColor;
varying mediump vec2 v_texCoord;
#else
varying vec4 v_fragmentColor;
varying vec2 v_texCoord;
#endif
uniform sampler2D u_texture;

void main() {
	vec4 pixel = texture2D(u_texture, v_texCoord);
	if (pixel.g > pixel.r && pixel.g > pixel.b) {
		pixel.rgb = vec3(min(1.0, pixel.g * 1.15 + 0.05), pixel.g * 0.55 + pixel.r * 0.15, pixel.b * 0.3);
	} else {
		pixel.rgb *= vec3(1.7, 0.9, 0.55);
	}
	gl_FragColor = pixel * v_fragmentColor;
}
)";
	}

	bool StationProgressBar::init() {
		if (!Sprite::initWithFile("KitchenArt/UI/progress_0.png")) {
			return false;
		}

		getTexture()->setAliasTexParameters();
		setVisible(false);
		return true;
	}

	void StationProgressBar::refresh(const CuttingStation& station) {
		//切配还没开始或已经完成时，让台面贴图显示物品状态。
		if (!station.isCutting() && !station.isPaused()) {
			setVisible(false);
			return;
		}

		showProgress(station.progress(), false);
	}

	void StationProgressBar::refresh(const Stove& stove) {
		const Food* food = stove.food();
		if (food == nullptr || food->heatState() == HeatState::Burnt) {
			setVisible(false);
			return;
		}

		//变熟时进度会重新从0开始，橙色提示现在正在接近烧焦。
		showProgress(stove.progress(), food->heatState() == HeatState::Cooked);
	}

	void StationProgressBar::showProgress(double progress, bool burningSoon) {
		//取最接近的进度帧，例如0.5显示第4张。
		const double ratio = std::max(0.0, std::min(1.0, progress));
		const int frame = static_cast<int>(ratio * LastProgressFrame + 0.5);
		if (frame != shownFrame_) {
			const auto path = cocos2d::StringUtils::format("KitchenArt/UI/progress_%d.png", frame);
			auto texture = cocos2d::Director::getInstance()->getTextureCache()->addImage(path);
			if (texture == nullptr) {
				setVisible(false);
				return;
			}

			texture->setAliasTexParameters();
			setTexture(texture);
			shownFrame_ = frame;
		}

		if (burningSoon) {
			//换贴图时 Cocos 会恢复默认着色器，所以需要重新使用警示色。
			if (warningProgram_ == nullptr) {
				updateShaders(cocos2d::positionTextureColor_vert, WarningFragment);
				warningProgram_ = getProgramState();
			} else if (getProgramState() != warningProgram_.get()) {
				setProgramState(warningProgram_.get());
			}
		} else if (getProgramState() == warningProgram_.get()) {
			setProgramState(cocos2d::backend::ProgramType::POSITION_TEXTURE_COLOR);
		}

		setVisible(true);
	}
}
