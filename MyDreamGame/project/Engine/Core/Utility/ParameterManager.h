#pragma once
#include <string>
#include <nlohmann/json.hpp>

/// <summary>
/// JSONファイルでゲームパラメータの読み込み・保存・ImGui編集を行うシングルトン
/// </summary>
class ParameterManager {
public:
    static ParameterManager* GetInstance() {
        static ParameterManager instance;
        return &instance;
    }

    /// <summary>
    /// 指定パス（空の場合は現在の設定パスや候補パス）からJSONパラメータを読み込む
    /// </summary>
    void Load(const std::string& filepath);

    /// <summary>
    /// 現在のパラメータをJSONファイルへ保存する
    /// </summary>
    void Save();

    /// <summary>
    /// 指定グループ・キーの値を取得する（未登録時はdefaultValueを登録して返す）
    /// </summary>
    template<typename T>
    T GetValue(const std::string& group, const std::string& key, const T& defaultValue) {
        if (data_.contains(group) && data_[group].contains(key)) {
            return data_[group][key].get<T>();
        }
        // If not exists, insert the default value
        data_[group][key] = defaultValue;
        return defaultValue;
    }

    /// <summary>
    /// 指定グループ・キーの値を設定・上書きする
    /// </summary>
    template<typename T>
    void SetValue(const std::string& group, const std::string& key, const T& value) {
        data_[group][key] = value;
    }

    /// <summary>
    /// 管理している全パラメータの編集用ImGuiコントロールを描画する
    /// </summary>
    void DisplayImGui();

    void SetFilePath(const std::string& filepath) { filepath_ = filepath; }

private:
    ParameterManager() = default;
    ~ParameterManager() = default;

    // グループ名とキー名で階層化されたパラメータJSONデータ
    nlohmann::json data_;
    // 読み書き対象のデフォルトJSONファイルパス
    std::string filepath_ = "resources/json/shared/Global/parameters.json";
};
