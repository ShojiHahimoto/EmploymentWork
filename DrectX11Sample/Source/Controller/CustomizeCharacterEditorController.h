#pragma once

#include "Customize/CustomizeTypes.h"
#include "Data/CharacterData.h"
#include "Data/ThrowData.h"
#include "Data/BattleSetupData.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

/// <summary>CharacterData の下書き、技の割り当て、保存と読み込みを管理する。</summary>
class CustomizeCharacterEditorController
{
  public:
	static constexpr int CharacterSlotCount = BattleSetup::CharacterSlotCount;
	/// <summary>指定したキャラクタースロットの一覧データを取得する。</summary>
	/// <param name="slot">スロット番号。</param>
	/// <returns>読み込み済みの概要。</returns>
	const CustomizeCharacterSlotSummary &GetSlotSummary(int slot) const;
	static constexpr int AttackButtonSlotCount = 4;
	static constexpr int CharacterNameBufferSize = 128;


	/// <summary>ロードワーカーで準備した作成済み技を取得する。</summary>
	/// <returns>分類で絞る前の候補一覧。</returns>
	const std::vector<AttackData> &GetAttackPickerItems() const;
	/// <summary>準備済み候補から指定の技を検索する。</summary>
	/// <param name="id">保存済みの技ID。</param>
	/// <returns>見つかった技。存在しない場合は nullptr。</returns>
	const AttackData *FindAttack(const std::string &id) const;
	/// <summary>AttackPicker で選んだ技を、現在選択中のキャラクター側スロットへ割り当てる。</summary>
	/// <param name="attackDataId">割り当てる AttackData ID。</param>
	/// <param name="attackData">表示名確認用に読み込み済みの AttackData。</param>
	void AssignAttackToCurrentSlot(const std::string &attackDataId, const AttackData &attackData);

	/// <summary>キャラクタースロット番号から CharacterData フォルダ名に使う ID を作る。</summary>
	/// <param name="slotIndex">キャラクタースロット番号。</param>
	/// <returns>CharacterSlot00 のような固定桁の ID。</returns>
	std::string BuildCharacterId(int slotIndex) const;

	/// <summary>キャラクタースロット番号から CharacterData 保存フォルダを作る。</summary>
	/// <param name="slotIndex">キャラクタースロット番号。</param>
	/// <returns>assets/CharacterData 配下の保存フォルダパス。</returns>
	std::string BuildCharacterFolderPath(int slotIndex) const;


	/// <summary>選択したキャラクタースロットを編集用 draft に読み込む。</summary>
	/// <param name="slotIndex">編集するキャラクタースロット番号。</param>
	/// <returns>ユーザー表示用の処理結果メッセージ。</returns>
	std::string SelectSlot(int slotIndex);
	/// <summary>技候補をファイルから準備する。描画では準備済み候補だけを参照する。</summary>
	void PrepareAttackPicker();
	/// <summary>指定方向の投げ候補名を返す。</summary>
	/// <param name="back">後ろ投げならtrue。</param>
	/// <returns>枠順の名前一覧。空文字は未作成枠。</returns>
	const std::array<std::string, ThrowSlotCount>& GetThrowNames(bool back) const;
	/// <summary>指定方向の投げ枠にスロットIDを設定する。</summary>
	/// <param name="back">後ろ投げならtrue。</param>
	/// <param name="id">設定する投げスロットID。</param>
	void AssignThrow(bool back, const std::string& id);
	/// <summary>前後の投げの下書きを取得する。</summary>
	/// <returns>現在の投げ割り当て。</returns>
	const CharacterThrowSlots& GetThrowSlots() const;

	/// <summary>キャラクター編集バッファの内容を CharacterData JSON として保存する。</summary>
	/// <returns>ユーザー表示用の処理結果メッセージ。</returns>
	std::string SaveDraft();

	/// <summary>CharacterData フォルダを確認し、キャラクタースロット一覧表示用の名前を更新する。</summary>
	void RefreshSlotSummaries();

	/// <summary>AttackData が選択中のキャラクター側スロットへ割り当て可能か確認する。</summary>
	/// <param name="group">割り当て先のキャラクター側スロットグループ。</param>
	/// <param name="attackData">確認する AttackData。</param>
	/// <returns>通常/必殺、地上/空中の条件を満たす場合は true。</returns>
	bool IsAttackCompatibleWithSlotGroup(CustomizeCharacterAttackSlotGroup group, const AttackData &attackData) const;

	/// <summary>指定グループのキャラクター側スロット draft 配列を取得する。</summary>
	/// <param name="group">取得するスロットグループ。</param>
	/// <returns>変更可能な draft 配列。</returns>
	std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> &GetAttackSlotDrafts(
		CustomizeCharacterAttackSlotGroup group);

