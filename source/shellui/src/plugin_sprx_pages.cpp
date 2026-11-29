#include "plugin_sprx_pages.hpp"

#include "toolbox_i18n.hpp"
#include "toolbox_route.hpp"

#include <algorithm>
#include <string_view>

namespace eta::shellui::plugin_pages {

std::string plugin_list_status(bool running, bool auto_start) {
  if (running && auto_start)
    return toolbox_i18n::tr("plugins.external.status.running_autostart");
  if (running)
    return toolbox_i18n::tr("plugins.external.status.running");
  if (auto_start)
    return toolbox_i18n::tr("plugins.external.status.stopped_autostart");
  return toolbox_i18n::tr("plugins.external.status.stopped");
}

std::string sprx_list_status(const SprxInventoryItem &entry) {
  if (entry.loaded_for_current_target)
    return toolbox_i18n::tr("sprx.status.loaded");
  if (entry.matches_current_target)
    return toolbox_i18n::tr("sprx.status.matches");
  return toolbox_i18n::tr("sprx.status.inactive");
}

/* White menu icon matching each known plugin's function (generated from
 * bootstrapper/assets/icons/icon_xml_plug_*.svg). Unknown plugins get the
 * generic plugin icon. */
static std::string plugin_icon_path(std::string_view id) {
  const char *name = "icon_xml_plugins";
  if (id == "FTPS00001") name = "icon_xml_plug_ftp";
  else if (id == "NTPS00001") name = "icon_xml_plug_ntp";
  else if (id == "DPIV00001") name = "icon_xml_plug_dpi";
  else if (id == "DASH00001") name = "icon_xml_plug_dash";
  else if (id == "MGAL00001") name = "icon_xml_plug_gallery";
  else if (id == "UPDT00001") name = "icon_xml_plug_updater";
  else if (id == "NEOP00001") name = "icon_xml_plug_neo";
  else if (id == "ORBM00001") name = "icon_xml_plug_orbit";
  return std::string("/user/data/etaHEN/assets/") + name + ".png";
}

void append_plugin_list_links(
    ps5ui::Page &page, const std::vector<PluginInventoryItem> &plugins,
    const std::vector<dynamic_ui::PluginSettingsLink> &settings) {
  for (const PluginInventoryItem &plugin : plugins) {
    /* The Plugin Updater must always stay enabled and auto-starting (it is how every
     * other plugin gets (re)installed), so the generic Run/Auto-start/Delete page would
     * only invite turning it off by mistake. Skip straight to its own contributed page
     * (the plugin list to download) instead of the generic per-plugin config page. */
    if (plugin.plugin_id == "UPDT00001") {
      const auto it = std::ranges::find(settings, plugin.plugin_id,
                                        &dynamic_ui::PluginSettingsLink::plugin_id);
      if (it != settings.end()) {
        page.link(std::string(kPluginItemPrefix) + plugin.plugin_id, plugin.name,
                  it->resource, plugin_list_status(plugin.running, plugin.auto_start),
                  plugin_icon_path(plugin.plugin_id));
        continue;
      }
    }
    page.link(std::string(kPluginItemPrefix) + plugin.plugin_id, plugin.name,
              toolbox::external_plugin_config_xml(plugin.plugin_id),
              plugin_list_status(plugin.running, plugin.auto_start),
              plugin_icon_path(plugin.plugin_id));
  }
}

void fill_plugin_config(ps5ui::Page &page, const PluginInventoryItem &plugin,
                        const dynamic_ui::PluginSettingsLink *settings) {
  /* The Plugin Updater always stays enabled and auto-starting; its own page (linked
   * directly from the plugin list, see append_plugin_list_links) is the plugin-download
   * list, not this generic Run/Auto-start/Delete page. Kept here too in case this page
   * is ever reached for it some other way. */
  if (plugin.plugin_id != "UPDT00001")
    page.toggle(std::string(kPluginRunPrefix) + plugin.plugin_id,
                toolbox_i18n::tr("plugins.external.run"), plugin.running,
                toolbox_i18n::tr("plugins.external.run.sub"))
        .toggle(std::string(kPluginAutoStartPrefix) + plugin.plugin_id,
                toolbox_i18n::tr("plugins.external.autostart"), plugin.auto_start,
                toolbox_i18n::tr("plugins.external.autostart.sub"));
  if (settings)
    page.link("id_external_plugin_settings_" + plugin.plugin_id, settings->title,
              settings->resource,
              settings->description.empty()
                  ? std::optional<std::string>{}
                  : std::optional<std::string>{settings->description});
  /* The Plugin Updater is how every other plugin is (re)installed: it cannot
   * be deleted from the UI. */
  if (plugin.plugin_id == "UPDT00001") return;
  page.button(std::string(kPluginDeletePrefix) + plugin.plugin_id,
              toolbox_i18n::tr("plugins.external.delete"), std::nullopt,
              std::nullopt, std::nullopt, ps5ui::Style::None,
              toolbox_i18n::tr("plugins.external.delete.confirm"),
              toolbox_i18n::tr("account.activate.confirm_phrase"));
}

void append_sprx_list_links(ps5ui::Page &page,
                            const std::vector<SprxInventoryItem> &sprx) {
  for (const SprxInventoryItem &entry : sprx)
    page.link(std::string(kSprxItemPrefix) + entry.id, entry.id,
              toolbox::sprx_config_xml(entry.id), sprx_list_status(entry));
}

void fill_sprx_config(ps5ui::Page &page, const SprxInventoryItem &entry) {
  page.label("id_external_sprx_status_" + entry.id, sprx_list_status(entry))
      .label("id_external_sprx_path_" + entry.id, entry.path)
      .toggle(std::string(kSprxEnabledPrefix) + entry.id,
              toolbox_i18n::tr("sprx.enabled"), entry.enabled,
              toolbox_i18n::tr("sprx.enabled.sub"))
      .button(std::string(kSprxDeletePrefix) + entry.id,
              toolbox_i18n::tr("sprx.delete"), std::nullopt,
              toolbox_i18n::tr("sprx.delete.sub"), std::nullopt,
              ps5ui::Style::None, toolbox_i18n::tr("sprx.delete.confirm"));
}

} // namespace eta::shellui::plugin_pages
