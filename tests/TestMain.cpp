#include "TestFramework.h"
#include "Map/LevelConfig.h"
#include "Player/InteractionManager.h"
#include <cstring>
#include "Kitchen/IngredientSource.h"
#include "Kitchen/CuttingStation.h"
#include "Kitchen/Stove.h"
#include "Kitchen/PlateCycle.h"
#include "Kitchen/PackingStation.h"
#include "Kitchen/TrashBin.h"
#include "Kitchen/Worktop.h"
#include "PlateDelivery.h"
#include <limits>
#include <memory>
#include <type_traits>
#include <utility>

using namespace kitchen;
namespace r = restaurant;
using F = std::unique_ptr<Food>;
using P = std::unique_ptr<Plate>;

static F raw(FoodType type = FoodType::Tomato) {
    return std::make_unique<Food>(type);
}
static F chopped(FoodType type = FoodType::Tomato) {
    auto f = raw(type); CHECK(f->tryCut()); return f;
}
static F cooked() {
    auto f = raw(FoodType::Meat); CHECK(f->tryCook()); return f;
}
static F burnt() {
    auto f = cooked(); CHECK(f->tryBurn()); return f;
}
static void add(Plate& p, F f) { CHECK(p.tryAdd(f)); CHECK(!f); }
static P meatPlate() {
    auto p = std::make_unique<Plate>(); add(*p, cooked()); return p;
}
static void fill(Plate& p, int n) {
    for (int i = 0; i < n; ++i) add(p, chopped());
}
static DirtyStack returned(PlateCycle& c, int n) {
    F f; P p;
    for (int i = 0; i < n; ++i) {
        CHECK(c.clean.tryTake(f,p)); c.dining.served(p); CHECK(!p);
    }
    c.update(8);
    DirtyStack stack;
    CHECK(c.returns.collect(stack)); return stack;
}

#define CASE(s,n,...) t.add(#s,#n, [] { __VA_ARGS__ });

static void foodTests(TestRunner& t) {
    CASE(Food, InitialState, auto f=raw(); CHECK(!f->isCut()); CHECK(f->heatState()==HeatState::Unheated);)
    CASE(Food, LettuceCannotHeat, auto f=chopped(FoodType::Lettuce); CHECK(!f->tryCook());)
    CASE(Food, TomatoRequiresCutting, auto f=raw(); CHECK(!f->tryCook()); CHECK(f->tryCut()); CHECK(f->tryCook());)
    CASE(Food, MeatCannotCut, auto f=raw(FoodType::Meat); CHECK(!f->tryCut()); CHECK(f->tryCook());)
    CASE(Food, NoRepeatedProcessing, auto f=chopped(); CHECK(!f->tryCut()); CHECK(f->tryCook()); CHECK(!f->tryCook()); CHECK(!f->canCut());)
    CASE(Food, BurnTransition, auto f=raw(FoodType::Meat); CHECK(!f->tryBurn()); CHECK(f->tryCook()); CHECK(f->tryBurn()); CHECK(!f->tryBurn()); CHECK(!f->tryCook());)
    CASE(Food, SourceRequiresEmptyHands, IngredientSource s(FoodType::Lettuce); F f; P p; CHECK(s.tryTake(f,p)); auto* id=f.get(); CHECK(f->type()==FoodType::Lettuce); CHECK(!s.tryTake(f,p)); CHECK(f.get()==id); f.reset(); p=std::make_unique<Plate>(); CHECK(!s.tryTake(f,p));)
    CASE(Food, SourceCreatesDistinctItems, IngredientSource s(FoodType::Meat); F a,b; P p; CHECK(s.tryTake(a,p)); CHECK(s.tryTake(b,p)); CHECK(a.get()!=b.get());)
}

