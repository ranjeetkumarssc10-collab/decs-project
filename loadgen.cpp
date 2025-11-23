#include "httplib.h"
#include <iostream>
#include <thread>
#include <atomic>
#include <vector>
#include <chrono>
#include <random>
#include <mutex>
#include <sched.h>

bool pin_to_cpu(int cpu) {
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(cpu, &cpuset);
    return (sched_setaffinity(0, sizeof(cpuset), &cpuset) == 0);
}


std::atomic<bool> running(true);
std::mutex stats_lock;

// global stats
long long total_latency = 0;   // sum of latency in microseconds
long long total_requests = 0;  // number of operations done

// random key generator
std::string random_key(int length = 6) {
    static const char charset[] =
        "abcdefghijklmnopqrstuvwxyz0123456789";
    thread_local std::mt19937 rng(std::random_device{}());
    thread_local std::uniform_int_distribution<> dist(0, sizeof(charset) - 2);

    std::string key;
    for (int i = 0; i < length; i++)
        key += charset[dist(rng)];
    return key;
}

void do_create(httplib::Client &cli, const std::string &key) {
    cli.Post("/create", httplib::Params{{"key", key}, {"value", "test"}});
}

void do_read(httplib::Client &cli, const std::string &key) {
    cli.Get(("/read?key=" + key).c_str());
}

void do_delete(httplib::Client &cli, const std::string &key) {
    cli.Post("/delete", httplib::Params{{"key", key}});
}

// -------------- Worker Loop ----------------

void worker_create(int id) {
    httplib::Client cli("127.0.0.1", 5000);

    while (running) {
        std::string key = random_key();
        auto start = std::chrono::high_resolution_clock::now();
        do_create(cli, key);
        auto end = std::chrono::high_resolution_clock::now();
        long latency = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        std::lock_guard<std::mutex> lock(stats_lock);
        total_latency += latency;
        total_requests++;
    }
}

void worker_read(int id) {
    httplib::Client cli("127.0.0.1", 5000);

    while (running) {
        std::string key = random_key();
        auto start = std::chrono::high_resolution_clock::now();
        do_read(cli, key);
        auto end = std::chrono::high_resolution_clock::now();
        long latency = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        std::lock_guard<std::mutex> lock(stats_lock);
        total_latency += latency;
        total_requests++;
    }
}

void worker_delete(int id) {
    httplib::Client cli("127.0.0.1", 5000);

    while (running) {
        std::string key = random_key();
        auto start = std::chrono::high_resolution_clock::now();
        do_delete(cli, key);
        auto end = std::chrono::high_resolution_clock::now();
        long latency = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();

        std::lock_guard<std::mutex> lock(stats_lock);
        total_latency += latency;
        total_requests++;
    }
}

// -------- Run a stage and compute stats ----------

void run_stage(int threads, int minutes, void (*func)(int)) {
    running = true;
    total_latency = 0;
    total_requests = 0;

    std::vector<std::thread> ts;

    auto stage_start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < threads; i++)
        ts.emplace_back(func, i);

    std::this_thread::sleep_for(std::chrono::minutes(minutes));
    running = false;

    for (auto &t : ts) t.join();

    auto stage_end = std::chrono::high_resolution_clock::now();
    double stage_seconds = std::chrono::duration_cast<std::chrono::seconds>(stage_end - stage_start).count();

    double avg_latency = (total_requests > 0) ? (double)total_latency / total_requests : 0;
    double throughput = (double)total_requests / stage_seconds;

    std::cout << "Avg Latency: " << avg_latency << " us\n";
    std::cout << "Avg Throughput: " << throughput << " req/sec\n\n";
}

// ---------------- Main ------------------

int main(int argc, char **argv) {
    httplib::Client cli("127.0.0.1", 5000);
    if (!pin_to_cpu(1)) {
        std::cerr << "Server CPU affinity failed\n";
    } else {
        std::cout << "Server pinned to CPU 1\n";
    }
    if (argc != 3) {
        std::cout << "Usage: " << argv[0] << " <threads> <minutes_per_stage>\n";
        return 1;
    }

    int threads = std::stoi(argv[1]);
    int minutes = std::stoi(argv[2]);

    std::cout << "\n===== CREATE STAGE =====\n";
    run_stage(threads, minutes, worker_create);
    cli.Get("/getutilization");

    std::cout << "===== READ STAGE =====\n";
    run_stage(threads, minutes, worker_read);
    cli.Get("/getutilization");

    std::cout << "===== DELETE STAGE =====\n";
    run_stage(threads, minutes, worker_delete);
    cli.Get("/getutilization");

    std::cout << "\nLoad test completed.\n";
    return 0;
}

// ./loadgen 1 5
// ./loadgen 2 5
// ./loadgen 3 5
// ./loadgen 4 5
// ./loadgen 5 5