#pragma once

#include "Customize/CustomizeTypes.h"
#include "Data/AttackData.h"
#include <optional>

#include <array>
#include <string>

enum class CustomizeAttackEditorAction
{
	None,
	OpenMotionEditor,
	OpenAttackEditor,
	Save,
	Undo,
	Redo,
	Back
};

/// <summary>
/// 編集画面が一時的に扱う技データと、硬直差入力値のスナップショット。
/// </summary>
struct AttackEditState
{
	// 共通投げの編集中だけ保持する、投げ抜け受付フレーム数。
	std::optional<int> throwTechFrames;
	// 画面で編集した技パラメータの下書き。
	AttackData attackData;
	// ヒット時の編集用硬直差。正の値は攻撃側有利。
	int hitFrameAdvantage = 0;
	// ガード時の編集用硬直差。正の値は攻撃側有利。
	int guardFrameAdvantage = 0;
};

/// <summary>
/// カスタマイズ画面の AttackData 下書き、保存、スロット概要を管理する。
/// </summary>
class CustomizeAttackEditorController
{
  public:
	static constexpr int MaxAttackSlotCount = 40;
	static constexpr int GroundAttackSlotCount = MaxAttackSlotCount;
	static constexpr int AirAttackSlotCount = MaxAttackSlotCount;
	static constexpr int SpecialAttackSlotCount = MaxAttackSlotCount;
	/// <summary>指定した技スロットの一覧データを取得する。</summary>
	/// <param name="category">技カテゴリ。</param>
	/// <param name="slot">カテゴリ内のスロット番号。</param>
	/// <returns>読み込み済みの概要。</returns>
	const CustomizeAttackSlotSummary &GetSlotSummary(CustomizeAttackCategory category, int slot) const;
	static constexpr int AttackNameBufferSize = 128;
	static constexpr int MotionDataIdBufferSize = 128;

	/// <summary>指定カテゴリとスロット番号の技データを編集対象として読み込む。</summary>
	/// <param name="category">編集する技カテゴリ。</param>
	/// <param name="slotIndex">カテゴリ内スロット番号。</param>
	/// <returns>ユーザー表示用の処理結果メッセージ。</returns>
	/// <param name="commonThrow">共通投げ設定を開く場合はtrue。</param>
	std::string SelectSlot(CustomizeAttackCategory category, int slotIndex, bool commonThrow = false);

	/// <summary>編集中の draft を JSON として保存する。</summary>
	/// <returns>ユーザー表示用の処理結果メッセージ。</returns>
	std::string SaveDraft();
	/// <summary>技の読み込みに失敗したかを取得する。</summary>
	/// <returns>下書きの保存を許可できない場合はtrue。</returns>
	bool HasDraftLoadFailed() const;

	/// <summary>UI 表示用に、編集中データのコピーを取得する。</summary>
	/// <returns>表示・編集に使う一時スナップショット。</returns>
	AttackEditState GetEditState() const;
	/// <summary>編集結果を検証・正規化して下書きへ反映する。</summary>
	/// <param name="editState">表示側が編集した一時データ。</param>
	void ApplyEditState(const AttackEditState &editState);
	/// <summary>モーション編集画面を開く要求を作り、モーション ID を整える。</summary>
	/// <returns>モーション編集への遷移要求。</returns>
	CustomizeAttackEditorAction RequestOpenMotionEditor();
	/// <summary>技編集画面から戻る要求を作る。</summary>
	/// <returns>戻る遷移要求。</returns>
	CustomizeAttackEditorAction RequestBack() const;

	/// <summary>編集バッファを下書きへ確定し、カテゴリ条件を整える。</summary>
	/// <remarks>編集入力バッファの内容を下書きへ確定する。</remarks>
	void SyncDraftFromEditor();

	/// <summary>編集中の技に、スロット単位で一意になる MotionData ID を割り当てる。</summary>
	void EnsureDraftMotionDataId();

	/// <summary>選択カテゴリのスロット JSON を確認し、一覧表示用の保存済み名を更新する。</summary>
	/// <param name="category">更新する技カテゴリ。</param>
	void RefreshSlotSummaries(CustomizeAttackCategory category);


	/// <summary>カテゴリとスロット番号から、assets/AttackData 配下の保存 ID を作る。</summary>
	/// <param name="category">保存カテゴリ。</param>
	/// <param name="slotIndex">カテゴリ内スロット番号。</param>
	/// <returns>拡張子なしの AttackData ID。</returns>
	std::string BuildAttackDataId(CustomizeAttackCategory category, int slotIndex) const;

