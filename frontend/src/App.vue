<script setup lang="ts">
import { ref, onMounted, onUnmounted } from "vue";

interface ProcessInfo {
  pid: number;
  name: string;
  cpu_percent: number;
  mem_mb: number;
}

interface SystemMetrics {
  timestamp?: number;
  cpu?: { total_usage_percent: number };
  memory?: { used_mb: number; total_mb: number };
  top_processes?: ProcessInfo[];
  status?: string;
}

const metrics = ref<SystemMetrics | null>(null);
let eventSource: EventSource | null = null;

onMounted(() => {
  eventSource = new EventSource("http://localhost:8080/api/metrics");

  eventSource.onmessage = (event) => {
    metrics.value = JSON.parse(event.data);
  };

  eventSource.onerror = (error) => {
    console.error("Ошибка SSE:", error);
  };
});

onUnmounted(() => {
  if (eventSource) eventSource.close();
});
</script>

<template>
  <main class="monitor">
    <header>
      <h1>Resource monitor</h1>
      <span
        class="status pulse"
        v-if="metrics && metrics.status !== 'initializing'"
        >● Connected</span
      >
      <span class="status" v-else>○ Connecting...</span>
    </header>

    <div v-if="metrics?.status === 'initializing'" class="loading">
    </div>

    <div v-else-if="metrics" class="dashboard">
      <div class="widgets">
        <div class="card">
          <h2>CPU Load</h2>
          <div class="value">{{ metrics.cpu?.total_usage_percent }}%</div>
          <div class="bar-bg">
            <div
              class="bar-fill"
              :style="{ width: `${metrics.cpu?.total_usage_percent}%` }"
            ></div>
          </div>
        </div>

        <div class="card">
          <h2>Memory Usage</h2>
          <div class="value">
            {{ metrics.memory?.used_mb }} / {{ metrics.memory?.total_mb }} MB
          </div>
          <div class="bar-bg">
            <div
              class="bar-fill"
              :style="{
                width: `${(metrics.memory!.used_mb / metrics.memory!.total_mb) * 100}%`,
              }"
            ></div>
          </div>
        </div>
      </div>

      <div class="process-list">
        <h2>Top Processes</h2>
        <table>
          <thead>
            <tr>
              <th>PID</th>
              <th>NAME</th>
              <th>CPU %</th>
              <th>MEM (MB)</th>
            </tr>
          </thead>
          <tbody>
            <tr v-for="proc in metrics.top_processes" :key="proc.pid">
              <td class="pid">{{ proc.pid }}</td>
              <td class="name">{{ proc.name }}</td>
              <td class="cpu">{{ proc.cpu_percent.toFixed(1) }}</td>
              <td class="mem">{{ proc.mem_mb }}</td>
            </tr>
          </tbody>
        </table>
      </div>
    </div>
  </main>
</template>

<style scoped>
.monitor {
  font-family: "Courier New", Courier, monospace;
  background-color: #0d1117;
  color: #c9d1d9;
  padding: 2rem;
  min-height: 100vh;
}

header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  border-bottom: 1px solid #30363d;
  padding-bottom: 1rem;
  margin-bottom: 2rem;
}

h1 {
  margin: 0;
  color: #58a6ff;
}

.status.pulse {
  color: #3fb950;
  animation: pulse 2s infinite;
}

@keyframes pulse {
  0% {
    opacity: 1;
  }
  50% {
    opacity: 0.5;
  }
  100% {
    opacity: 1;
  }
}

.widgets {
  display: flex;
  gap: 2rem;
  margin-bottom: 2rem;
}

.card {
  background: #161b22;
  border: 1px solid #30363d;
  border-radius: 6px;
  padding: 1.5rem;
  flex: 1;
}

.card h2 {
  margin-top: 0;
  font-size: 1.2rem;
  color: #8b949e;
}
.card .value {
  font-size: 2rem;
  font-weight: bold;
  margin-bottom: 1rem;
}

.bar-bg {
  background: #0d1117;
  height: 12px;
  border-radius: 6px;
  overflow: hidden;
}
.bar-fill {
  background: #3fb950;
  height: 100%;
  transition: width 0.3s ease;
}

.process-list {
  background: #161b22;
  border: 1px solid #30363d;
  border-radius: 6px;
  padding: 1.5rem;
}

table {
  width: 100%;
  border-collapse: collapse;
  text-align: left;
}

th,
td {
  padding: 0.75rem;
  border-bottom: 1px solid #30363d;
}

th {
  color: #8b949e;
  font-weight: normal;
}
tbody tr:hover {
  background-color: #21262d;
}

.pid {
  color: #ff7b72;
}
.name {
  color: #d2a8ff;
  font-weight: bold;
}
.cpu,
.mem {
  color: #79c0ff;
}
</style>
