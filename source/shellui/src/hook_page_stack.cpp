/* Copyright (C) 2025 LightningMods
 *
 * Legacy Settings' normal back-button path pops through SettingPageStack
 * directly. UIManager.Pop is only a public wrapper and does not observe that
 * path, so page-owned cleanup belongs in OnPopping(outgoing, incoming).
 *
 * Existing page elements are refreshed after the incoming page is activated.
 */

#include "hooked_funcs.hpp"

#include "onpress_policy.hpp"
#include "progress_dialog.hpp"
#include "task_progress.hpp"
#include "remote_play.hpp"
#include "shellui_state.hpp"
#include "file_browser_ui.hpp"
#include "settings_page_refresh.hpp"
#include "toolbox_route.hpp"

#include <ez/ipc_client.hpp>
#include <ez/platform.h>

void SettingPageStackOnPopping_Hook(MonoObject *instance,
                                    MonoObject *outgoing,
                                    MonoObject *incoming) {
  if (shellui_hooks_are_ready() && outgoing) {
    ez::shellui::settings::release(outgoing);
    if (cheat_progress_handle_popping(outgoing)) {
      g_ui.leave_page(toolbox::Page::CheatProgress);
      LOG_DEBUG("cheat_progress_xml: progress page popped and state cleared");
    } else if (task_progress_handle_popping(outgoing)) {
      g_ui.leave_page(toolbox::Page::TaskProgress);
      LOG_DEBUG("task_progress_xml: progress page popped and state cleared");
    } else if (remote_play_handle_popping(outgoing)) {
      g_ui.leave_page(toolbox::Page::RemotePlay);
      LOG_DEBUG("remote_play_xml: page popped and parent route restored");
    } else if (g_ui.active_page == toolbox::Page::FileBrowser) {
      const bool browser_parent =
          ez::shellui::file_browser::leave_active_page();
      if (!browser_parent)
        g_ui.leave_page(toolbox::Page::FileBrowser);
      LOG_DEBUG("file_browser_xml: page popped; browser_parent=%d",
                browser_parent ? 1 : 0);
    } else if (toolbox::restores_parent_on_pop(g_ui.active_page)) {
      const toolbox::Page child = g_ui.active_page;
      g_ui.leave_page(child);
      LOG_DEBUG("child page %u popped", static_cast<unsigned>(child));
    }
  }

  const auto &hooks = ez::shellui::runtime().hooks;
  if (hooks.setting_page_stack_on_popping)
    hooks.setting_page_stack_on_popping(instance, outgoing, incoming);
}

void SettingPageOnActivated_Hook(MonoObject *page, int transition) {
  const auto &hooks = ez::shellui::runtime().hooks;
  if (hooks.setting_page_on_activated)
    hooks.setting_page_on_activated(page, transition);
  // Firmware TransitionType.Pop = 2. This is reached after stack transition completion.
  if (shellui_hooks_are_ready() && page && transition == 2) {
    const ez::UiThreadRpcScope ui_rpc_scope;
    ez::shellui::settings::refresh(page);
    const std::string reset_id = task_progress_take_element_reset();
    if (!reset_id.empty()) {
      (void)ez::shellui::settings::reset_element(page, reset_id);
    }
  }
}

void SettingListCleanup_Hook(MonoObject *page) {
  ez::shellui::settings::release(page);
  const auto &hooks = ez::shellui::runtime().hooks;
  if (hooks.setting_list_cleanup)
    hooks.setting_list_cleanup(page);
}
