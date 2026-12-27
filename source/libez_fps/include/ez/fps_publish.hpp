/* Copyright (C) 2026 LightningMods */
#pragma once

#include <ez/fps_sample.h>

namespace ez {
namespace fps {

bool publish_open();
void publish_close();
void publish(const EzFpsSample &sample);

} // namespace fps
} // namespace ez
