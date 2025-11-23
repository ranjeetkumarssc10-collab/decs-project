#include "httplib.h"
#include "cache.h"
#include "database.h"
#include <iostream>
#include<sched.h>
#include <fstream>

struct CpuTimes {
    long long user, nice, system, idle, iowait, irq, softirq, steal;
};
CpuTimes getCpuTimesForCore(int coreId=0) {
    std::ifstream file("/proc/stat");
    CpuTimes times{};
    std::string cpu;

    std::string target = "cpu" + std::to_string(coreId);

    while (file >> cpu) {
        if (cpu == target) {
            file >> times.user >> times.nice >> times.system >> times.idle
                 >> times.iowait >> times.irq >> times.softirq >> times.steal;
            break;
        }
    }
    return times;
}


unsigned long long getDiskIoTime() {
    std::string path = "/sys/block/sda/stat";
    std::ifstream file(path);

    std::vector<unsigned long long> v;
    unsigned long long x;

    while (file >> x) v.push_back(x);

    return v[9];
}

unsigned long long d1 = getDiskIoTime();

double getDiskUtilPercent(const std::string& disk, int intervalMs = 5*60*1000) {
    unsigned long long d2 = getDiskIoTime();
    double delta = d2 - d1;
    return (delta / intervalMs) * 100.0;
}

CpuTimes t1 = getCpuTimesForCore(0);
CpuTimes t2;
double getCoreUsage(int coreId=0, int intervalMs = 5*60*1000) {

    long long idle1 = t1.idle + t1.iowait;
    long long idle2 = t2.idle + t2.iowait;

    long long nonIdle1 = t1.user + t1.nice + t1.system + t1.irq + t1.softirq + t1.steal;
    long long nonIdle2 = t2.user + t2.nice + t2.system + t2.irq + t2.softirq + t2.steal;

    long long total1 = idle1 + nonIdle1;
    long long total2 = idle2 + nonIdle2;

    double totalDiff = total2 - total1;
    double idleDiff = idle2 - idle1;

    return (totalDiff - idleDiff) / totalDiff * 100.0;
}

bool pin_to_cpu(int cpu) {
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(cpu, &cpuset);
    return (sched_setaffinity(0, sizeof(cpuset), &cpuset) == 0);
}

int main() {
    if (!pin_to_cpu(0)) {
        std::cerr << "Server CPU affinity failed\n";
    } else {
        std::cout << "Server pinned to CPU 0\n";
    }
    
    // Shared Cache initialization
    ThreadSafeLRUCache cache(5);

    httplib::Server svr;

    // ------------------------- CREATE -------------------------
    svr.Post("/create", [&](const httplib::Request &req, httplib::Response &res) {
        Database db;
        if (!db.connect("localhost", "cppuser", "cpppass", "testdb", 3306)) {
            res.status = 500;
            res.set_content("DB connection failed", "text/plain");
            return;
        }

        auto key = req.get_param_value("key");
        auto value = req.get_param_value("value");

        if (key.empty() || value.empty()) {
            res.status = 400;
            res.set_content("Missing key or value", "text/plain");
            return;
        }

        if (!db.put(key, value)) {
            res.status = 500;
            res.set_content("DB put failed", "text/plain");
            return;
        }

        cache.put(key, value);
        res.status = 200;
        res.set_content("Created", "text/plain");
    });

    // ------------------------- READ -------------------------
    svr.Get("/read", [&](const httplib::Request &req, httplib::Response &res) {
        Database db;
        if (!db.connect("localhost", "cppuser", "cpppass", "testdb", 3306)) {
            res.status = 500;
            res.set_content("DB connection failed", "text/plain");
            return;
        }

        auto key = req.get_param_value("key");
        if (key.empty()) {
            res.status = 400;
            res.set_content("Missing key", "text/plain");
            return;
        }

        auto cached = cache.get(key);
        if (cached.has_value()) {
            res.status = 200;
            res.set_content(cached.value(), "text/plain");
            return;
        }

        auto dbv = db.get(key);
        if (!dbv.has_value()) {
            res.status = 404;
            res.set_content("Not found", "text/plain");
            return;
        }

        cache.put(key, dbv.value());
        res.status = 200;
        res.set_content(dbv.value(), "text/plain");
    });

    // ------------------------- DELETE -------------------------
    svr.Post("/delete", [&](const httplib::Request &req, httplib::Response &res) {
        Database db;
        if (!db.connect("localhost", "cppuser", "cpppass", "testdb", 3306)) {
            res.status = 500;
            res.set_content("DB connection failed", "text/plain");
            return;
        }

        auto key = req.get_param_value("key");
        if (key.empty()) {
            res.status = 400;
            res.set_content("Missing key", "text/plain");
            return;
        }

        if (!db.del(key)) {
            res.status = 500;
            res.set_content("DB delete failed", "text/plain");
            return;
        }

        cache.erase(key);
        res.status = 200;
        res.set_content("Deleted", "text/plain");
    });

    svr.Get("/getutilization", [&](const httplib::Request &req, httplib::Response &res) {
        t2 = getCpuTimesForCore(0);
        std::cout << "CPU utilization "<< getCoreUsage() << "%\n";
        std::cout << "Disk utilization I/O " << getDiskUtilPercent("sda", 5*60*1000) << "%\n";
        d1 = getDiskIoTime();
        t1 = getCpuTimesForCore(0);
    });
    // ------------------------- SERVER START -------------------------
    std::cout << "Server running on http://127.0.0.1:5000\n";
    svr.listen("127.0.0.1", 5000);
    return 0;
}