static void plateTests(TestRunner& t) {
    CASE(Plate, NoCopy, CHECK(!std::is_copy_constructible<Plate>::value); CHECK(!std::is_copy_assignable<Plate>::value); CHECK(std::is_move_constructible<Plate>::value);)
    CASE(Plate, RawFoodRejected, Plate p; auto f=raw(); auto* id=f.get(); CHECK(!p.tryAdd(f)); CHECK(f.get()==id); CHECK(p.size()==0);)
    CASE(Plate, AddMovesOriginal, Plate p; auto f=chopped(); auto* id=f.get(); CHECK(p.tryAdd(f)); CHECK(!f); CHECK(&p.foodAt(0)==id);)
    CASE(Plate, CapacityBoundary, Plate p; fill(p,4); auto f=chopped(); auto* id=f.get(); CHECK(!p.tryAdd(f)); CHECK(p.size()==4); CHECK(f.get()==id);)
    CASE(Plate, BurntCannotMix, Plate p; add(p,burnt()); auto f=chopped(); CHECK(!p.tryAdd(f)); CHECK(f&&p.size()==1); Plate q; add(q,chopped()); auto b=burnt(); CHECK(!q.tryAdd(b)); CHECK(b&&q.size()==1);)
    CASE(Plate, MergePreservesIdentity, Plate a,b; auto f=chopped(); auto* id=f.get(); CHECK(b.tryAdd(f)); fill(a,1); CHECK(a.tryMergeFrom(b)); CHECK(a.size()==2&&b.size()==0); CHECK(&a.foodAt(1)==id);)
    CASE(Plate, OverflowMergeAtomic, Plate a,b; fill(a,3); fill(b,2); auto* id=&b.foodAt(0); CHECK(!a.tryMergeFrom(b)); CHECK(a.size()==3&&b.size()==2); CHECK(&b.foodAt(0)==id);)
    CASE(Plate, SelfAndEmptyMergeRejected, Plate a,b; fill(a,1); CHECK(!a.tryMergeFrom(a)); CHECK(!a.tryMergeFrom(b)); CHECK(a.size()==1);)
    CASE(Plate, BurntMergeRejected, Plate a,b; add(b,burnt()); CHECK(!a.tryMergeFrom(b)); CHECK(!b.tryMergeFrom(a)); fill(a,1); CHECK(!b.tryMergeFrom(a)); CHECK(a.size()==1&&b.size()==1);)
    CASE(Plate, HeatingSelectsEligibleFood, Plate p; add(p,chopped(FoodType::Lettuce)); auto f=chopped(); auto* id=f.get(); CHECK(p.tryAdd(f)); F pot; CHECK(p.tryTakeForHeating(pot)); CHECK(pot.get()==id); CHECK(p.size()==1&&p.foodAt(0).type()==FoodType::Lettuce); CHECK(!p.tryTakeForHeating(pot)); pot.reset(); CHECK(!p.tryTakeForHeating(pot));)
    CASE(Plate, ClearKeepsPlate, auto p=meatPlate(); auto* id=p.get(); p->clear(); CHECK(p.get()==id&&p->size()==0&&!p->dirty());)
}

static void cuttingTests(TestRunner& t) {
    CASE(Cutting, EmptyAndInvalidFood, CuttingStation s; CHECK(!s.tryStartCutting(1,true)); auto f=raw(FoodType::Meat); CHECK(!s.tryPlace(f)); CHECK(f);)
    CASE(Cutting, InvalidOperatorAndBusyHands, CuttingStation s; auto f=raw(); CHECK(s.tryPlace(f)); CHECK(!s.tryStartCutting(0,true)); CHECK(!s.tryStartCutting(1,false)); CHECK(s.operatorId()==0);)
    CASE(Cutting, ExclusiveAndWrongPlayerPause, CuttingStation s; auto f=raw(); CHECK(s.tryPlace(f)); CHECK(s.tryStartCutting(1,true)); CHECK(!s.tryStartCutting(2,true)); CHECK(!s.pauseCutting(2)); CHECK(s.operatorId()==1);)
    CASE(Cutting, TwoSecondBoundary, CuttingStation s; auto f=raw(); auto* id=f.get(); CHECK(s.tryPlace(f)); CHECK(s.tryStartCutting(true)); s.update(1.75); CHECK(!s.tryTake(f)); NEAR(s.progress(),0.875); s.update(.25); CHECK(s.operatorId()==0); CHECK(s.tryTake(f)); CHECK(f.get()==id&&f->isCut());)
    CASE(Cutting, PauseAndHandoff, CuttingStation s; auto f=raw(); CHECK(s.tryPlace(f)); CHECK(s.tryStartCutting(1,true)); s.update(.75); CHECK(s.pauseCutting(1)); CHECK(s.isPaused()); s.update(99); NEAR(s.progress(),.375); CHECK(s.tryStartCutting(2,true)); s.update(1.25); CHECK(s.food()->isCut()); CHECK(!s.isWorking());)
    CASE(Cutting, IndependentStations, CuttingStation a,b; auto f=raw(),g=raw(FoodType::Lettuce); CHECK(a.tryPlace(f)); CHECK(b.tryPlace(g)); CHECK(a.tryStartCutting(1,true)); CHECK(b.tryStartCutting(2,true)); a.update(1); b.update(.5); CHECK(a.pauseCutting(1)); b.update(1.5); CHECK(b.food()->isCut()); NEAR(a.progress(),.5);)
    CASE(Cutting, RejectInvalidDelta, CuttingStation s; auto f=raw(); CHECK(s.tryPlace(f)); CHECK(s.tryStartCutting(true)); s.update(-1); s.update(0); s.update(std::numeric_limits<double>::infinity()); s.update(std::numeric_limits<double>::quiet_NaN()); NEAR(s.progress(),0); CHECK(s.isCutting());)
    CASE(Cutting, DirectPlating, CuttingStation s; auto f=chopped(); auto* id=f.get(); CHECK(s.tryPlace(f)); CHECK(!s.tryStartCutting(true)); auto p=std::make_unique<Plate>(); CHECK(s.tryPlate(p)); CHECK(!s.food()); CHECK(&p->foodAt(0)==id);)
    CASE(Cutting, FullPlateLeavesFood, CuttingStation s; auto f=chopped(); auto* id=f.get(); CHECK(s.tryPlace(f)); auto p=std::make_unique<Plate>(); fill(*p,4); CHECK(!s.tryPlate(p)); CHECK(s.food()==id&&p->size()==4);)
}

