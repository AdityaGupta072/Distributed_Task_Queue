#include <bits/stdc++.h>
#include <iostream>
#include <mutex>
#include <thread>
#include <condition_variable>
using namespace std;

atomic<int> completedJobs(0);
 mutex printMutex;
// ===============================================================
// JOB BASE CLASS
// ===============================================================
// Base class representing a generic job (task)

class Job
{
private:
    int id;
    int priority;
    string task;

public:
    chrono::steady_clock::time_point createdTime;
    Job(int id, int priority, string task)
        : id(id), priority(priority), task(task)
    {
        createdTime = chrono::steady_clock::now();
    }

    virtual void execute()
    {
        auto startExec = chrono::steady_clock::now();

        auto latency = chrono::duration_cast<chrono::milliseconds>(
                        startExec - createdTime)
                        .count();

        if (!task.empty())
        {
            cout << "#" << id << " (" << task << ") Job is in process...." << endl;
        }
        else
        {
            return;
        }

        cout << "Latency: " << latency << " ms" << endl;
    }

    // Getter for priority (needed by the comparator)
    int getPriority() const { return priority; }

    virtual ~Job() = default;
};

class StopJob : public Job
{
public:
    StopJob() : Job(-1, -1, "") {}

    void execute() override {}
};
// ===============================================================
// SORT JOB CLASS
// ===============================================================
class Sort : public Job
{
public:
    vector<int> nums;

    // this is a constructor ':' define members initailizers nums(a)== this->nums=a;
    Sort(int id, int priority, string task, vector<int> a)
        : Job(id, priority, task), nums(a) {}

    void execute() override
    {
        Job::execute();
        sort(nums.begin(), nums.end());
        cout << "Array Sorted: ";
        for (int i : nums)
            cout << i << " ";
        cout << endl;
    }
};

// ===============================================================
// FACTORIAL JOB CLASS
// ===============================================================
class Factorial : public Job
{
public:
    int n;
    Factorial(int id, int priority, string task, int a)
        : Job(id, priority, task), n(a) {}

    long long fact(int n)
    {
        if (n == 0)
            return 1;
        return n * fact(n - 1);
    }

    void execute() override
    {
        Job::execute();
        long long ans = fact(n);
        cout << "Factorial of " << n << " is " << ans << endl;
    }
};

// ==============================================================
// PrimeRange Job class
// ==============================================================
class PrimeRange : public Job
{
    int id, L, R;

public:
    PrimeRange(int id, int priority, string task, int l, int r)
        : Job(id, priority, "PrimeRange"), L(l), R(r), id(id) {}

    void execute() override
    {
        cout << "Job #" << id << " computing primes from " << L << " to " << R << endl;
        for (int i = L; i <= R; i++)
        {
            bool isPrime = true;
            if (i < 2)
                isPrime = false;
            for (int j = 2; j * j <= i; j++)
                if (i % j == 0)
                {
                    isPrime = false;
                    break;
                }
            if (isPrime)
                cout << i << " ";
        }
        cout << endl;
    }
};

// ===============================================================
// FILE WORD COUNTER JOB CLASS
// ===============================================================
class FileWordCounter : public Job
{
private:
    string filename;

public:
    FileWordCounter(int id, int priority, string task, string filename)
        : Job(id, priority, task), filename(filename) {}

    void execute() override
    {
        Job::execute();
        ifstream file(filename);
        if (!file.is_open())
        {
            cout << "Error: Could not open file " << filename << endl;
            return;
        }

        unordered_map<string, int> freq;
        string word;
        while (file >> word)
        {
            // Clean punctuation
            word.erase(remove_if(word.begin(), word.end(),
                                 [](unsigned char c)
                                 { return ispunct(c); }),
                       word.end());
            transform(word.begin(), word.end(), word.begin(), ::tolower);
            freq[word]++;
        }
        file.close();

        cout << "Word Frequencies in " << filename << ":\n";
        
        cout << "Total unique words: " << freq.size() << endl;
    }
};

