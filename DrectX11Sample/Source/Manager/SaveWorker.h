#pragma once

#include <condition_variable>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <type_traits>
#include <utility>

class SaveWorker
{
public:
	using Task = std::packaged_task<void()>;

	/// <summary>受付済みの保存を完了させてから停止する。</summary>
	~SaveWorker();
	/// <summary>保存専用スレッドを起動する。</summary>
	void Start();
	/// <summary>新規受付を閉じ、受付済みの保存を順番に完了してから停止する。</summary>
	void Stop();

	/// <summary>保存を受付順のキューに登録する。</summary>
	/// <typeparam name="Callable">保存処理の呼び出し可能型。</typeparam>
	/// <param name="work">保存ワーカーで実行する処理。</param>
	/// <returns>保存結果を受け取るfuture。受付終了後はbroken promiseになる。</returns>
	template <class Callable>
	auto Enqueue(Callable work)
	{
		// 呼び出し元に結果の受け取り口を返し、実行本体をキューへ渡す。
		using Result = std::invoke_result_t<Callable &>;
		auto task = std::make_shared<std::packaged_task<Result()>>(std::move(work));
		auto result = task->get_future();
		Submit(Task([task]
		{
			(*task)();
		}));

		return result;
	}

private:
	/// <summary>受付中の保存を受付順のキューへ追加する。</summary>
	/// <param name="task">別スレッドで実行する保存処理。</param>
	/// <remarks>受付終了後の新しい依頼は破棄する。すでに受け付けた保存は完了まで進める。</remarks>
	void Submit(Task task);
	/// <summary>保存を受付順に実行し、受付終了後はキューが空になった時点で終了する。</summary>
	void Run();

	// キューと受付状態を同じロックで保護する。
	std::mutex mutex;
	// 処理の追加または受付終了をワーカーへ通知する。
	std::condition_variable ready;
	// 未実行の保存を受付順に保持するキュー。
	std::queue<Task> tasks;
	// キューの処理を実行する専用スレッド。
	std::thread thread;
	// trueの間は新しい処理をキューに登録できる。
	bool accepting = false;
};