static void stoveTests(TestRunner& t) {
    CASE(Stove, RejectInvalidAndOccupied, Stove s; auto f=raw(); CHECK(!s.tryPlace(f)); auto m=raw(FoodType::Meat); CHECK(s.tryPlace(m)); auto* id=s.food(); auto g=chopped(); CHECK(!s.tryPlace(g)); CHECK(s.food()==id&&g);)
    CASE(Stove, FiveSecondCooking, Stove s; auto f=raw(FoodType::Meat); CHECK(s.tryPlace(f)); s.update(4.75); CHECK(s.food()->heatState()==HeatState::Unheated); auto p=std::make_unique<Plate>(); CHECK(!s.tryPlate(p)); s.update(.25); CHECK(s.food()->heatState()==HeatState::Cooked); NEAR(s.progress(),0);)
    CASE(Stove, FifteenSecondBurn, Stove s; auto f=raw(FoodType::Meat); CHECK(s.tryPlace(f)); s.update(14.75); CHECK(s.food()->heatState()==HeatState::Cooked); s.update(.25); CHECK(s.food()->heatState()==HeatState::Burnt); NEAR(s.progress(),1);)
    CASE(Stove, FireAtTwentySeconds, Stove s; auto f=raw(FoodType::Meat); CHECK(s.tryPlace(f)); s.update(19.75,true); CHECK(!s.isOnFire()); s.update(.25,true); CHECK(s.isOnFire());)
    CASE(Stove, NoFireWhenDisabled, Stove s; auto f=raw(FoodType::Meat); CHECK(s.tryPlace(f)); s.update(100,false); s.update(100,false); CHECK(!s.isOnFire()); CHECK(s.food()->heatState()==HeatState::Burnt);)
    CASE(Stove, ExtinguishDoesNotReignite, Stove s; auto f=raw(FoodType::Meat); CHECK(s.tryPlace(f)); CHECK(!s.tryExtinguish()); s.update(20,true); CHECK(s.tryExtinguish()); CHECK(!s.isOnFire()&&s.extinguished()); s.update(100,true); CHECK(!s.isOnFire()); CHECK(s.food()->heatState()==HeatState::Burnt);)
    CASE(Stove, BurntRemovalKeepsIdentity, Stove s; auto f=raw(FoodType::Meat); auto* id=f.get(); CHECK(s.tryPlace(f)); s.update(15); CHECK(s.tryTakeBurnt(f)); CHECK(f.get()==id&&!s.food());)
    CASE(Stove, SharedCookAndCollect, Stove s; auto p1=raw(FoodType::Meat); auto* id=p1.get(); CHECK(s.tryPlace(p1)); s.update(5); auto p2=std::make_unique<Plate>(); CHECK(s.tryPlate(p2)); CHECK(&p2->foodAt(0)==id&&!s.food());)
    CASE(Stove, PlateToPot, Stove s; auto p=std::make_unique<Plate>(); add(*p,chopped()); auto* id=&p->foodAt(0); CHECK(s.tryPlaceFromPlate(p)); CHECK(s.food()==id&&p->size()==0);)
    CASE(Stove, InvalidDelta, Stove s; auto f=raw(FoodType::Meat); CHECK(s.tryPlace(f)); s.update(-1); s.update(std::numeric_limits<double>::quiet_NaN()); s.update(std::numeric_limits<double>::infinity()); NEAR(s.elapsedSeconds(),0);)
}

