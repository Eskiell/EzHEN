/* Copyright (C) 2025 LightningMods — OnPress misc (account, credits) */
#include "onpress.hpp"
#include "account_activator.h"
#include "progress_dialog.hpp"
#include "ez_cjson.hpp"
#include "settings_page_refresh.hpp"

#include <cstring>

static OnPressResult id_download_cheats(OnPressContext &ctx) {
  ctx.dirty = false;
  std::string reply;
  if (!IPC_Client::get_instance(true).download_cheats(nullptr, nullptr, reply)) {
    notify("notify.cheats.sync.error", "ipc");
    return OnPressResult::Consumed;
  }
  ez_cjson::Root response(reply);
  const char *state = response && cJSON_IsObject(response.get())
                          ? ez_cjson::string_item(response.get(), "state")
                          : nullptr;
  if (!state) {
    notify("notify.cheats.sync.error", "ipc_response");
    return OnPressResult::Consumed;
  }
  const int task_id = ez_cjson::int_item(response.get(), "task_id", 0);
  if (std::strcmp(state, "already_running") == 0) {
    notify("notify.cheats.sync.busy");
  }
  /* Button confirmation has completed before this handler runs. */
  cheat_progress_show(task_id > 0 ? static_cast<uint32_t>(task_id) : 0);
  if (!cheat_progress_open_page()) {
    notify("notify.cheats.sync.error", "navigation");
  }
  return OnPressResult::Consumed;
}

static OnPressResult id_activate_account(OnPressContext &ctx) {
  ctx.dirty = false;
  Activator activator(true);
  if (!activator.Valid()) {
    notify("notify.account.invalid");
    return OnPressResult::Consumed;
  }
  if (!activator.IsNotActivated()) {
    notify("notify.account.already");
    return OnPressResult::Consumed;
  }
  if (!activator.Activate()) {
    notify("notify.account.failed");
    return OnPressResult::Consumed;
  }
  notify("notify.account.activated");
  return OnPressResult::Consumed;
}

static OnPressResult id_lm_test(OnPressContext &ctx) {
  (void)ctx;
  LOG_DEBUG("LM's Test Button Pressed");
  return OnPressResult::Handled;
}

static OnPressResult id_ezhen_credits(OnPressContext &ctx) {
  (void)ctx;
  return OnPressResult::EarlyReturn;
}

static OnPressResult id_presentation_card(OnPressContext &ctx) {
  // Author and donator cards in the dynamic Toolbox XML are display-only.
  ctx.dirty = false;
  return OnPressResult::Consumed;
}

static OnPressResult id_shadowmountplus_action(OnPressContext &ctx) {
  ctx.dirty = false;
  DaemonCommands command = BREW_SHADOWMOUNTPLUS_STATUS;
  if (ctx.id == "id_smp_start") command = BREW_SHADOWMOUNTPLUS_START;
  else if (ctx.id == "id_smp_scan") command = BREW_SHADOWMOUNTPLUS_SCAN;
  else if (ctx.id == "id_smp_stop") command = BREW_SHADOWMOUNTPLUS_STOP;
  std::string reply;
  if (command != BREW_SHADOWMOUNTPLUS_STATUS &&
      !IPC_Client::get_instance(false).ipc_send_command(command, reply)) {
    notify("%s", reply.empty() ? "ShadowMountPlus operation failed" : reply.c_str());
  }
  ez::shellui::settings::refresh(ctx.instance);
  return OnPressResult::Consumed;
}

static const OnPressExactEntry kRootExact[] = {
    {"id_download_cheats", id_download_cheats},
    {"id_lm_test", id_lm_test},
    {"id_ezhen_credits", id_ezhen_credits},
    {"id_author_0xp0co", id_presentation_card},
    {"id_donator_aglx", id_presentation_card},
    {"id_donator_ljf", id_presentation_card},
    {"id_donator_szx", id_presentation_card},
    {"id_donator_xiaomao", id_presentation_card},
    {"id_donator_xie", id_presentation_card},
    {"id_smp_start", id_shadowmountplus_action},
    {"id_smp_scan", id_shadowmountplus_action},
    {"id_smp_stop", id_shadowmountplus_action},
    {"id_smp_refresh", id_shadowmountplus_action},
};

const OnPressExactEntry *onpress_misc_root_exact(size_t *count) {
  *count = sizeof(kRootExact) / sizeof(kRootExact[0]);
  return kRootExact;
}

static const OnPressExactEntry kAccountExact[] = {
    {"id_activate_account", id_activate_account},
};

const OnPressExactEntry *onpress_account_exact(size_t *count) {
  *count = sizeof(kAccountExact) / sizeof(kAccountExact[0]);
  return kAccountExact;
}