class ShortestPath : public Job
{
private:
    int n;                     // Number of nodes
    vector<vector<int>> edges; // Edge list
    int src;                   // Source node

public:
    ShortestPath(int id, int priority, string task, int n,
                 vector<vector<int>> edges, int src)
        : Job(id, priority, task), n(n), edges(edges), src(src) {}

    vector<int> shortestPathBFS()
    {
        unordered_map<int, list<int>> adj;
        for (auto e : edges)
        {
            int u = e[0], v = e[1];
            adj[u].push_back(v);
            adj[v].push_back(u);
        }

        vector<int> dist(n, INT_MAX);
        queue<int> q;
        dist[src] = 0;
        q.push(src);

        while (!q.empty())
        {
            int node = q.front();
            q.pop();

            for (auto neighbor : adj[node])
            {
                if (dist[neighbor] == INT_MAX)
                {
                    dist[neighbor] = dist[node] + 1;
                    q.push(neighbor);
                }
            }
        }

        for (int i = 0; i < n; i++)
            if (dist[i] == INT_MAX)
                dist[i] = -1;

        return dist;
    }

    void execute() override
    {
        Job::execute();
        cout << "Calculating shortest path using BFS..." << endl;

        vector<int> ans = shortestPathBFS();
        cout << "Shortest distances from node " << src << ":\n";
        for (int i = 0; i < n; i++)
        {
            cout << "Node " << i << " -> " << ans[i] << endl;
        }
        cout << endl;
    }
};

// ===============================================================
// JOB COMPARATOR for PRIORITY QUEUE
// ===============================================================
// Comparator used by the priority queue to order jobs by priority
struct JobComparator
{
    bool operator()(Job *a, Job *b)
    {
        // Return true if a has lower priority than b
        // (so higher priority jobs come first)
        return a->getPriority() < b->getPriority();
    }
};

class MyMutex
{
private:
    atomic<bool> locked;

public:
    MyMutex() : locked(false) {} // initialize atomic here

    void lock()
    {
        while (locked.exchange(true, memory_order_acquire))
        {
            this_thread::yield(); // let other threads run
        }
    }

    void unlock()
    {
        locked.store(false, memory_order_release);
    }
};

class MySemaphore
{
private:
    int count;             // available resources
    mutex mtx;             // protects count
    condition_variable cv; // to block/wake threads

public:
    MySemaphore(int initialCount = 0) : count(initialCount) {}

    void down()
    { // equivalent to wait / acquire
        unique_lock<mutex> lock(mtx);
        while (count == 0)
        {
            cv.wait(lock); // sleep until count > 0
        }
        count--;
    }

    void up()
    { // equivalent to signal / release
        unique_lock<mutex> lock(mtx);
        count++;
        cv.notify_one(); // wake one waiting thread
    }
};

// ===============================================================
// JOB QUEUE CLASS
// ===============================================================
// Thread-safe queue that stores and manages jobs
class JobQueue
{
private:
    MyMutex queueLock; // Protect the job queue
    MySemaphore full;  // Number of jobs available
    priority_queue<Job *, vector<Job *>, JobComparator> jobQueue; 
    atomic<bool> stop; // Stop signal for workers
    int highThreshold = 10;
    int lowThreshold = 3;
public:
    JobQueue() : full(0), stop(false) {}

    void push(Job *job)
    {
        queueLock.lock();

        while (jobQueue.size() > highThreshold)
        {
            queueLock.unlock();
            this_thread::sleep_for(chrono::milliseconds(100));
            queueLock.lock();
        }

        jobQueue.push(job);
        queueLock.unlock();

        full.up();
    }

    // Consumer (pull)
    Job *pull()
    {
        full.down(); // wait until at least one job exists

        queueLock.lock();
        if (stop && jobQueue.empty())
        {
            queueLock.unlock();
            return nullptr; // shutdown signal
        }

        Job *job = jobQueue.top();
        jobQueue.pop();
        queueLock.unlock();

        return job;
    }