static void inventoryTests(TestRunner& t) {
    CASE(Inventory, LimitedRackAndReturn, PlateRack rack(1); F f; P a,b; CHECK(rack.tryTake(f,a)); auto* id=a.get(); CHECK(!rack.tryTake(f,b)); CHECK(rack.available()==0); CHECK(rack.putBack(a)); CHECK(rack.tryTake(f,b)); CHECK(b.get()==id&&rack.available()==0);)
    CASE(Inventory, RackRejectsRawAndFullPlate, PlateRack rack(1); auto f=raw(); P p; CHECK(!rack.tryTake(f,p)); CHECK(f&&rack.available()==1); f.reset(); CHECK(rack.tryTake(f,p)); add(*p,cooked()); CHECK(!rack.putBack(p)); CHECK(p&&rack.available()==0);)
    CASE(Inventory, ReturnAtEightSeconds, PlateCycle c(1); F f; P p; CHECK(c.clean.tryTake(f,p)); auto* id=p.get(); c.dining.served(p); CHECK(!p); c.update(7.75); CHECK(c.dining.pending()==1&&c.returns.returned()==0); c.update(.25); DirtyStack hand; CHECK(c.returns.collect(hand)); CHECK(hand.size()==1&&hand[0].get()==id&&hand[0]->dirty());)
    CASE(Inventory, DirtyPlateCannotBeUsed, PlateCycle c(1); auto hand=returned(c,1); auto f=chopped(); CHECK(!hand[0]->tryAdd(f)); CHECK(!c.clean.putBack(hand[0])); CHECK(f&&hand[0]);)
    CASE(Inventory, DirtyStackTransferIdentity, PlateCycle c(2); auto src=returned(c,2); DirtyStack dst; auto* id=src[0].get(); stackAll(dst,src); CHECK(src.empty()&&dst.size()==2&&dst[0].get()==id); stackAll(dst,dst); CHECK(dst.size()==2);)
    CASE(Inventory, WashThreeSecondBoundary, PlateCycle c(1); auto hand=returned(c,1); auto* id=hand[0].get(); c.sink.load(hand); CHECK(hand.empty()); CHECK(c.sink.start(1,true)); c.update(2.75); CHECK(c.clean.available()==0); c.update(.25); CHECK(c.clean.available()==1&&c.sink.waiting()==0); F f; P p; CHECK(c.clean.tryTake(f,p)); CHECK(p.get()==id&&!p->dirty());)
    CASE(Inventory, WashOperatorHandoff, PlateCycle c(2); auto hand=returned(c,2); c.sink.load(hand); CHECK(!c.sink.start(0,true)); CHECK(!c.sink.start(1,false)); CHECK(c.sink.start(1,true)); CHECK(!c.sink.start(2,true)); CHECK(!c.sink.pause(2)); c.update(1); CHECK(c.sink.pause(1)); c.update(30); NEAR(c.sink.progress(),1.0/3); CHECK(c.sink.start(2,true)); c.update(5); CHECK(c.clean.available()==2&&c.sink.operatorId()==0);)
    CASE(Inventory, WashLargeDeltaConservesCount, PlateCycle c(4); auto hand=returned(c,4); c.sink.load(hand); CHECK(c.sink.start()); c.update(9.5); CHECK(c.clean.available()==3&&c.sink.waiting()==1); NEAR(c.sink.progress(),.5/3); c.update(2.5); CHECK(c.clean.available()==4&&c.sink.waiting()==0);)
    CASE(Inventory, ServedRejectsNonemptyPlate, PlateCycle c(1); F f; P p; CHECK(c.clean.tryTake(f,p)); add(*p,cooked()); c.dining.served(p); CHECK(p&&c.dining.pending()==0);)
    CASE(Inventory, TrashKeepsPlate, TrashBin bin; F f; auto p=meatPlate(); auto* id=p.get(); CHECK(bin.tryDiscard(f,p)); CHECK(p.get()==id&&p->size()==0); CHECK(!bin.tryDiscard(f,p)); p.reset(); f=burnt(); CHECK(bin.tryDiscard(f,p)); CHECK(!f);)
}

