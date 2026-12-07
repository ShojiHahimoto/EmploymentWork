#pragma once

#include <condition_variable>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <type_traits>
#include <utility>

enum class LoadPriority
{
	// 遷移要求の待ち行列が空のときに取り出す通常ロード。
	Normal,
	// 実行中の処理の終了後、通常ロードより先に取り出す遷移ロード。
	SceneTransition
};

class LoadWorker
{
public:
	using Task = std::packaged_task<void()>;

	/// <summary>未着手の読み込みを破棄し、実行中の読み込みを待って停止する。</summary>
	~LoadWorker();
	/// <summary>ロードスレッドを起動し、WICに必要なCOMをそのスレッドで初期化する。</summary>
	void Start();
	/// <summary>未着手のロードを破棄し、実行中の処理を待って停止する。</summary>
	void Stop();
	/// <summary>受付中の読み込みを優先度別のキューへ登録する。</summary>
	/// <param name="task">別スレッドで実行する読み込み処理。</param>
	/// <param name="priority">通常の読み込みか、先に実行するシーン遷移か。</param>
	/// <remarks>受付終了後の依頼は破棄される。</remarks>
	void Submit(Task task, LoadPriority priority = LoadPriority::Normal);

	/// <summary>通常優先度で読み込みを依頼する。</summary>
	/// <typeparam name="Callable">読み込み処理の呼び出し可能型。</typeparam>
	/// <param name="work">ワーカーで実行する処理。</param>
	/// <returns>処理結果を受け取るfuture。未実行で破棄された場合はbroken promiseになる。</returns>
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
	/// <summary>キューを待機し、未着手の通常ロードよりシーン遷移を優先して実行する。</summary>
	void Run();

	// キューと受付状態を同じロックで保護する。
	std::mutex mutex;
	// 処理の追加または受付終了をワーカーへ通知する。
	std::condition_variable ready;
	// 通常ロードを受付順に保持するキュー。
	std::queue<Task> tasks;
	// 通常ロードより優先して取り出すシーン遷移ロードのキュー。
	std::queue<Task> transitionTasks;
	// キューの処理を実行する専用スレッド。
	std::thread thread;
	// trueの間は新しい処理をキューに登録できる。
	bool accepting = false;
};
