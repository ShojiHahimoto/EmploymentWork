#pragma once

#include <memory>
#include <cstdint>
#include <cstddef>
#include <future>
#include <optional>
#include <string>
#include <unordered_map>

namespace DirectX
{
	class AudioEngine;
	class SoundEffect;
	class SoundEffectInstance;
}

class LoadWorker;
class SaveWorker;

namespace SoundIds
{
	inline constexpr const char* BattleBgm01 = "BGM/BGM_Battle_01_maou_";
	inline constexpr const char* ResultBgm01 = "BGM/BGM_Result_01_maou";
	inline constexpr const char* HitNormal = "SE/Battle/SE_Hit_Normal_maou";
	inline constexpr const char* HitHard = "SE/Battle/SE_Hit_Hard_maou";
	inline constexpr const char* ThrowGrab = "SE/Battle/SE_Grap_maou";
	inline constexpr const char* ThrowTech = "SE/Battle/SE_TechEscape_maou";
}

class SoundManager
{
public:
	struct PreparedSound
	{
		// WAVEFORMATEXとPCMサンプルを連続して格納したバッファ。
		std::unique_ptr<std::uint8_t[]> data;
		// バッファ先頭からPCMサンプルまでのバイト位置。
		std::size_t audioOffset = 0;
		// PCMサンプル部分のバイト数。
		std::size_t audioBytes = 0;
	};

	/// <summary>アプリ全体で共有する SoundManager インスタンスを取得する。</summary>
	/// <returns>SoundManager の唯一のインスタンス。</returns>
	static SoundManager& GetInstance();

	/// <summary>DirectXTK AudioEngine を初期化する。既に初期化済みなら何もしない。</summary>
	/// <param name="loader">音量設定の読み込みを担当するワーカー。</param>
	/// <param name="writer">音量設定の保存を担当するワーカー。</param>
	/// <returns>初期化済み、または初期化に成功した場合は true。</returns>
	bool Initialize(LoadWorker &loader, SaveWorker &writer);

	/// <summary>AudioEngine と再生中 SE のフレーム更新を行う。</summary>
	void Update();

	/// <summary>アプリ終了時に音声リソースを解放する。シーン遷移時には呼ばない。</summary>
	void Shutdown();

	/// <summary>RIFF/WAVEのPCMデータをCPUメモリへ読み込む。</summary>
	/// <param name="path">音源へのパス。既存のassets/Sound基準のパス解決も行う。</param>
	/// <returns>読み込み済み音源。欠落または未対応形式の場合は空。</returns>
	static PreparedSound PrepareSound(const std::string &path);
	/// <summary>メインスレッドでデコード済み音源を再生エンジンへ登録する。</summary>
	/// <param name="soundId">再生時に参照するID。</param>
	/// <param name="sound">準備済みPCMデータ。登録時に所有権を移す。</param>
	/// <param name="loop">ループ再生する場合はtrue。</param>
	/// <param name="bgm">BGMとして登録する場合はtrue。</param>
	/// <returns>登録済みまたは登録に成功した場合はtrue。</returns>
	bool RegisterSound(const std::string &soundId, PreparedSound sound, bool loop, bool bgm);

	/// <summary>準備済みの指定IDのSEを再生する。</summary>
	/// <param name="soundId">再生する SE の音源 ID。</param>
	void PlaySE(const std::string& soundId);

	/// <summary>指定 ID の BGM を再生する。別 BGM が再生中なら停止してから切り替える。</summary>
	/// <param name="soundId">再生する BGM の音源 ID。</param>
	void PlayBGM(const std::string& soundId);

	/// <summary>指定 ID の再生中 SE を停止する。通常の one-shot SE は停止管理しないため、現状は将来のループSE用の入口。</summary>
	/// <param name="soundId">停止する SE の音源 ID。</param>
	void StopSE(const std::string& soundId);

	/// <summary>再生中の SE をすべて停止する。通常の one-shot SE は DirectXTK 側に寿命管理を任せる。</summary>
	void StopAllSE();

	/// <summary>現在再生中の BGM を停止する。</summary>
	void StopBGM();

	/// <summary>指定した音源 ID が読み込み済みか確認する。</summary>
	/// <param name="soundId">確認する音源 ID。</param>
	/// <returns>読み込み済みなら true。</returns>
	bool IsSoundLoaded(const std::string& soundId) const;