static void worktopTests(TestRunner& t) {
    CASE(Worktop, TwoPlayerFoodRelay, Worktop w; auto a=chopped(); auto* id=a.get(); F b; P p,q; CHECK(w.tryInteract(a,p)); CHECK(!a); CHECK(w.tryInteract(b,q)); CHECK(b.get()==id&&!w.food());)
    CASE(Worktop, TwoPlayerPlateRelay, Worktop w; F a,b; auto p=meatPlate(); auto* id=p.get(); P q; CHECK(w.tryInteract(a,p)); CHECK(!p); CHECK(w.tryInteract(b,q)); CHECK(q.get()==id&&q->size()==1);)
    CASE(Worktop, FoodOnPlate, Worktop w; F a; auto p=std::make_unique<Plate>(); CHECK(w.tryInteract(a,p)); auto f=chopped(); CHECK(w.tryInteract(f,p)); CHECK(!f&&w.plate()->size()==1);)
    CASE(Worktop, PlateCollectsFood, Worktop w; auto f=chopped(); P p; CHECK(w.tryInteract(f,p)); p=std::make_unique<Plate>(); CHECK(w.tryInteract(f,p)); CHECK(p->size()==1&&!w.food());)
    CASE(Worktop, MergeIntoHeldPlate, Worktop w; F f; auto p=meatPlate(); CHECK(w.tryInteract(f,p)); p=std::make_unique<Plate>(); add(*p,chopped()); CHECK(w.tryInteract(f,p)); CHECK(p->size()==2&&w.plate()->size()==0);)
    CASE(Worktop, MergeIntoEmptyStationPlate, Worktop w; F f; auto p=std::make_unique<Plate>(); CHECK(w.tryInteract(f,p)); p=meatPlate(); CHECK(w.tryInteract(f,p)); CHECK(p->size()==0&&w.plate()->size()==1);)
    CASE(Worktop, OccupiedRejectsWithoutLoss, Worktop w; auto f=raw(); P p; CHECK(w.tryInteract(f,p)); auto g=chopped(); auto* id=g.get(); CHECK(!w.tryInteract(g,p)); CHECK(g.get()==id&&w.food());)
    CASE(Worktop, DirtyStackBlocksFood, PlateCycle c(2); Worktop w; auto hand=returned(c,2); CHECK(w.transferStack(hand)); CHECK(hand.empty()&&w.stacked()==2); auto f=chopped(); P p; CHECK(!w.tryInteract(f,p)); CHECK(w.transferStack(hand)); CHECK(hand.size()==2&&w.stacked()==0&&f);)
}

static void packingTests(TestRunner& t) {
    CASE(Packing, RejectIncomplete, PackingStation s; auto p=std::make_unique<Plate>(); add(*p,chopped()); CHECK(!s.place(p)); CHECK(p&&p->size()==1);)
    CASE(Packing, ThreeSecondBoundary, PackingStation s; PlateRack rack(0); auto p=meatPlate(); auto* id=p.get(); CHECK(s.place(p)); CHECK(!p); CHECK(s.start(1,true)); CHECK(!s.update(2.75,rack)); CHECK(!s.ready()); CHECK(s.update(.25,rack)); CHECK(s.ready()->dish==r::Dish::PanFriedMeat); CHECK(rack.available()==1); F f; CHECK(rack.tryTake(f,p)); CHECK(p.get()==id&&p->size()==0);)
    CASE(Packing, HandoffAndBoxOwnership, PackingStation s; PlateRack rack(0); auto p=meatPlate(); CHECK(s.place(p)); CHECK(s.start(1,true)); CHECK(!s.start(2,true)); CHECK(!s.update(1,rack)); CHECK(!s.pause(2)); CHECK(s.pause(1)); CHECK(!s.update(50,rack)); CHECK(s.start(2,true)); CHECK(s.update(2,rack)); Box b; auto* id=s.ready(); CHECK(s.take(b)); CHECK(b.get()==id&&!s.ready()); CHECK(!s.take(b));)
}

