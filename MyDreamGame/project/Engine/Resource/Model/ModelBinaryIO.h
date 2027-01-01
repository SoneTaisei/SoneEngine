#pragma once
#include "Core/Utility/Structs.h"
#include <string>

/// <summary>
/// 3Dモデルデータの独自バイナリキャッシュ入出力クラス
/// glTF等のパース済みModelDataをディスク保存・復元し、Assimpのパース負荷を省く。
/// </summary>
class ModelBinaryIO {
public:
    /// <summary>
    /// ModelDataをバイナリファイル（.modelbin）に保存する
    /// </summary>
    /// <param name="binFilePath">出力先のバイナリファイルパス</param>
    /// <param name="modelData">保存するモデルデータ</param>
    /// <returns>保存に成功したか</returns>
    static bool Save(const std::string &binFilePath, const ModelData &modelData);

    /// <summary>
    /// バイナリファイル（.modelbin）からModelDataを読み込む
    /// </summary>
    /// <param name="binFilePath">読み込むバイナリファイルパス</param>
    /// <param name="outModelData">読み込んだデータの格納先</param>
    /// <returns>読み込みおよびバージョン検証に成功したか</returns>
    static bool Load(const std::string &binFilePath, ModelData &outModelData);

    /// <summary>
    /// 元モデルファイル（.gltf等）に対応する最新のバイナリキャッシュが存在するか確認し、有効であればロードする
    /// </summary>
    /// <param name="originalModelPath">元モデルファイルのパス</param>
    /// <param name="outModelData">キャッシュから読み込んだデータの格納先</param>
    /// <returns>有効なキャッシュを読み込めた場合はtrue</returns>
    static bool TryLoadCache(const std::string &originalModelPath, ModelData &outModelData);

    /// <summary>
    /// 元モデルファイルに対応するバイナリキャッシュ（.modelbin）を保存する
    /// </summary>
    /// <param name="originalModelPath">元モデルファイルのパス</param>
    /// <param name="modelData">保存するモデルデータ</param>
    static void SaveCache(const std::string &originalModelPath, const ModelData &modelData);
};
