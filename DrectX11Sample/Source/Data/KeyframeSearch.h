#pragma once

#include <vector>

namespace KeyframeSearch
{
	template <class Key>
	struct Neighbors
	{
		// 指定フレーム以前で最も近いキー。存在しなければnullptr。
		const Key *previous;
		// 指定フレーム以後で最も近いキー。存在しなければnullptr。
		const Key *next;
	};

	/// <summary>指定フレームの前後にあるキーを探す。完全一致なら両方に同じキーを返す。</summary>
	/// <param name="keys">frame の昇順に並んだキー配列。</param>
	/// <param name="frame">検索する内部フレーム。</param>
	/// <returns>前後のキー。存在しない側は nullptr。配列の変更で無効になり得る。</returns>
	template <class Key>
	Neighbors<Key> FindNeighbors(const std::vector<Key> &keys, int frame)
	{
		Neighbors<Key> result{nullptr, nullptr};

		// 昇順に走査し、以前の最後と以後の最初を記録する。一致したキーは両方に入る。
		for (const Key &key : keys)
		{
			if (key.frame <= frame)
			{
				result.previous = &key;
			}

			if (key.frame >= frame)
			{
				result.next = &key;
				break;
			}
		}

		return result;
	}
}
