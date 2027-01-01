#pragma once
#include"Core/Utility/Structs.h"
/// <summary>
/// ID3D12Resource の ComPtr を保持して寿命管理を行うシンプルなラッパークラス
/// </summary>
class ResourceObject {
public:
	/// <summary>
	/// 管理対象のD3D12リソースを受け取って構築する
	/// </summary>
	ResourceObject(Microsoft::WRL::ComPtr<ID3D12Resource> resource);
	~ResourceObject() = default;

	/// <summary>
	/// 保持している D3D12 リソースの生ポインタを取得する（所有権は本クラスが維持）
	/// </summary>
	ID3D12Resource *Get() const;

private:
	// 寿命を管理するD3D12リソース
	Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
};

