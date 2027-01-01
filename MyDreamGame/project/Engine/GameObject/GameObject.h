#pragma once
#include <string>
#include <vector>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include "../Component/IComponent.h"

/// <summary>
/// 複数のコンポーネントを保持して更新・描画を行うエンティティクラス
/// </summary>
class GameObject {
public:
    GameObject(const std::string& name = "GameObject");
    ~GameObject() = default;

    /// <summary>
    /// 所持する全コンポーネントを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// 所持する全コンポーネントを毎フレーム更新する
    /// </summary>
    void Update();

    /// <summary>
    /// 所持する全コンポーネントを描画する
    /// </summary>
    void Draw();

    /// <summary>
    /// 所持する全コンポーネントのImGuiデバッグUIを描画する
    /// </summary>
    void DisplayImGui();

    /// <summary>
    /// 指定型のコンポーネントを生成してアタッチし、即時初期化する
    /// </summary>
    /// <returns>生成されたコンポーネントへの生ポインタ（所有権はGameObjectが保持）</returns>
    template<typename T, typename... Args>
    T* AddComponent(Args&&... args) {
        auto comp = std::make_unique<T>(std::forward<Args>(args)...);
        T* rawPtr = comp.get();
        comp->SetGameObject(this);
        components_.push_back(std::move(comp));
        componentMap_[typeid(T)].push_back(rawPtr);
        rawPtr->Initialize();
        return rawPtr;
    }

    /// <summary>
    /// 指定型（またはその派生型）の最初のコンポーネントを取得する
    /// </summary>
    /// <returns>見つかったコンポーネントへの非所有ポインタ（存在しない場合はnullptr）</returns>
    template<typename T>
    T* GetComponent() {
        auto it = componentMap_.find(typeid(T));
        if (it != componentMap_.end() && !it->second.empty()) {
            return static_cast<T*>(it->second.front());
        }
        // 基底クラスで派生コンポーネントも取れるようにする。
        for (const auto &comp : components_) {
            if (T *casted = dynamic_cast<T *>(comp.get())) {
                return casted;
            }
        }
        return nullptr;
    }

    /// <summary>
    /// 指定型のコンポーネントをすべて取得する
    /// </summary>
    /// <returns>該当コンポーネントへの非所有ポインタ配列</returns>
    template<typename T>
    std::vector<T*> GetComponents() {
        std::vector<T*> result;
        auto it = componentMap_.find(typeid(T));
        if (it != componentMap_.end()) {
            for (auto* comp : it->second) {
                result.push_back(static_cast<T*>(comp));
            }
        }
        return result;
    }

    const std::string& GetName() const { return name_; }
    void SetName(const std::string& name) { name_ = name; }

private:
    // オブジェクト識別名
    std::string name_;
    // 所有している全コンポーネントのリスト
    std::vector<std::unique_ptr<IComponent>> components_;
    // 型ごとの高速検索用インデックスマップ（各要素は components_ 内の非所有ポインタ）
    std::unordered_map<std::type_index, std::vector<IComponent*>> componentMap_;
};