static std::vector<r::Ingredient> meatRecipe() {
    return {{r::IngredientType::Meat,false,r::HeatState::Cooked}};
}
static std::vector<r::Ingredient> saladRecipe() {
    return {{r::IngredientType::Lettuce,true,r::HeatState::Unheated},
            {r::IngredientType::Tomato,true,r::HeatState::Unheated}};
}
static void orderTests(TestRunner& t) {
    CASE(Orders, SaladOrderIndependent, auto p=saladRecipe(); CHECK(r::isVegetableSalad(p)); std::swap(p[0],p[1]); CHECK(r::isVegetableSalad(p)); p[0].chopped=false; CHECK(!r::isVegetableSalad(p));)
    CASE(Orders, TomatoMeatRecipe, auto p=meatRecipe(); p.push_back({r::IngredientType::Tomato,true,r::HeatState::Cooked}); CHECK(r::isTomatoMeatPlatter(p)); p.back().heat=r::HeatState::Unheated; CHECK(!r::isTomatoMeatPlatter(p));)
    CASE(Orders, TimeoutExactAndOnce, r::OrderQueue q; q.addOrder(1,r::Dish::PanFriedMeat); CHECK(q.tickOneSecond()==1); CHECK(q.tickOneSecond()==0); CHECK(q.remainingSeconds(0)==0); CHECK(q.submitPlate(meatRecipe()).status==r::DeliveryStatus::NoActiveOrder);)
    CASE(Orders, NoDuplicateScore, r::OrderQueue q; q.addOrder(60,r::Dish::PanFriedMeat); auto a=q.submitPlate(meatRecipe()); CHECK(a.status==r::DeliveryStatus::Served&&a.points==50&&a.tip==15); CHECK(q.submitPlate(meatRecipe()).points==0); CHECK(q.tickOneSecond()==0);)
    CASE(Orders, InvalidAndBurnt, r::OrderQueue q; q.addOrder(); CHECK(q.submitPlate({}).status==r::DeliveryStatus::InvalidRecipe); auto p=meatRecipe(); p[0].heat=r::HeatState::Burnt; CHECK(q.submitPlate(p).status==r::DeliveryStatus::BurntFood); CHECK(q.orders()[0].isActive());)
    CASE(Orders, CorrectDeliveryClearsOriginalPlate, r::OrderQueue q; q.addOrder(60,r::Dish::PanFriedMeat); auto p=meatPlate(); CHECK(r::submitKitchenPlate(q,*p).status==r::DeliveryStatus::Served); CHECK(p->size()==0);)
    CASE(Orders, WrongDeliveryPreservesPlate, r::OrderQueue q; q.addOrder(); auto p=meatPlate(); auto* id=&p->foodAt(0); CHECK(r::submitKitchenPlate(q,*p).status==r::DeliveryStatus::NoActiveOrder); CHECK(p->size()==1&&&p->foodAt(0)==id);)
    CASE(Orders, TakeawayTypeAndBonus, r::OrderQueue q; q.addOrder(60,r::Dish::PanFriedMeat,true); CHECK(q.submitPlate(meatRecipe(),false).status==r::DeliveryStatus::NoActiveOrder); auto a=q.submitPlate(meatRecipe(),true); CHECK(a.status==r::DeliveryStatus::Served&&a.points==70);)
    CASE(Orders, ActiveLimitAndReplacement, r::OrderQueue q; CHECK(q.tryAddOrder(1,1,r::Dish::Salad)); CHECK(!q.tryAddOrder(1,60,r::Dish::PanFriedMeat)); CHECK(q.tickOneSecond()==1); CHECK(q.tryAddOrder(1,60,r::Dish::PanFriedMeat));)
    CASE(Orders, TipBoundaries, for(int sec : {19,20,39,40}) { r::OrderQueue q; q.addOrder(sec,r::Dish::PanFriedMeat); auto a=q.submitPlate(meatRecipe()); CHECK(a.tip==(sec>=40?15:sec>=20?10:5)); })
    CASE(Orders, OrderedStreakDoublesThirdTip, r::OrderQueue q; for(int i=0;i<3;++i) q.addOrder(60,r::Dish::PanFriedMeat); CHECK(q.submitPlate(meatRecipe()).tip==15); CHECK(q.submitPlate(meatRecipe()).tip==15); CHECK(q.submitPlate(meatRecipe()).tip==30);)
    CASE(Orders, OutOfOrderResetsStreak, r::OrderQueue q; q.addOrder(60,r::Dish::PanFriedMeat); q.addOrder(60,r::Dish::Salad); q.addOrder(60,r::Dish::PanFriedMeat); q.addOrder(60,r::Dish::PanFriedMeat); CHECK(q.submitPlate(meatRecipe()).tip==15); CHECK(q.submitPlate(meatRecipe()).tip==15); CHECK(q.submitPlate(saladRecipe()).tip==15); CHECK(q.submitPlate(meatRecipe()).tip==15);)
    CASE(Orders, TimeoutResetsStreak, r::OrderQueue q; q.addOrder(60,r::Dish::PanFriedMeat); q.addOrder(60,r::Dish::PanFriedMeat); q.addOrder(1,r::Dish::Salad); q.addOrder(60,r::Dish::PanFriedMeat); CHECK(q.submitPlate(meatRecipe()).tip==15); CHECK(q.submitPlate(meatRecipe()).tip==15); CHECK(q.tickOneSecond()==1); CHECK(q.submitPlate(meatRecipe()).tip==15);)
}

