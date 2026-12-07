#include "Manager/LoadWorker.h"

#include <objbase.h>

LoadWorker::~LoadWorker()
{
	Stop();
}

void LoadWorker::Start()
{
	// 受付状態とスレッドの起動を同期し、すでに起動済みならそのスレッドを使う。
	std::lock_guard lock(mutex);
	if (thread.joinable())
	{
		return;
	}

	thread = std::thread([this]
	{
		// WICを使うロードが動くスレッド自身でCOMを初期化する。
		const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		Run();

		if (SUCCEEDED(com))
		{
			CoUninitialize();
		}
	});
	accepting = true;
}

void LoadWorker::Stop()
{
	// 新規受付を終了する。未着手の通常・遷移ロードはここで破棄する。
	{
		std::lock_guard lock(mutex);
		accepting = false;
		tasks = {};
		transitionTasks = {};
	}

	// 待機中のスレッドを起こし、ロックを解放した状態で終了を待つ。
	ready.notify_one();
	if (thread.joinable())
	{
		thread.join();
	}
}

void LoadWorker::Submit(Task task, LoadPriority priority)
{
	// 受付中だけ優先度別のキューに登録する。
	{
		std::lock_guard lock(mutex);
		if (!accepting)
		{
			return;
		}

		auto &queue = priority == LoadPriority::SceneTransition ? transitionTasks : tasks;
		queue.push(std::move(task));
	}

	ready.notify_one();
}

void LoadWorker::Run()
{
	for (;;)
	{
		Task task;
		{
			// 受付終了か処理の追加を待ち、実行する項目がなければスレッドを終了する。
			std::unique_lock lock(mutex);
			ready.wait(lock, [this]
			{
				return !accepting || !transitionTasks.empty() || !tasks.empty();
			});

			if (transitionTasks.empty() && tasks.empty())
			{
				return;
			}

			// 遷移ロードを優先し、同じ優先度の中では登録順を維持する。
			auto &queue = transitionTasks.empty() ? tasks : transitionTasks;
			task = std::move(queue.front());
			queue.pop();
		}

		// 受付側を待たせないよう、取り出した処理はロック外で実行する。
		task();
	}
}