	/// <summary>全音声に掛けるマスター音量を設定する。</summary>
	/// <param name="volume">0.0 ～ 1.0 の音量値。</param>
	void SetMasterVolume(float volume);

	/// <summary>BGM に掛ける音量を設定する。再生中 BGM には即時反映する。</summary>
	/// <param name="volume">0.0 ～ 1.0 の音量値。</param>
	void SetBGMVolume(float volume);

	/// <summary>SE に掛ける音量を設定する。one-shot SE のため次回再生分から反映する。</summary>
	/// <param name="volume">0.0 ～ 1.0 の音量値。</param>
	void SetSEVolume(float volume);

	/// <summary>現在のマスター音量を取得する。</summary>
	/// <returns>0.0 ～ 1.0 の音量値。</returns>
	float GetMasterVolume() const;

	/// <summary>現在の BGM 音量を取得する。</summary>
	/// <returns>0.0 ～ 1.0 の音量値。</returns>
	float GetBGMVolume() const;

	/// <summary>現在の SE 音量を取得する。</summary>
	/// <returns>0.0 ～ 1.0 の音量値。</returns>
	float GetSEVolume() const;

	/// <summary>音量設定の読み込みを依頼する。</summary>
	void LoadAudioSettings();

	/// <summary>音量設定の保存を依頼する。</summary>
	void SaveAudioSettings();

private:
	struct SoundResource
	{
		// 登録済み音源を保持するDirectXTKリソース。
		std::unique_ptr<DirectX::SoundEffect> effect;
		// 繰り返し再生を指定する場合はtrue。
		bool loop = false;
		// BGMとして登録した音源ならtrue。
		bool bgm = false;
	};

	// 音源と再生インスタンスが参照するオーディオエンジン。
	std::unique_ptr<DirectX::AudioEngine> audioEngine;
	// 再生時のIDをキーとする登録済み音源。
	std::unordered_map<std::string, SoundResource> soundResources;
	// 再生を制御するBGMインスタンスを音源IDで保持する。
	std::unordered_map<std::string, std::unique_ptr<DirectX::SoundEffectInstance>> bgmInstances;
	// 現在のBGMを指すID。停止中は空。
	std::string currentBgmId;
	// 全カテゴリに掛ける音量倍率。
	float masterVolume = 1.0f;
	// BGMに掛けるカテゴリ別の音量倍率。
	float bgmVolume = 0.5f;
	// SEに掛けるカテゴリ別の音量倍率。
	float seVolume = 1.0f;
	struct AudioSettings
	{
		// 保存・読み込み時点のマスター音量。
		float master;
		// 保存・読み込み時点のBGM音量。
		float bgm;
		// 保存・読み込み時点のSE音量。
		float se;
	};

	// 音量設定の読み込みを依頼するワーカー。
	LoadWorker *loadWorker = nullptr;
	// 音量設定の書き込みを依頼するワーカー。
	SaveWorker *saveWorker = nullptr;
	// メイン側で反映する音量設定の読み込み結果。
	std::future<std::optional<AudioSettings>> pendingSettingsLoad;
	// 音量設定の保存成否を受け取る結果。
	std::future<bool> pendingSettingsSave;

	/// <summary>音量設定を JSON から読み込む。</summary>
	/// <param name="settings">ファイルに記載がない項目の既定値。</param>
	/// <returns>読み込み結果。失敗時は空。</returns>
	static std::optional<AudioSettings> ReadAudioSettings(AudioSettings settings);
	/// <summary>音量設定を JSON へ保存する。</summary>
	/// <param name="settings">保存ボタンを押した時の設定。</param>
	/// <returns>保存に成功した場合は true。</returns>
	static bool WriteAudioSettings(const AudioSettings &settings);
	/// <summary>ワーカーの結果をメインスレッドで受け取る。</summary>
	void ApplySettingsResults();

	SoundManager() = default;
	SoundManager(const SoundManager&) = delete;
	SoundManager& operator=(const SoundManager&) = delete;

	/// <summary>BGM インスタンスに現在のマスター音量と BGM 音量を反映する。</summary>
	void ApplyBGMVolume();

	/// <summary>外部から来た音量値を 0.0 ～ 1.0 に丸める。</summary>
	/// <param name="volume">丸める音量値。</param>
	/// <returns>0.0 ～ 1.0 に丸めた値。</returns>
	static float ClampVolume(float volume);
};
