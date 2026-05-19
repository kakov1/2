#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace app {
struct ProcessInfo final {
  int pid;
  std::string name;
  double cpu_percent;
  long long mem_mb;
};

struct SystemMetricsData final {
  double cpu_usage_percent = 0.0;
  long long mem_total_mb = 0;
  long long mem_used_mb = 0;
  std::vector<ProcessInfo> top_processes;
};

class SystemMonitor final {
private:
  unsigned long long prev_total = 0;
  unsigned long long prev_idle = 0;
  std::unordered_map<int, unsigned long long> prev_proc_times;
  int num_cores;

public:
  SystemMonitor();
  SystemMetricsData get_metrics();

private:
  void update_memory(SystemMetricsData &data);
  unsigned long long update_cpu(SystemMetricsData &data);
  void update_processes(SystemMetricsData &data, unsigned long long sys_delta);
};
} // namespace app
