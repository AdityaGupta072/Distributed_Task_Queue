+-----------------+
|     Job         |
+-----------------+
| - id: int       |
| - priority: int |
| - taskData: any |
+-----------------+
| +execute(): void|
+-----------------+

           |
           v
+------------------------------------------------------+
|      JobQueue                                        |
+------------------------------------------------------+
| - queue: priority_queue<Job> or queue<Job>           |
| - mutex: std::mutex                                  |
| - cv: std::condition_variable                        |
+------------------------------------------------------+
| +push(Job): void                                     |
| +pop(): Job                                          |
| +isEmpty(): bool                                     |
| +size(): int                                         |
+------------------------------------------------------+

           ^
           |
+--------------------+           +--------------------+
|   Producer         |           |   Worker (Consumer)|
+--------------------+           +--------------------+
| - id: int          |           | - id: int          |
| - queue: *JobQueue |           | - queue: *JobQueue |
| - jobsToCreate: int|           |                    |
+--------------------+           +--------------------+
| +produce(): void   |           | +consume(): void   |
+--------------------+           +--------------------+

           \                          /
            \                        /
             \                      /
              v                    v
          +-------------------------------+
          |     WorkerPool                |
          +-------------------------------+
          | - workers: vector<thread>     |
          | - jobQueue: JobQueue*         |
          | - numWorkers: int             |
          +-------------------------------+
          | +startWorkers(): void         |
          | +stopWorkers(): void          |
          +-------------------------------+

                   |
                   v
          +-------------------------+
          |      main()             |
          +-------------------------+
          | - Creates JobQueue      |
          | - Creates Producers     |
          | - Starts WorkerPool     |
          | - Joins threads         |
          +-------------------------+
