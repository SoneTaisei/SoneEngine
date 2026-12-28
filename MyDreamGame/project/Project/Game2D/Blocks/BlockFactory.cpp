#include "BlockFactory.h"
#include "BaseBlock/NormalBlock.h"
#include "BaseBlock/DeathBlock.h"
#include "BaseBlock/GoalBlock.h"
#include "BaseBlock/OneWayBlock.h"
#include "BaseBlock/CoinBlock.h"
#include "BaseBlock/JumpBlock.h"
#include "BaseBlock/LiftBlock.h"
#include "BaseBlock/PatrolEnemyBlock.h"
#include "BaseBlock/RailBlock.h"
#include "BaseBlock/DustBlock.h"
#include <algorithm>
#include "BaseBlock/BreakableBlock.h"
#include "BaseBlock/DashRecovery.h"
#include "FallBlock.h"

BlockFactory& BlockFactory::GetInstance() {
    static BlockFactory instance;
    return instance;
}

BlockFactory::BlockFactory() {
    Register("NormalBlock", [](MapChip2D* map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<NormalBlock>(map, x, y);
    });
    Register("DeathBlock", [](MapChip2D* map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<DeathBlock>(map, x, y);
    });
    Register("GoalBlock", [](MapChip2D* map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<GoalBlock>(map, x, y);
    });
    Register("OneWayBlock", [](MapChip2D* map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<OneWayBlock>(map, x, y);
    });
    Register("CoinBlock", [](MapChip2D* map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<CoinBlock>(map, x, y);
    });
    Register("JumpBlock", [](MapChip2D* map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<JumpBlock>(map, x, y);
    });
    Register("LiftBlock", [](MapChip2D* map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<LiftBlock>(map, x, y);
    });
    Register("PatrolEnemyBlock", [](MapChip2D* map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<PatrolEnemyBlock>(map, x, y);
    });
    Register("RailBlock", [](MapChip2D* map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<RailBlock>(map, x, y);
    });
    Register("DustBlock", [](MapChip2D* map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<DustBlock>(map, x, y);
    });
    Register("BreakableBlock", [](MapChip2D *map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<BreakableBlock>(map, x, y);
    });
    Register("DashRecovery", [](MapChip2D *map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<DashRecovery>(map, x, y);
    });
    Register("FallBlock", [](MapChip2D *map, int x, int y) -> std::shared_ptr<BaseMapObject> {
        return std::make_shared<FallBlock>(map, x, y);
    });
}

void BlockFactory::Register(const std::string& typeName, BlockCreator creator) {
    creators_[typeName] = creator;
    if (std::find(registeredTypes_.begin(), registeredTypes_.end(), typeName) == registeredTypes_.end()) {
        registeredTypes_.push_back(typeName);
    }
}

std::shared_ptr<BaseMapObject> BlockFactory::Create(const std::string& typeName, MapChip2D* map, int x, int y) {
    auto it = creators_.find(typeName);
    if (it != creators_.end()) {
        return it->second(map, x, y);
    }
    return std::make_shared<NormalBlock>(map, x, y);
}

bool BlockFactory::HasType(const std::string& typeName) const {
    return creators_.find(typeName) != creators_.end();
}
