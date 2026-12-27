#pragma once

#include <ez/settings.hpp>

#include <cstddef>
#include <string_view>

namespace ez::overlay {

struct MetricUi {
  int metric;
  const char *name;
  const char *title_key;
  const char *desc_key;
  const char *enable_id;
  const char *order_id;
};

inline constexpr MetricUi kMetricUi[] = {
    {ez::kOverlayMetricFps, "fps", "overlay.fps", "overlay.fps.desc",
     "id_overlay_fps", "id_overlay_fps_order"},
    {ez::kOverlayMetricCpu, "cpu", "overlay.cpu", "overlay.cpu.desc",
     "id_overlay_cpu", "id_overlay_cpu_order"},
    {ez::kOverlayMetricGpu, "gpu", "overlay.gpu", "overlay.gpu.desc",
     "id_overlay_gpu", "id_overlay_gpu_order"},
    {ez::kOverlayMetricMemory, "memory", "overlay.ram", "overlay.ram.desc",
     "id_overlay_ram", "id_overlay_ram_order"},
    {ez::kOverlayMetricIp, "ip", "overlay.ip", "overlay.ip.desc",
     "id_overlay_ip", "id_overlay_ip_order"},
    {ez::kOverlayMetricFan, "fan", "overlay.fan", "overlay.fan.desc",
     "id_overlay_fan", "id_overlay_fan_order"},
};

inline constexpr std::size_t kMetricUiCount =
    sizeof(kMetricUi) / sizeof(kMetricUi[0]);

inline const MetricUi *metric_ui_by_metric(int metric) {
  for (const auto &row : kMetricUi) {
    if (row.metric == metric)
      return &row;
  }
  return nullptr;
}

inline const MetricUi *metric_ui_by_name(std::string_view name) {
  for (const auto &row : kMetricUi) {
    if (name == row.name)
      return &row;
  }
  return nullptr;
}

inline bool metric_toggle_on(const ez::Settings &s, int metric) {
  switch (metric) {
  case ez::kOverlayMetricFps:
    return s.overlay_fps;
  case ez::kOverlayMetricCpu:
    return s.overlay_cpu;
  case ez::kOverlayMetricGpu:
    return s.overlay_gpu;
  case ez::kOverlayMetricMemory:
    return s.overlay_ram;
  case ez::kOverlayMetricIp:
    return s.overlay_ip;
  case ez::kOverlayMetricFan:
    return s.overlay_fan;
  default:
    return false;
  }
}

} // namespace ez::overlay