	/// <summary>指定グループのキャラクター側スロット draft 配列を読み取り専用で取得する。</summary>
	/// <param name="group">取得するスロットグループ。</param>
	/// <returns>読み取り専用の draft 配列。</returns>
	const std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> &GetAttackSlotDrafts(
		CustomizeCharacterAttackSlotGroup group) const;

	/// <summary>編集中のキャラクターパラメータを取得する。</summary>
	/// <returns>読み取り専用の CharacterParameterData。</returns>
	const CharacterParameterData &GetDraftParameter() const;

	/// <summary>編集中のキャラクター名を入力するバッファを取得する。</summary>
	/// <returns>編集可能なUTF-8の固定長バッファ。</returns>
	std::array<char, CharacterNameBufferSize> &GetCharacterNameBuffer();

	/// <summary>AttackPicker の割り当て先スロットグループを設定する。</summary>
	/// <param name="group">割り当て先グループ。</param>
	void SetPickingSlotGroup(CustomizeCharacterAttackSlotGroup group);

	/// <summary>AttackPicker の割り当て先スロット番号を設定する。</summary>
	/// <param name="slotIndex">割り当て先スロット番号。</param>
	void SetPickingSlotIndex(int slotIndex);

	/// <summary>AttackPicker の割り当て先スロットグループを取得する。</summary>
	/// <returns>割り当て先グループ。</returns>
	CustomizeCharacterAttackSlotGroup GetPickingSlotGroup() const;

	/// <summary>AttackPicker の割り当て先スロット番号を取得する。</summary>
	/// <returns>割り当て先スロット番号。</returns>
	int GetPickingSlotIndex() const;

  private:
	/// <summary>キャラクター側の固定ボタンスロットを初期化する。</summary>
	/// <param name="group">地上通常技、空中通常技、必殺技のどれか。</param>
	/// <param name="slotIndex">ABXY の何番目か。</param>
	/// <returns>未割り当て状態のスロット draft。</returns>
	CustomizeCharacterAttackSlotDraft CreateAttackSlotDraft(CustomizeCharacterAttackSlotGroup group,
															int slotIndex) const;

	/// <summary>キャラクター draft から保存用 CharacterAttackSlotData 配列を作る。</summary>
	/// <returns>AttackList.json に保存する技スロット情報。</returns>
	std::vector<CharacterAttackSlotData> BuildAttackSlotsForSave() const;

	/// <summary>地上通常技と空中通常技の必須スロットが埋まっているか確認する。</summary>
	/// <param name="outMissingSlotName">未設定スロットがある場合の表示名。</param>
	/// <returns>必須スロットが全て埋まっている場合は true。</returns>
	bool AreRequiredAttackSlotsFilled(std::string &outMissingSlotName) const;

	/// <summary>draftParameter のキャラクター名を編集用固定バッファへコピーする。</summary>
	void CopyCharacterNameToBuffer();

	/// <summary>キャラクター draft 内の attackDataId から表示名を読み直す。</summary>
	void RefreshAttackSlotNames();


	// 名前や対戦パラメータを保存前に保持する下書き。
	CharacterParameterData draftParameter;
	// 保存前の前後の投げ割り当て。
	CharacterThrowSlots draftThrows;
	// 新規作成用の設定を読み込めなかった場合はtrue。
	bool defaultLoadFailed = false;
	// 名前欄の入力値。保存操作時に下書きの名前へ反映する。
	std::array<char, CharacterNameBufferSize> characterNameBuffer = {};
	// キャラクタースロット一覧に出す保存済みデータの概要。
	std::array<CustomizeCharacterSlotSummary, CharacterSlotCount> slotSummaries = {};
	// 保存前の地上通常技の割り当て。ABXYの順。
	std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> groundAttackSlotDrafts = {};
	// 保存前の空中通常技の割り当て。ABXYの順。
	std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> airAttackSlotDrafts = {};
	// 保存前の必殺技の割り当て。ABXYの順。
	std::array<CustomizeCharacterAttackSlotDraft, AttackButtonSlotCount> specialAttackSlotDrafts = {};
	// 技選択画面で現在の割り当て先となるグループ。
	CustomizeCharacterAttackSlotGroup pickingSlotGroup = CustomizeCharacterAttackSlotGroup::Ground;
	// 現在編集中のキャラクタースロット番号。
	int selectedSlotIndex = 0;
	// 技を割り当てるグループ内のABXY番号。
	int pickingSlotIndex = 0;
	// 下書きを保存するキャラクターフォルダ。
	std::string editingFolderPath;
	// 現在の割り当て先に表示する技の候補。
	std::vector<AttackData> attackPickerItems;
	// 前後別に、選択候補として表示する保存済み投げの名前。
	std::array<std::array<std::string, ThrowSlotCount>, 2> throwNames;
};
