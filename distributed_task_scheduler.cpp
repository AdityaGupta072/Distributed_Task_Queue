#include <bits/stdc++.h>
#include <iostream>
#include <mutex>
#include <thread>
#include <condition_variable>
using namespace std;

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
    Job(int id, int priority, string task)
        : id(id), priority(priority), task(task) {}

    virtual void execute()
    {
        if (!task.empty())
        {
            cout << "#" << id << " (" << task << ") Job is in process...." << endl;
        }
        else
        {
            return;
        }
    }

    // Getter for priority (needed by the comparator)
    int getPriority() const { return priority; }

    virtual ~Job() = default;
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
        for (auto &p : freq)
            cout << p.first << " -> " << p.second << endl;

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
    queue<Job *> jobQueue;
    atomic<bool> stop; // Stop signal for workers

public:
    JobQueue() : full(0), stop(false) {}

    void push(Job *job)
    {
        queueLock.lock();
        jobQueue.push(job);
        queueLock.unlock();
        full.up(); // signal: one job added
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

        Job *job = jobQueue.front();
        jobQueue.pop();
        queueLock.unlock();

        return job;
    }

    void shutdown()
    {
        stop = true;
        // release all threads that might be blocked on full.down()
        while (fullAvailableThreads() > 0)
        {
            full.up();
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
        cout << "New Sort Job #" << id << " with priority " << priority << " created." << endl;
    }

    // Create and push Factorial job
    void createFactorialJob()
    {
        int priority = assignPriority("Factorial");
        id++;
        Job *job = new Factorial(id, priority, "Factorial", 10);
        queue.push(job);
        jobCreated++;
        cout << "New Factorial Job #" << id << " with priority " << priority << " created." << endl;
    }
    void createShortestPathJob()
    {
        int priority = assignPriority("ShortestPath");
        id++;
        vector<vector<int>> edges = {
            {0, 1}, {0, 2}, {1, 3}, {2, 3}, {3, 4}, {4, 5}};
        Job *job = new ShortestPath(id, priority, "ShortestPath", 6, edges, 0);
        queue.push(job);
        cout << "A new Shortest Path Job #" << id << " created." << endl;
    }

    void createPrimeRangeJob()
    {
        int priority = assignPriority("PrimeRange");
        id++;
        int l = 1, r = 500;
        Job *job = new PrimeRange(id, priority, "PrimeRange", l, r);
        queue.push(job);
        cout << "A new Prime Range Job #" << id << " created." << endl;
    }
    void createFileWordCounterJob(string filename)
    {
        int priority = assignPriority("FileWordCounter");
        id++;
        Job *job = new FileWordCounter(id, priority, "FileWordCounter", filename);
        queue.push(job);
        cout << "New File Word Counter Job #" << id << " created for file: " << filename << endl;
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

    // Overloaded () operator allows object to be used as a thread function
    void operator()()
    {
        while (true)
        {
            Job *job = queue.pull();
            if (job == nullptr)
                break; // stop signal received
            cout << "Worker #" << id << " fetched a job." << endl;
            job->execute();
            delete job; // clean up after completion
        }
        cout << "Worker #" << id << " shutting down." << endl;
    }
};

// ===============================================================
// WORKERPOOL CLASS
// ===============================================================
// Manages multiple worker threads
class WorkerPool
{
private:
    int numWorkers;
    vector<thread> workers;
    JobQueue &queue;

public:
    WorkerPool(int n, JobQueue &q) : numWorkers(n), queue(q) {}

    void start()
    {
        for (int i = 0; i < numWorkers; i++)
        {
            workers.emplace_back(Consumer(i + 1, queue));
        }
    }

    void join()
    {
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

    // Create jobs
    producer1.createSortJob();
    producer1.createFactorialJob();
    producer1.createShortestPathJob();
    producer1.createPrimeRangeJob();
    producer1.createFileWordCounterJob("computer_science_long_text.txt");

    WorkerPool pool(3, queue);
    pool.start();
    // Let jobs run for a while

    // Stop worker threads gracefully
    queue.shutdown();
    pool.join();

    cout << "All jobs processed. Shutting down system." << endl;
    return 0;
}