    void shutdown(int workerCount)
    {
        stop = true;

        for (int i = 0; i < workerCount; i++)
        {
            push(new StopJob());
        }
    }

    bool isEmpty()
    {
        queueLock.lock();
        bool empty = jobQueue.empty();
        queueLock.unlock();
        return empty;
    }

    int size()
    {
        queueLock.lock();
        int sz = jobQueue.size();
        queueLock.unlock();
        return sz;
    }

private:
    int fullAvailableThreads()
    {
        // estimate threads blocked on full
        return 0; // we cannot exactly know, but up() during shutdown is enough
    }
};

// ===============================================================
// PRODUCER CLASS
// ===============================================================
// Responsible for creating jobs and pushing them to the queue
class Producer
{
private:
    int id = 0;
    JobQueue &queue;
    int jobCreated;

    // Assign priority based on job type
    int assignPriority(string task)
    {
        if (task == "Sort")
            return 5;
        else if (task == "Factorial")
            return 3;
        else if (task == "ShortestPath")
            return 9;
        else if (task == "PrimeRange")
            return 4;
        else if (task == "FileWordCounter")
            return 10;

        return 0;
    }

public:
    Producer(int id, int jobCreated, JobQueue &q)
        : id(id), jobCreated(jobCreated), queue(q) {}

    // Create and push Sort job
    void createSortJob()
    {
        int priority = assignPriority("Sort");
        id++;
        Job *job = new Sort(id, priority, "Sort", {5, 3, 2, 4, 1, 2, 0, 1, 8, 9});
        queue.push(job);
        jobCreated++;
        {lock_guard<mutex> lock(printMutex);      
        cout << "New Sort Job #" << id << " with priority " << priority << " created." << endl;}
    }

    // Create and push Factorial job
    void createFactorialJob()
    {
        int priority = assignPriority("Factorial");
        id++;
        Job *job = new Factorial(id, priority, "Factorial", 10);
        queue.push(job);
        jobCreated++;
        {lock_guard<mutex> lock(printMutex);      
        cout << "New Factorial Job #" << id << " with priority " << priority << " created." << endl;}
    }
    void createShortestPathJob()
    {
        int priority = assignPriority("ShortestPath");
        id++;
        vector<vector<int>> edges = {
            {0, 1}, {0, 2}, {1, 3}, {2, 3}, {3, 4}, {4, 5}};
        Job *job = new ShortestPath(id, priority, "ShortestPath", 6, edges, 0);
        queue.push(job);
        {lock_guard<mutex> lock(printMutex);      
        cout << "A new Shortest Path Job #" << id << " created." << endl;}
    }

    void createPrimeRangeJob()
    {
        int priority = assignPriority("PrimeRange");
        id++;
        int l = 1, r = 500;
        Job *job = new PrimeRange(id, priority, "PrimeRange", l, r);
        queue.push(job);
        {lock_guard<mutex> lock(printMutex);      
        cout << "A new Prime Range Job #" << id << " created." << endl;}
    }
    void createFileWordCounterJob(string filename)
    {
        int priority = assignPriority("FileWordCounter");
        id++;

        Job *job = new FileWordCounter(
            id,
            priority,
            "FileWordCounter",
            filename);

        queue.push(job);

        {
            lock_guard<mutex> lock(printMutex);

            cout << "New File Word Counter Job #"
                << id
                << " created.\n";
        }
    }
};

// ===============================================================
// CONSUMER CLASS
// ===============================================================
// Represents a worker thread that fetches and executes jobs
class Consumer
{
private:
    int id;
    JobQueue &queue;

public:
    Consumer(int id, JobQueue &q) : id(id), queue(q) {}

