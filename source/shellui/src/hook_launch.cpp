/* Copyright (C) 2025 LightningMods — P0 split. */


#include "hooked_funcs.hpp"
#include "ipc.hpp"
#include "external_symbols.hpp"
#include "toolbox_i18n.hpp"
#include <ez/platform.h>
#include <ez/system_tmp.h>
#include <string>
#include <fstream>
#include <sys/stat.h>

#include "shellui_state.hpp"
#include <cstring>

void save_appid(int value, const char* filename) {
    mkdir(EZ_SYSTEM_TMP_ROOT, 0777);
    std::ofstream file(filename);
    file << value;
}

static void log_launch_failure(MonoString *title_id, int args_size,
                               const LaunchAppParam *param, int result,
                               bool patch_payload_active) {
  const std::string title = title_id ? Mono_to_String(title_id) : "<null>";
  LOG_WARN("ShellUI LaunchApp title_id=%s args_size=%d param_size=%d patch_payload=%d returned 0x%08x",
           title.c_str(), args_size,
           param ? static_cast<int>(param->size) : -1,
           patch_payload_active ? 1 : 0,
           static_cast<unsigned int>(result));
}

int LaunchApp(MonoString* titleId, uint64_t* args, int argsSize, LaunchAppParam *param){
  auto &rt = ez::shellui::runtime();
  const auto orig = rt.hooks.launch_app;
  if (!shellui_hooks_are_ready())
    return orig ? orig(titleId, args, argsSize, param) : -1;

#if 1
   if(!if_exists(EZ_SYSTEM_TMP_PATCH_PLUGIN)) {
      LOG_DEBUG("patch payload not running .. returning with orig");
      int ret = orig ? orig(titleId, args, argsSize, param) : -1;
      if (ret < 0) {
         log_launch_failure(titleId, argsSize, param, ret, false);
         if (static_cast<unsigned int>(ret) !=
             SCE_LNC_UTIL_ERROR_ALREADY_RUNNING_KILL_NEEDED)
           notify("notify.app.launch_failed", ret);
         return ret;
      }

      rt.app_launched = true;
      return ret;

   }
#endif
  LOG_DEBUG("LaunchApp called with titleId: %s, argsSize: %d, param->size: %d", mono_string_to_utf8(titleId), argsSize, param->size);
  notify("notify.app.launching", mono_string_to_utf8(titleId));

  int ret = orig ? orig(titleId, args, argsSize, param) : -1;
  if (ret < 0) {
    log_launch_failure(titleId, argsSize, param, ret, true);
    if (static_cast<unsigned int>(ret) !=
        SCE_LNC_UTIL_ERROR_ALREADY_RUNNING_KILL_NEEDED)
      notify("notify.app.launch_failed", ret);
    return ret;
  }

  rt.app_launched = true;

  LOG_DEBUG("LaunchApp returned 0x%x", static_cast<unsigned int>(ret));

  save_appid(ret, EZ_SYSTEM_TMP_APP_LAUNCHED);
  return ret;

}

int sceRegMgrGetInt_hook(long regid, int* out_val){
  if (!shellui_hooks_are_ready()) {
    int original_ret = 0;
    if (!__sys_regmgr_call ||
        __sys_regmgr_call(2, regid, &original_ret, out_val,
                          SCE_REGMGR_INT_SIZE))
      return SCE_REGMGR_ERROR_PRM_REGID;
    return original_ret;
  }

  const bool dis_tids = shellui_settings().display_tids;

  if(dis_tids && regid == SCE_REGMGR_ENT_KEY_DEVENV_TOOL_SHELLUI_disp_titleid){
    if (out_val) {
       *out_val = 1;
    }
    LOG_DEBUG("RegMGR lookup called for SHELLUI_disp_titleid, spoofing out_var to 1");
    return 0;
  }

  int ret = 0;
  if(__sys_regmgr_call(2, regid, &ret, out_val, SCE_REGMGR_INT_SIZE)){
    LOG_ERROR("sceRegMgrGetInt_hook: Failed to get regid 0x%lx, ret %d", regid, ret);
    ret = SCE_REGMGR_ERROR_PRM_REGID;
  }

  return ret;
}
static std::string extractTIDFromURI(const std::string& url) {
    const std::string prefix = "titleId=";
    size_t pos = url.find(prefix);
    
    if (pos != std::string::npos) {
        pos += prefix.length();
        size_t end = url.find('&', pos);
        if (end == std::string::npos) {
            return url.substr(pos);
        } else {
            return url.substr(pos, end - pos);
        }
    }
    return std::string(); // Not found
}

void createJson_hook(MonoObject* inst, MonoObject* array, MonoString* id, MonoString* label, MonoString* actionUrl, MonoString* actionId, MonoString* messageId, MonoObject* subMenu, bool enable) {
    const auto orig = ez::shellui::runtime().hooks.create_json;
    if (!shellui_hooks_are_ready()) {
        if (orig)
            orig(inst, array, id, label, actionUrl, actionId, messageId,
                 subMenu, enable);
        return;
    }

    std::string id_str = Mono_to_String(id);

    LOG_DEBUG("createJson_hook: %p id: %s, label: %s, actionUrl: %s, actionId: %s, messageId: %s", 
               static_cast<void *>(inst), id_str.c_str(), 
               Mono_to_String(label).c_str(), 
               Mono_to_String(actionUrl).c_str(), 
               Mono_to_String(actionId).c_str(), 
               Mono_to_String(messageId).c_str());

    if(!shellui_settings().ezhen_game_opts) {
        if (orig)
            orig(inst, array, id, label, actionUrl, actionId, messageId, subMenu, enable);
        return;
    }

    // Only extract and update titleId if one is found in the current URL
    std::string extracted_tid = extractTIDFromURI(Mono_to_String(actionUrl));
    if (!extracted_tid.empty() && extracted_tid != g_ui.current_menu_tid) {
        g_ui.current_menu_tid = extracted_tid;
        //notify("Current menu titleId: %s", g_ui.current_menu_tid.c_str());
        LOG_DEBUG("Updated menu titleId: %s", g_ui.current_menu_tid.c_str());
    }
    if(id_str == "MENU_ID_CHECK_PATCH"){  
      //createJson_hook: 8815fec90 id: MENU_ID_CHECK_PATCH, label: , actionUrl: pspatchcheck:check-for-update?titleid=CUSA01127, actionId: , messageId: msgid_check_update
        if (orig) {
            orig(inst, array,
                 mono_string_new(Root_Domain, "MENU_ID_PATCHES"),
                 mono_string_new(Root_Domain,
                                 toolbox_i18n::tr("patches.game_menu")),
                 mono_string_new(Root_Domain, "EzHEN?Patches_not_open"),
                 actionId, nullptr, subMenu, enable);
            orig(inst, array,
                 mono_string_new(Root_Domain, "MENU_ID_CHEATS"),
                 mono_string_new(Root_Domain,
                                 toolbox_i18n::tr("cheats.game_menu")),
                 mono_string_new(Root_Domain, "EzHEN?Cheats_not_open"),
                 actionId, nullptr, subMenu, enable);
        }
        return;
    }

    if (orig)
        orig(inst, array, id, label, actionUrl, actionId, messageId, subMenu, enable);
}