	/// <summary>カテゴリとスロット番号から、assets/MotionData 配下の保存 ID を作る。</summary>
	/// <param name="category">保存カテゴリ。</param>
	/// <param name="slotIndex">カテゴリ内スロット番号。</param>
	/// <returns>拡張子なしの MotionData ID。</returns>
	std::string BuildMotionDataId(CustomizeAttackCategory category, int slotIndex) const;

	/// <summary>技カテゴリごとのスロット数を取得する。</summary>
	/// <param name="category">確認する技カテゴリ。</param>
	/// <returns>対象カテゴリのスロット数。</returns>
	int GetSlotCount(CustomizeAttackCategory category) const;

	/// <summary>汎用モーション編集時のプレビュー用 AttackData を用意する。</summary>
	/// <param name="motionDataId">表示する汎用 MotionData ID。</param>
	void PrepareCommonMotionPreview(const std::string &motionDataId);

	/// <summary>AttackData 下書きを取得する。</summary>
	/// <returns>編集可能な AttackData 参照。</returns>
	AttackData &GetDraft();

	/// <summary>AttackData 下書きを取得する。</summary>
	/// <returns>読み取り専用の AttackData 参照。</returns>
	const AttackData &GetDraft() const;

	/// <summary>編集中 AttackData ID を取得する。</summary>
	/// <returns>編集中 AttackData ID。</returns>
	const std::string &GetEditingAttackDataId() const;

	/// <summary>編集中カテゴリを取得する。</summary>
	/// <returns>編集中カテゴリ。</returns>
	CustomizeAttackCategory GetSelectedCategory() const;

	/// <summary>編集中スロット番号を取得する。</summary>
	/// <returns>編集中スロット番号。</returns>
	int GetSelectedSlotIndex() const;

	/// <summary>技名の入力バッファを取得する。</summary>
	/// <returns>編集可能なUTF-8の固定長バッファ。</returns>
	std::array<char, AttackNameBufferSize> &GetDisplayNameBuffer();

	/// <summary>モーションIDの入力バッファを取得する。</summary>
	/// <returns>編集可能な固定長バッファ。</returns>
	std::array<char, MotionDataIdBufferSize> &GetMotionDataIdBuffer();

	/// <summary>モーションIDの入力バッファを参照する。</summary>
	/// <returns>読み取り専用の固定長バッファ。</returns>
	const std::array<char, MotionDataIdBufferSize> &GetMotionDataIdBuffer() const;

  private:
	/// <summary>未保存スロット用の初期設定を読み込む。</summary>
	/// <param name="category">作成する技カテゴリ。</param>
	/// <param name="slotIndex">カテゴリ内スロット番号。</param>
	/// <param name="attackData">読み込んだ初期設定の格納先。</param>
	/// <returns>初期設定を読み込めた場合はtrue。</returns>
	bool LoadDefaultAttackData(CustomizeAttackCategory category, int slotIndex, AttackData& attackData) const;

	/// <summary>draft の表示名を ImGui 入力用固定バッファへコピーする。</summary>
	void CopyDisplayNameToBuffer();

	/// <summary>draft の MotionData ID を ImGui 入力用固定バッファへコピーする。</summary>
	void CopyMotionDataIdToBuffer();

	/// <summary>draft のスタンフレームから、編集 UI 用の硬直差入力値を更新する。</summary>
	void FromStunFramesToFrameAdvantage();

	/// <summary>編集 UI の硬直差入力値を、実行時に使うスタンフレームへ反映する。</summary>
	void FromFrameAdvantageToStunFrames();
	/// <summary>硬直差を対戦用の値に変換し、カテゴリと技種別に合わせて下書きを補正する。</summary>
	void NormalizeDraftForSelectedCategory();

	// 保存確定まで実データと分離して保持する編集内容。
	AttackEditState state;
	// 技の保存済みデータか初期設定の読み込みに失敗した場合はtrue。
	bool draftLoadFailed = false;
	// 技名を入力するための固定長バッファ。
	std::array<char, AttackNameBufferSize> displayNameBuffer = {};
	// モーションIDを入力するための固定長バッファ。
	std::array<char, MotionDataIdBufferSize> motionDataIdBuffer = {};
	// 編集中の技を保存・読み込みするときのID。
	std::string editingAttackDataId;
	// 下書きの技種別と使用条件を決める選択カテゴリ。
	CustomizeAttackCategory selectedCategory = CustomizeAttackCategory::Ground;
	// 選択カテゴリ内の編集中スロット。
	int selectedSlotIndex = 0;
	// カテゴリ別に技スロット一覧へ表示する保存済みデータの概要。
	std::array<std::array<CustomizeAttackSlotSummary, MaxAttackSlotCount>, 3> slotSummaries = {};
};
