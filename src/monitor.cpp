#include "monitor.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <numeric>
#include <proc/readproc.h>
#include <sstream>
#include <thread>

namespace app {
SystemMonitor::SystemMonitor() {
  num_cores = std::thread::hardware_concurrency();
  
  if (num_cores == 0)
    num_cores = 1;
}

SystemMetricsData SystemMonitor::get_metrics() {
  SystemMetricsData data;
  update_memory(data);
  unsigned long long sys_delta = update_cpu(data);
  update_processes(data, sys_delta);
  return data;
}

void SystemMonitor::update_memory(SystemMetricsData &data) {
  std::ifstream file("/proc/meminfo");
  std::string line;
  long long mem_free = 0, buffers = 0, cached = 0;

  while (std::getline(file, line)) {
    std::istringstream iss(line);
    std::string key;
    long long value;
    std::string unit;
    if (iss >> key >> value >> unit) {
      if (key == "MemTotal:")
        data.mem_total_mb = value / 1024;
      else if (key == "MemFree:")
        mem_free = value / 1024;
      else if (key == "Buffers:")
        buffers = value / 1024;
      else if (key == "Cached:")
        cached = value / 1024;
    }
  }
  data.mem_used_mb = data.mem_total_mb - (mem_free + buffers + cached);
}

unsigned long long SystemMonitor::update_cpu(SystemMetricsData &data) {
  std::ifstream file("/proc/stat");
  std::string line;
  std::getline(file, line);

  std::istringstream iss(line);
  std::string cpu_label;
  iss >> cpu_label;

  std::vector<unsigned long long> times;
  unsigned long long time_val;
  while (iss >> time_val)
    times.push_back(time_val);

  if (times.size() < 4)
    return 0;

  unsigned long long idle = times[3] + (times.size() > 4 ? times[4] : 0);
  unsigned long long total = std::accumulate(times.begin(), times.end(), 0ULL);

  unsigned long long diff_idle = idle - prev_idle;
  unsigned long long diff_total = total - prev_total;

  if (diff_total != 0) {
    data.cpu_usage_percent = 100.0 * (diff_total - diff_idle) / diff_total;
  }

  prev_idle = idle;
  prev_total = total;

  return diff_total;
}

void SystemMonitor::update_processes(SystemMetricsData &data,
                                     unsigned long long sys_delta) {
  std::vector<ProcessInfo> current_procs;
  std::unordered_map<int, unsigned long long> current_proc_times;

  PROCTAB *proc = openproc(PROC_FILLMEM | PROC_FILLSTAT | PROC_FILLSTATUS |
                           PROC_FILLCOM | PROC_FILLUSR);

  if (!proc)
    return;

  proc_t *proc_info;

  while ((proc_info = readproc(proc, NULL)) != NULL) {
    ProcessInfo p;
    p.pid = proc_info->tid;
    p.name = proc_info->cmd ? proc_info->cmd : "unknown";
    p.mem_mb = proc_info->vm_rss / 1024;
    p.cpu_percent = 0.0;

    unsigned long long proc_total_time = proc_info->utime + proc_info->stime;
    current_proc_times[p.pid] = proc_total_time;

    if (sys_delta > 0 && prev_proc_times.count(p.pid)) {
      unsigned long long proc_delta = proc_total_time - prev_proc_times[p.pid];
      p.cpu_percent = 100.0 * num_cores * proc_delta / sys_delta;
    }

    current_procs.push_back(p);
    freeproc(proc_info);
  }

  closeproc(proc);
  prev_proc_times = current_proc_times;

  std::sort(current_procs.begin(), current_procs.end(),
            [](const ProcessInfo &a, const ProcessInfo &b) {
              return a.cpu_percent > b.cpu_percent;
            });

  int top_n = std::min(10, (int)current_procs.size());
  data.top_processes.assign(current_procs.begin(),
                            current_procs.begin() + top_n);
}
} // namespace app