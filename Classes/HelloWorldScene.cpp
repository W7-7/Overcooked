/****************************************************************************
 Copyright (c) 2017-2018 Xiamen Yaji Software Co., Ltd.
 
 http://www.cocos2d-x.org
 
 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:
 
 The above copyright notice and this permission notice shall be included in
 all copies or substantial portions of the Software.
 
 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.
 ****************************************************************************/

#include "HelloWorldScene.h"
#include "Recipe.h"
#include "Order.h"
#include "PlateDelivery.h"
#include "Player/Player.h"
#include <string>
#include <memory>
USING_NS_CC;

Scene* HelloWorld::createScene() {
    return HelloWorld::create();
}

// Print useful error message instead of segfaulting when files are not there.
static void problemLoading(const char* filename) {
    printf("Error while loading: %s\n", filename);
    printf(
        "Depending on how you compiled you might have to add 'Resources/' in front of filenames in HelloWorldScene.cpp\n");
}

// on "init" you need to initialize your instance
bool HelloWorld::init() {
    //////////////////////////////
    // 1. super init first
    if (!Scene::init()) {
        return false;
    }

    auto visibleSize = Director::getInstance()->getVisibleSize();
    Vec2 origin = Director::getInstance()->getVisibleOrigin();

    /////////////////////////////
    // 2. add a menu item with "X" image, which is clicked to quit the program
    //    you may modify it.

    // add a "close" icon to exit the progress. it's an autorelease object
    auto closeItem = MenuItemImage::create("CloseNormal.png", "CloseSelected.png",
                                           CC_CALLBACK_1(HelloWorld::menuCloseCallback, this));

    if (closeItem == nullptr || closeItem->getContentSize().width <= 0 ||
        closeItem->getContentSize().height <= 0) {
        problemLoading("'CloseNormal.png' and 'CloseSelected.png'");
    } else {
        float x = origin.x + visibleSize.width - closeItem->getContentSize().width / 2;
        float y = origin.y + closeItem->getContentSize().height / 2;
        closeItem->setPosition(Vec2(x, y));
    }

    // create menu, it's an autorelease object
    auto menu = Menu::create(closeItem, NULL);
    menu->setPosition(Vec2::ZERO);
    this->addChild(menu, 1);

    /////////////////////////////
    // 3. add your codes below...

    // add a label shows "Hello World"
    // create and initialize a label

    auto label = Label::createWithTTF("Hello World", "fonts/Marker Felt.ttf", 24);
    if (label == nullptr) {
        problemLoading("'fonts/Marker Felt.ttf'");
    } else {
        // position the label on the center of the screen
        label->setAnchorPoint(cocos2d::Vec2(0.5f, 1.0f));
        label->setPosition(cocos2d::Vec2(origin.x + visibleSize.width / 2.0f,
                                         origin.y + visibleSize.height - 12.0f));

        // add the label as a child to this layer
        this->addChild(label, 1);
    }

    // add "HelloWorld" splash screen"
    auto sprite = Sprite::create("HelloWorld.png");
    if (sprite == nullptr) {
        problemLoading("'HelloWorld.png'");
    } else {
        // position the sprite on the center of the screen
        sprite->setPosition(
            Vec2(visibleSize.width / 2 + origin.x, visibleSize.height / 2 + origin.y));

        // add the sprite as a child to this layer
        this->addChild(sprite, 0);
        sprite->setVisible(false);
    }
    using namespace restaurant;

    const Ingredient lettuce{IngredientType::Lettuce, true, HeatState::Unheated};
    const Ingredient tomato{IngredientType::Tomato, true, HeatState::Unheated};
    const Ingredient cookedTomato{IngredientType::Tomato, true, HeatState::Cooked};

    const bool passed = isVegetableSalad({lettuce, tomato}) &&
                        isVegetableSalad({tomato, lettuce}) && !isVegetableSalad({lettuce}) &&
                        !isVegetableSalad({lettuce, tomato, tomato}) &&
                        !isVegetableSalad({lettuce, cookedTomato});

    const Ingredient cookedMeat{IngredientType::Meat, false, HeatState::Cooked};
    const Ingredient rawMeat{IngredientType::Meat, false, HeatState::Unheated};
    const Ingredient burntMeat{IngredientType::Meat, false, HeatState::Burnt};

    const bool meatTestsPassed =
        isPanFriedMeat({cookedMeat}) && !isPanFriedMeat({rawMeat}) && !isPanFriedMeat({burntMeat});

    const Ingredient unchoppedCookedTomato{IngredientType::Tomato, false, HeatState::Cooked};

    const bool platterTestsPassed = isTomatoMeatPlatter({cookedTomato, cookedMeat}) &&
                                    isTomatoMeatPlatter({cookedMeat, cookedTomato}) &&
                                    !isTomatoMeatPlatter({tomato, cookedMeat}) &&
                                    !isTomatoMeatPlatter({unchoppedCookedTomato, cookedMeat}) &&
                                    !isTomatoMeatPlatter({cookedTomato, burntMeat});

    restaurant::Order order;
    const bool wrongPlateRejected = order.deliver({lettuce}) == 0;
    const bool correctPlateScored = order.deliver({lettuce, tomato}) == 60;
    const bool repeatDeliveryRejected = order.deliver({lettuce, tomato}) == 0;

    restaurant::Order firstOrder(1);
    restaurant::Order secondOrder(2);
    firstOrder.tickOneSecond();
    secondOrder.tickOneSecond();
    const bool expiredOrderRejected = firstOrder.deliver({lettuce, tomato}) == 0;
    const bool activeOrderScored = secondOrder.deliver({lettuce, tomato}) == 60;

    restaurant::OrderQueue saladQueue;
    saladQueue.addOrder();
    saladQueue.addOrder();
    const int firstSalad = saladQueue.deliver({lettuce, tomato});
    const int secondSalad = saladQueue.deliver({lettuce, tomato});
    const int thirdSalad = saladQueue.deliver({lettuce, tomato});

    restaurant::OrderQueue mixedQueue;
    mixedQueue.addOrder(60, restaurant::Dish::PanFriedMeat);
    mixedQueue.addOrder(60, restaurant::Dish::TomatoMeatPlatter);
    const int unmatchedSalad = mixedQueue.deliver({lettuce, tomato});
    const int platter = mixedQueue.deliver({cookedTomato, cookedMeat});
    const int meat = mixedQueue.deliver({cookedMeat});
    const int repeatMeat = mixedQueue.deliver({cookedMeat});

    restaurant::OrderQueue timedQueue;
    timedQueue.addOrder(1);
    timedQueue.addOrder(2);
    timedQueue.tickOneSecond();

    const int timedDelivery = timedQueue.deliver({lettuce, tomato});
    const int repeatTimedDelivery = timedQueue.deliver({lettuce, tomato});
    const bool queueTimeoutTestsPassed = timedDelivery == 60 && repeatTimedDelivery == 0;

    restaurant::OrderQueue limitedQueue;
    limitedQueue.addOrder(1);
    limitedQueue.addOrder(10, restaurant::Dish::PanFriedMeat);

    const bool fullQueueRejected =
        !limitedQueue.tryAddOrder(2, 10, restaurant::Dish::TomatoMeatPlatter);

    limitedQueue.tickOneSecond();

    const bool expiredOrderFreedSlot =
        limitedQueue.tryAddOrder(2, 10, restaurant::Dish::TomatoMeatPlatter);

    const bool orderLimitTestsPassed = fullQueueRejected && expiredOrderFreedSlot;
    restaurant::OrderQueue plateTestOrders;
    plateTestOrders.addOrder();

    kitchen::Plate testPlate;
    auto testLettuce = std::make_unique<kitchen::Food>(kitchen::FoodType::Lettuce);
    auto testTomato = std::make_unique<kitchen::Food>(kitchen::FoodType::Tomato);

    const bool lettuceAdded = testLettuce->tryCut() && testPlate.tryAdd(testLettuce);
    const auto failedDelivery = restaurant::submitKitchenPlate(plateTestOrders, testPlate);
    const bool failedPlateKept =
        failedDelivery.status == restaurant::DeliveryStatus::InvalidRecipe &&
        failedDelivery.points == 0 && testPlate.size() == 1;

    const bool tomatoAdded = testTomato->tryCut() && testPlate.tryAdd(testTomato);
    const auto successfulDelivery = restaurant::submitKitchenPlate(plateTestOrders, testPlate);
    const bool successfulPlateCleared =
        successfulDelivery.status == restaurant::DeliveryStatus::Served &&
        successfulDelivery.points == 60 && testPlate.size() == 0;

    const bool plateTestPassed =
        lettuceAdded && failedPlateKept && tomatoAdded && successfulPlateCleared;
    const bool orderTestsPassed =
        plateTestPassed && wrongPlateRejected && correctPlateScored && repeatDeliveryRejected &&
        expiredOrderRejected && activeOrderScored && firstSalad == 60 && secondSalad == 60 &&
        thirdSalad == 0 && unmatchedSalad == 0 && platter == 100 && meat == 50 && repeatMeat == 0 &&
        queueTimeoutTestsPassed && orderLimitTestsPassed;

    if (label != nullptr) {
        if (!passed) {
            label->setString("Salad tests failed");
        } else if (!meatTestsPassed) {
            label->setString("Meat tests failed");
        } else {
            if (!platterTestsPassed) {
                label->setString("Platter tests failed");
            } else {
                if (orderTestsPassed) {
                    static int demoLevel = 1;
                    const bool isLevelTwo = demoLevel == 2;

                    const int roundDuration = 180;
                    const int targetScore = isLevelTwo ? 450 : 300;
                    const int spawnInterval = isLevelTwo ? 15 : 20;
                    const int orderLifetime = 60;
                    const std::size_t maxActiveOrders = isLevelTwo ? 3 : 2;
                    restaurant::OrderQueue demoQueue;
                    demoQueue.addOrder(orderLifetime, restaurant::Dish::Salad);
                    demoQueue.addOrder(orderLifetime, restaurant::Dish::PanFriedMeat);
                    if (isLevelTwo) {
                        demoQueue.addOrder(orderLifetime, restaurant::Dish::TomatoMeatPlatter);
                    }

                    label->setString(
                        isLevelTwo
                            ? "Round: 180s | Score: 0 / 450\nSalad: 60s | Meat: 60s | Platter: 60s"
                            : "Round: 180s | Score: 0 / 300\nSalad: 60s | Meat: 60s");

                    struct RoundDemo {
                        restaurant::OrderQueue orders;
                        int score = 0;
                        int deliveredCount = 0;
                        int expiredCount = 0;
                        bool finished = false;
                        bool paused = false;
                        std::string feedback = "1: Salad | 2: Meat | 3: Platter";
                    };

                    auto round = std::make_shared<RoundDemo>();
                    round->orders = demoQueue;

                    int elapsedSeconds = 0;
                    std::size_t nextDish = isLevelTwo ? 0 : 2;

                    this->schedule(
                        [this, label, round, elapsedSeconds, nextDish, roundDuration, targetScore,
                         spawnInterval, maxActiveOrders, orderLifetime](float) mutable {
                            if (round->paused) {
                                label->setString("Paused\nPress P to resume");
                                return;
                            }
                            auto& demoQueue = round->orders;
                            const restaurant::Dish rotation[] = {
                                restaurant::Dish::Salad, restaurant::Dish::PanFriedMeat,
                                restaurant::Dish::TomatoMeatPlatter};

                            const int newlyExpired = demoQueue.tickOneSecond();
                            round->expiredCount += newlyExpired;
                            if (newlyExpired > 0) {
                                round->feedback =
                                    "Order timed out: " + std::to_string(newlyExpired);
                            }
                            ++elapsedSeconds;

                            if (elapsedSeconds >= roundDuration) {
                                round->finished = true;
                                label->setString(
                                    "Round over\nScore: " + std::to_string(round->score) +
                                    (round->score >= targetScore ? " | Passed" : " | Not passed") +
                                    "\nDelivered: " + std::to_string(round->deliveredCount) +
                                    " | Timed out: " + std::to_string(round->expiredCount) +
                                    "\nPress R to restart");
                                this->unschedule("demo-order-countdown");
                                return;
                            }

                            if (elapsedSeconds % spawnInterval == 0 &&
                                demoQueue.tryAddOrder(maxActiveOrders, orderLifetime,
                                                      rotation[nextDish])) {
                                nextDish = (nextDish + 1) % 3;
                            }

                            std::string orderText;
                            for (const auto& order : demoQueue.orders()) {
                                if (!order.isActive()) {
                                    continue;
                                }

                                if (!orderText.empty()) {
                                    orderText += "\n";
                                }

                                switch (order.dish()) {
                                    case restaurant::Dish::Salad:
                                        orderText += "Salad: cut lettuce + cut tomato, ";
                                        break;
                                    case restaurant::Dish::PanFriedMeat:
                                        orderText += "Meat: cook meat, ";
                                        break;
                                    case restaurant::Dish::TomatoMeatPlatter:
                                        orderText +=
                                            "Platter: cut then cook tomato + cooked meat, ";
                                        break;
                                }

                                orderText += std::to_string(order.remainingSeconds()) + "s";
                            }

                            const int roundSecondsLeft = roundDuration - elapsedSeconds;
                            const std::string roundText =
                                "Round: " + std::to_string(roundSecondsLeft) +
                                "s | Score: " + std::to_string(round->score) + " / " +
                                std::to_string(targetScore);

                            label->setString(
                                roundText + "\n" +
                                (orderText.empty() ? "Waiting for orders" : orderText) + "\n" +
                                round->feedback);
                        },
                        1.0f, "demo-order-countdown");
                    auto keyboard = cocos2d::EventListenerKeyboard::create();
                    keyboard->onKeyReleased = [round, lettuce, tomato, cookedTomato, cookedMeat,
                                               burntMeat](cocos2d::EventKeyboard::KeyCode key,
                                                          cocos2d::Event*) {
                        using KeyCode = cocos2d::EventKeyboard::KeyCode;

                        if (key == KeyCode::KEY_7 || key == KeyCode::KEY_8) {
                            demoLevel = key == KeyCode::KEY_8 ? 2 : 1;
                            cocos2d::Director::getInstance()->replaceScene(
                                HelloWorld::createScene());
                            return;
                        }

                        if (key == KeyCode::KEY_R) {
                            cocos2d::Director::getInstance()->replaceScene(
                                HelloWorld::createScene());
                            return;
                        }
                        if (round->finished) {
                            return;
                        }

                        if (key == KeyCode::KEY_P) {
                            round->paused = !round->paused;
                            return;
                        }

                        if (round->paused) {
                            return;
                        }

                        std::vector<restaurant::Ingredient> plate;
                        switch (key) {
                            case KeyCode::KEY_1:
                            case KeyCode::KEY_SPACE:
                                plate = {lettuce, tomato};
                                break;
                            case KeyCode::KEY_2:
                                plate = {cookedMeat};
                                break;
                            case KeyCode::KEY_3:
                                plate = {cookedTomato, cookedMeat};
                                break;
                            case KeyCode::KEY_4:
                                plate = {lettuce};  // 模拟一盘缺番茄的沙拉
                                break;
                            case KeyCode::KEY_5:
                                plate = {burntMeat};
                                break;
                            default:
                                return;
                        }

                        const auto result = round->orders.submitPlate(plate);
                        switch (result.status) {
                            case restaurant::DeliveryStatus::Served:
                                round->score += result.points;
                                ++round->deliveredCount;
                                round->feedback = "Served: +" + std::to_string(result.points);
                                break;
                            case restaurant::DeliveryStatus::BurntFood:
                                round->feedback = "Cannot serve burnt food";
                                break;
                            case restaurant::DeliveryStatus::InvalidRecipe:
                                round->feedback = "Plate does not match a recipe";
                                break;
                            case restaurant::DeliveryStatus::NoActiveOrder:
                                round->feedback = "No matching active order";
                                break;
                        }
                    };

                    this->getEventDispatcher()->addEventListenerWithSceneGraphPriority(keyboard,
                                                                                       this);
                }
            }
        }
    }
    // 创建玩家
    auto player = Player::create();

    if (player == nullptr) {
        return false;
    }

    // 设置玩家初始位置为屏幕中心
    player->setPosition(Vec2(origin.x + visibleSize.width / 2, origin.y + visibleSize.height / 2));

    // 把玩家加入当前场景
    this->addChild(player, 2);
    return true;
}

void HelloWorld::menuCloseCallback(Ref* pSender) {
    //Close the cocos2d-x game scene and quit the application
    Director::getInstance()->end();

    /*To navigate back to native iOS screen(if present) without quitting the application  ,do not use Director::getInstance()->end() as given above,instead trigger a custom event created in RootViewController.mm as below*/

    //EventCustom customEndEvent("game_scene_close_event");
    //_eventDispatcher->dispatchEvent(&customEndEvent);
}