// A: configuration and interaction tests use the same implementation as the game.
static void levelConfigTests(TestRunner& t) {
    CASE(LevelConfig, LevelOneValues,
        const auto& c=getLevelConfig(1);
        CHECK(c.levelId==1 && c.durationSeconds==180 && c.targetScore==300);
        CHECK(c.initialPlateCount==4 && c.orderIntervalSeconds==20 && c.maxActiveOrders==2);
        CHECK(c.initialOrderCount==2 && !c.fireEnabled && !c.takeawayEnabled);
    )
    CASE(LevelConfig, LevelTwoValues,
        const auto& c=getLevelConfig(2);
        CHECK(c.levelId==2 && c.durationSeconds==180 && c.targetScore==450);
        CHECK(c.initialPlateCount==5 && c.orderIntervalSeconds==15 && c.maxActiveOrders==3);
        CHECK(c.initialOrderCount==3 && c.fireEnabled && !c.takeawayEnabled);
    )
    CASE(LevelConfig, LevelThreeValues,
        const auto& c=getLevelConfig(3);
        CHECK(c.levelId==3 && c.durationSeconds==180 && c.targetScore==550);
        CHECK(c.initialPlateCount==5 && c.orderIntervalSeconds==15 && c.maxActiveOrders==3);
        CHECK(c.initialOrderCount==3 && !c.fireEnabled && c.takeawayEnabled);
    )
    CASE(LevelConfig, InvalidLevel,
        CHECK(!findLevelConfig(0) && !findLevelConfig(4) && !findLevelConfig(-1));
        bool rejected=false;
        try { getLevelConfig(4); } catch(const std::out_of_range&) { rejected=true; }
        CHECK(rejected);
    )
    CASE(LevelConfig, StableReference,
        CHECK(findLevelConfig(2)==&getLevelConfig(2));
        CHECK(&getLevelConfig(1)!=&getLevelConfig(2));
    )
    CASE(LevelConfig, LayoutDimensionsAndWalls,
        for(int level=1;level<=3;++level) {
            const auto& c=getLevelConfig(level);
            for(int row=0;row<LevelConfig::kRows;++row) {
                CHECK(std::strlen(c.tiles[row])==LevelConfig::kCols);
                CHECK(c.tileAt(row,0)=='#' && c.tileAt(row,LevelConfig::kCols-1)=='#');
                if(row==0 || row==LevelConfig::kRows-1) {
                    for(int col=0;col<LevelConfig::kCols;++col) CHECK(c.tileAt(row,col)=='#');
                }
            }
            CHECK(c.tileAt(-1,1)=='#' && c.tileAt(1,13)=='#');
        }
    )
    CASE(LevelConfig, OriginalSpawnPositions,
        CHECK(getLevelConfig(1).spawns[0]==GridCell{6,6});
        CHECK(getLevelConfig(1).spawns[1]==GridCell{6,8});
        CHECK(getLevelConfig(2).spawns[0]==GridCell{7,3});
        CHECK(getLevelConfig(2).spawns[1]==GridCell{7,4});
        CHECK(getLevelConfig(3).spawns[0]==GridCell{6,4});
        CHECK(getLevelConfig(3).spawns[1]==GridCell{6,8});
        for(int level=1;level<=3;++level) {
            const auto& c=getLevelConfig(level);
            CHECK(!(c.spawns[0]==c.spawns[1]));
            CHECK(c.tileAt(c.spawns[0].row,c.spawns[0].col)=='S');
            for(const auto& spawn:c.spawns) {
                CHECK(c.isWalkable(spawn.row,spawn.col));
                CHECK(c.canOccupy(LevelConfig::cellCenter(spawn),14,14));
            }
        }
    )
    CASE(LevelConfig, CellRoundTrip,
        for(int row=0;row<LevelConfig::kRows;++row) {
            for(int col=0;col<LevelConfig::kCols;++col) {
                CHECK(LevelConfig::cellAt(LevelConfig::cellCenter({row,col}))==GridCell{row,col});
            }
        }
    )
    CASE(LevelConfig, SpecialStationLayout,
        CHECK(getLevelConfig(2).tileAt(7,5)=='E');
        CHECK(getLevelConfig(3).tileAt(7,3)=='K');
        CHECK(getLevelConfig(3).tileAt(7,4)=='X');
        CHECK(!getLevelConfig(2).isWalkable(7,5));
    )
    CASE(LevelConfig, StaticCollisionBoundary,
        const auto& c=getLevelConfig(1);
        CHECK(c.canOccupy({78,416},14,14)); // left edge touches the wall
        CHECK(!c.canOccupy({77.9f,416},14,14));
        CHECK(!c.canOccupy(LevelConfig::cellCenter({4,4}),14,14));
        CHECK(!c.canOccupy({-32,416},14,14));
        CHECK(c.canOccupy({242,288},14,14)); // right edge touches the counter
        CHECK(!c.canOccupy({242.1f,288},14,14));
    )
}

