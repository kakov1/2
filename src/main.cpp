#include "common.hpp"
#include "monitor.hpp"
#include <chrono>
#include <httplib.h>
#include <iostream>
#include <mutex>
#include <nlohmann/json.hpp>
#include <thread>

using namespace app;

struct SharedState {
  std::mutex mutex;
  Json current_metrics;
};

void metrics_collector_thread(SystemMonitor &monitor, SharedState &state) {
  while (true) {
    SystemMetricsData sys_data = monitor.get_metrics();

    Json new_metrics = {
        {"timestamp", std::time(nullptr)},
        {"cpu",
         {{"total_usage_percent",
           std::round(sys_data.cpu_usage_percent * 10.0) / 10.0}}},
        {"memory",
         {{"used_mb", sys_data.mem_used_mb},
          {"total_mb", sys_data.mem_total_mb}}},
        {"top_processes", Json::array()}};

    for (auto &&proc : sys_data.top_processes) {
      new_metrics["top_processes"].push_back(
          {{"pid", proc.pid},
           {"name", proc.name},
           {"cpu_percent", std::round(proc.cpu_percent * 10.0) / 10.0},
           {"mem_mb", proc.mem_mb}});
    }

    {
      std::lock_guard<std::mutex> lock(state.mutex);
      state.current_metrics = new_metrics;
    }

    std::this_thread::sleep_for(std::chrono::seconds(1));
  }
}

int main() {
  SystemMonitor monitor;
  SharedState state;

  std::thread collector(metrics_collector_thread, std::ref(monitor),
                        std::ref(state));

  httplib::Server server;

  server.set_mount_point("/", "./public");

  server.Get("/api/metrics", [&state](const httplib::Request &req,
                                      httplib::Response &res) {
    res.set_header("Content-Type", "text/event-stream");
    res.set_header("Cache-Control", "no-cache");
    res.set_header("Connection", "keep-alive");
    res.set_header("Access-Control-Allow-Origin", "*");

    res.set_chunked_content_provider(
        "text/event-stream", [&state](size_t offset, httplib::DataSink &sink) {
          Json metrics_copy;

          {
            std::lock_guard<std::mutex> lock(state.mutex);
            metrics_copy = state.current_metrics;
          }

          if (metrics_copy.is_null()) {
            metrics_copy = {{"status", "initializing"}};
          }

          std::string sse_payload = "data: " + metrics_copy.dump() + "\n\n";
          sink.write(sse_payload.c_str(), sse_payload.size());

          std::this_thread::sleep_for(std::chrono::seconds(1));
          return true;
        });
  });

  std::cout << "Starting server on http://localhost:8080..." << std::endl;
  server.listen("0.0.0.0", 8080);

  collector.join();

  return 0;
}
