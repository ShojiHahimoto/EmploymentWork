#include "Manager/SaveWorker.h"

SaveWorker::~SaveWorker()
{
	Stop();
}

void SaveWorker::Start()
{
	// 受付状態とスレッドの起動を同期し、すでに起動済みならそのスレッドを使う。
	std::lock_guard lock(mutex);
	if (thread.joinable())
	{
		return;
	}

	thread = std::thread([this]
	{
		Run();
	});
	accepting = true;
}

void SaveWorker::Stop()
{
	// 新規受付を終了する。受付済みのキューはワーカーが処理を続ける。
	{
		std::lock_guard lock(mutex);
		accepting = false;
	}

	// 待機中のスレッドを起こし、ロックを解放した状態で終了を待つ。
	ready.notify_one();
	if (thread.joinable())
	{
		thread.join();
	}
}

void SaveWorker::Submit(Task task)
{
	// 受付中だけ保存キューに登録する。
	{
		std::lock_guard lock(mutex);
		if (!accepting)
		{
			return;
		}

		tasks.push(std::move(task));
	}

	ready.notify_one();
}

void SaveWorker::Run()
{
	for (;;)
	{
		Task task;
		{
			// 受付終了か処理の追加を待ち、実行する項目がなければスレッドを終了する。
			std::unique_lock lock(mutex);
			ready.wait(lock, [this]
			{
				return !accepting || !tasks.empty();
			});

			if (tasks.empty())
			{
				return;
			}

			task = std::move(tasks.front());
			tasks.pop();
		}

		// 受付側を待たせないよう、取り出した処理はロック外で実行する。
		task();
	}
}