using IM = InteractionManager;
using TR = InteractionManager::TransferResult;
static void interactionTests(TestRunner& t) {
    CASE(Interaction, FourFacingTargets,
        const MapPoint p=LevelConfig::cellCenter({4,5});
        CHECK(IM::targetCell(p,IM::Facing::Up)==GridCell{3,5});
        CHECK(IM::targetCell(p,IM::Facing::Down)==GridCell{5,5});
        CHECK(IM::targetCell(p,IM::Facing::Left)==GridCell{4,4});
        CHECK(IM::targetCell(p,IM::Facing::Right)==GridCell{4,6});
    )
    CASE(Interaction, SameCellBottleFromLeft,
        const GridCell bottle{3,4};
        const auto center=LevelConfig::cellCenter(bottle);
        const MapPoint p{center.x-27,center.y};
        CHECK(IM::targetCell(p,IM::Facing::Right,&bottle)==bottle);
        CHECK(IM::targetCell(p,IM::Facing::Left,&bottle)==GridCell{3,3});
        CHECK(IM::targetCell(p,IM::Facing::Right)==GridCell{3,5});
    )
    CASE(Interaction, SameCellBottleFromRight,
        const GridCell bottle{3,4};
        const auto center=LevelConfig::cellCenter(bottle);
        const MapPoint p{center.x+27,center.y};
        CHECK(IM::targetCell(p,IM::Facing::Left,&bottle)==bottle);
        CHECK(IM::targetCell(p,IM::Facing::Right,&bottle)==GridCell{3,5});
    )
    CASE(Interaction, AdjacentNotDiagonal,
        CHECK(IM::isAdjacent({3,4},{3,5}));
        CHECK(IM::isAdjacent({3,4},{4,4}));
        CHECK(!IM::isAdjacent({3,4},{4,5}));
        CHECK(!IM::isAdjacent({3,4},{3,4}));
        CHECK(!IM::isAdjacent({3,4},{3,6}));
    )
    CASE(Interaction, TransferDistanceBoundary,
        const auto& c=getLevelConfig(1);
        CHECK(IM::checkTransfer(c,false,true,{160,416},{215.99f,416})==TR::Allowed);
        CHECK(IM::checkTransfer(c,false,true,{160,416},{216,416})==TR::Allowed);
        CHECK(IM::checkTransfer(c,false,true,{160,416},{216.01f,416})==TR::TooFar);
    )
    CASE(Interaction, EmptySender,
        CHECK(IM::checkTransfer(getLevelConfig(1),true,true,{160,416},{200,416})==TR::SenderEmpty);
    )
    CASE(Interaction, FullReceiver,
        CHECK(IM::checkTransfer(getLevelConfig(1),false,false,{160,416},{200,416})==TR::ReceiverFull);
    )
    CASE(Interaction, FailurePriority,
        const auto& c=getLevelConfig(1);
        CHECK(IM::checkTransfer(c,true,false,{160,416},{300,416})==TR::SenderEmpty);
        CHECK(IM::checkTransfer(c,false,false,{160,416},{300,416})==TR::ReceiverFull);
    )
    CASE(Interaction, CounterCornerBlocksTransfer,
        const auto& c=getLevelConfig(1);
        const MapPoint a{240,300}, b{276,334};
        CHECK(c.canOccupy(a,14,14) && c.canOccupy(b,14,14));
        CHECK(IM::checkTransfer(c,false,true,a,b)==TR::PathBlocked);
        CHECK(IM::checkTransfer(c,false,true,b,a)==TR::PathBlocked);
    )
    CASE(Interaction, OpenPathBothDirections,
        const auto& c=getLevelConfig(1);
        CHECK(IM::checkTransfer(c,false,true,{160,416},{200,416})==TR::Allowed);
        CHECK(IM::checkTransfer(c,false,true,{200,416},{160,416})==TR::Allowed);
    )
    CASE(Interaction, PlayerCollisionBoundary,
        CHECK(IM::overlaps({0,0},14,14,{27.9f,0},14,14));
        CHECK(!IM::overlaps({0,0},14,14,{28,0},14,14));
        CHECK(!IM::overlaps({0,0},14,14,{0,28},14,14));
        CHECK(IM::overlaps({0,0},14,14,{27,27},14,14));
    )
    CASE(Interaction, BottleCollisionFromBothSides,
        CHECK(IM::overlaps({-25.9f,0},14,14,{0,0},12,12));
        CHECK(IM::overlaps({25.9f,0},14,14,{0,0},12,12));
        CHECK(!IM::overlaps({-26,0},14,14,{0,0},12,12));
        CHECK(!IM::overlaps({26,0},14,14,{0,0},12,12));
    )
}

int main(int argc,char** argv) {
    TestRunner t;
    foodTests(t); plateTests(t); cuttingTests(t); stoveTests(t);
    inventoryTests(t); worktopTests(t); packingTests(t); orderTests(t);
    levelConfigTests(t); interactionTests(t);
    return t.run(argc>1?argv[1]:"");
}
