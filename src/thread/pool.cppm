
export module thread.pool;

import singleton;
import BS.thread_pool;

export class ThreadPool :
    public BS::priority_thread_pool,
    public Singleton<ThreadPool>
{};