    void operator()()
    {
        while (true)
        {
            Job *job = queue.pull();

            
            if (dynamic_cast<StopJob *>(job))
            {
                delete job;
                break;
            }

            {
                lock_guard<mutex> lock(printMutex);
                cout << "Worker #" << id << " fetched a job." << endl;
            }

            auto jobStart = chrono::steady_clock::now();

            job->execute();

            auto jobEnd = chrono::steady_clock::now();

            auto jobTime =
                chrono::duration_cast<chrono::milliseconds>(
                    jobEnd - jobStart)
                    .count();

            {
                lock_guard<mutex> lock(printMutex);
                cout << "Worker #" << id
                     << " completed job in "
                     << jobTime
                     << " ms\n";
            }

            delete job;

            completedJobs++;
        }

        {
            lock_guard<mutex> lock(printMutex);
            cout << "Worker #" << id << " shutting down.\n";
        }
    }
};

// ===============================================================
// WORKERPOOL CLASS
// ===============================================================
// Manages multiple worker threads
class WorkerPool
{
private:
    vector<thread> workers;
    JobQueue &queue;

    atomic<int> activeWorkers;
    atomic<bool> running;

    int minThreads = 30;
    int maxThreads = 70;

    thread scalerThread;

public:

    WorkerPool(int n, JobQueue &q)
        : queue(q), activeWorkers(n), running(true) {}

    void addWorker()
    {
        int newID = activeWorkers.fetch_add(1) + 1;

        workers.emplace_back(
            Consumer(newID, queue));
    }

    void removeWorker()
    {
        if (activeWorkers > minThreads)
        {
            queue.push(new StopJob());
            activeWorkers.fetch_sub(1);
        }
    }

    void start()
    {
        int initialWorkers = activeWorkers.load();

        for (int i = 0; i < initialWorkers; i++)
        {
            workers.emplace_back(
                Consumer(i + 1, queue));
        }

        scalerThread = thread([this]()
        {
            while(running)
            {
                int size = queue.size();

                if(size > 8 && activeWorkers < maxThreads)
                {
                    addWorker();
                    cout<<"Scaling UP workers"<<endl;
                }

                else if(size < 3 && activeWorkers > minThreads)
                {
                    removeWorker();
                    cout<<"Scaling DOWN workers"<<endl;
                }

                this_thread::sleep_for(
                    chrono::milliseconds(500));
            }
        });
    }

    void join()
    {
        running = false;

        if (scalerThread.joinable())
            scalerThread.join();

        queue.shutdown(activeWorkers);

        for (auto &t : workers)
        {
            if (t.joinable())
                t.join();
        }
    }
};

// ===============================================================
// MAIN FUNCTION
// ===============================================================
int main()
{
    JobQueue queue;

    Producer producer1(1, 0, queue);

    WorkerPool pool(50, queue);

    auto startTime =
        chrono::steady_clock::now();

    pool.start();

    // Create jobs (5 × 5 = 25 jobs total)
    for (int i = 0; i < 2000; i++)
    {
        producer1.createSortJob();
        producer1.createFactorialJob();
        producer1.createPrimeRangeJob();
        producer1.createFileWordCounterJob(
            "computer_science_long_text.txt");
        producer1.createShortestPathJob();
    }

    while (!queue.isEmpty())
    {
        this_thread::sleep_for(
            chrono::milliseconds(100));
    }


    pool.join();

    auto endTime =
        chrono::steady_clock::now();

    auto totalTime =
        chrono::duration_cast<
            chrono::milliseconds>(
            endTime - startTime)
            .count();

    cout << "\n=============================\n";

    cout << "Total Jobs Completed: "
         << completedJobs << endl;

    cout << "Total Execution Time: "
         << totalTime
         << " ms\n";

    if (completedJobs > 0)
    {
        cout << "Average Time Per Job: "
             << totalTime / completedJobs
             << " ms\n";
    }

    cout << "Throughput: "
         << (completedJobs * 1000.0) /
                max(1LL, totalTime)
         << " jobs/sec\n";

    cout << "All jobs processed successfully.\n";

    return 0;
}