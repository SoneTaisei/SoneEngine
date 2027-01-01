#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <memory>

class BaseMapObject;
class MapChip2D;

/// <summary>
/// ブロックインスタンス生成を一元管理するファクトリクラス
/// </summary>
class BlockFactory {
public:
    using BlockCreator = std::function<std::shared_ptr<BaseMapObject>(MapChip2D* map, int x, int y)>;

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    static BlockFactory& GetInstance();

    /// <summary>
    /// 指定したブロック型名と生成関数を登録する
    /// </summary>
    /// <param name="typeName">ブロック識別用の型名</param>
    /// <param name="creator">インスタンス生成関数</param>
    void Register(const std::string& typeName, BlockCreator creator);

    /// <summary>
    /// 型名に対応するブロックインスタンスを生成する（未登録時はNormalBlockを生成）
    /// </summary>
    /// <param name="typeName">生成するブロック型名</param>
    /// <param name="map">所属するマップデータ（非所有）</param>
    /// <param name="x">マップチップX座標</param>
    /// <param name="y">マップチップY座標</param>
    /// <returns>生成されたブロックの共有ポインタ</returns>
    std::shared_ptr<BaseMapObject> Create(const std::string& typeName, MapChip2D* map, int x, int y);

    const std::vector<std::string>& GetAvailableTypes() const { return registeredTypes_; }

    /// <summary>
    /// 指定したブロック型名が登録済みかどうかを判定する
    /// </summary>
    bool HasType(const std::string& typeName) const;

private:
    BlockFactory();
    ~BlockFactory() = default;
    BlockFactory(const BlockFactory&) = delete;
    BlockFactory& operator=(const BlockFactory&) = delete;

    // 型名から生成関数へのマップ
    std::unordered_map<std::string, BlockCreator> creators_;
    // エディタ表示用に登録順を保持する型名一覧
    std::vector<std::string> registeredTypes_;
};

/// <summary>
/// ブロッククラスを起動時にBlockFactoryへ自動登録するマクロ
/// </summary>
#define REGISTER_BLOCK_CLASS(ClassName) \
    namespace { \
        struct ClassName##_AutoRegister { \
            ClassName##_AutoRegister() { \
                ::BlockFactory::GetInstance().Register(#ClassName, [](MapChip2D *map, int x, int y) -> std::shared_ptr<BaseMapObject> { \
                    return std::make_shared<ClassName>(map, x, y); \
                }); \
            } \
        } s_##ClassName##_AutoRegister; \
    }
