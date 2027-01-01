#pragma once
#include "Model.h"
#include <map>
#include <memory>
#include <string>

/// <summary>
/// 読み込み済み3Dモデル（GPUバッファ生成済みModelインスタンス）をキャッシュ・共有するシングルトンクラス
/// </summary>
class ModelManager {
public:
    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    static ModelManager *GetInstance() {
        static ModelManager instance;
        return &instance;
    }

    /// <summary>
    /// モデル生成時に参照するModelCommonを設定して初期化する
    /// </summary>
    /// <param name="modelCommon">モデル共通管理オブジェクト（非所有）</param>
    void Initialize(ModelCommon *modelCommon);

    /// <summary>
    /// キャッシュしているすべてのモデルインスタンスを解放する
    /// </summary>
    void Finalize();

    /// <summary>
    /// 指定パスの3Dモデルを取得する（未読み込みの場合は新規読み込みとキャッシュ登録を行う）
    /// </summary>
    /// <param name="directoryPath">モデルファイルのディレクトリパス</param>
    /// <param name="filename">モデルファイル名</param>
    /// <returns>キャッシュされたModelへのポインタ（所有権はModelManagerが保持）</returns>
    Model *GetModel(const std::string &directoryPath, const std::string &filename);

    ModelCommon *GetModelCommon() const { return modelCommon_; }

private:
    ModelManager() = default;
    // モデル共通管理オブジェクトへの非所有ポインタ（未初期化時はnullptr）
    ModelCommon *modelCommon_ = nullptr;
    // ファイルパスをキーとしてバッファ作成済みModelを保持するキャッシュマップ
    std::map<std::string, std::unique_ptr<Model>> modelRegistry;
};