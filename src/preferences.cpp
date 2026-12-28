#include <helpers/foobar2000+atl.h>
#include <helpers/atl-misc.h>
#include <helpers/DarkMode.h>
#include "presence.h"
#include "resource.h"
#include "settings.h"

namespace {

class CDiscordPreferences : public CDialogImpl<CDiscordPreferences>, public preferences_page_instance {
public:
    CDiscordPreferences(preferences_page_callback::ptr callback) : m_callback(callback) {}

    enum { IDD = IDD_DISCORD_PREFERENCES };

    t_uint32 get_state();
    void apply();
    void reset();

    BEGIN_MSG_MAP_EX(CDiscordPreferences)
        MSG_WM_INITDIALOG(OnInitDialog)
        COMMAND_HANDLER_EX(IDC_DETAILS_PATTERN, EN_CHANGE, OnEditChange)
        COMMAND_HANDLER_EX(IDC_STATE_PATTERN, EN_CHANGE, OnEditChange)
        COMMAND_HANDLER_EX(IDC_LARGE_TEXT_PATTERN, EN_CHANGE, OnEditChange)
        COMMAND_HANDLER_EX(IDC_NAME_PATTERN, EN_CHANGE, OnEditChange)
    END_MSG_MAP()

private:
    BOOL OnInitDialog(CWindow, LPARAM);
    void OnEditChange(UINT, int, CWindow);
    bool HasChanged();
    void OnChanged();
    pfc::string8 Read(int id);

    const preferences_page_callback::ptr m_callback;
    fb2k::CDarkModeHooks m_dark;
};

BOOL CDiscordPreferences::OnInitDialog(CWindow, LPARAM) {
    m_dark.AddDialogWithControls(*this);
    uSetDlgItemText(*this, IDC_DETAILS_PATTERN, settings_details_pattern().c_str());
    uSetDlgItemText(*this, IDC_STATE_PATTERN, settings_state_pattern().c_str());
    uSetDlgItemText(*this, IDC_LARGE_TEXT_PATTERN, settings_large_text_pattern().c_str());
    uSetDlgItemText(*this, IDC_NAME_PATTERN, settings_name_pattern().c_str());
    return FALSE;
}

void CDiscordPreferences::OnEditChange(UINT, int, CWindow) {
    OnChanged();
}

bool CDiscordPreferences::HasChanged() {
    return Read(IDC_DETAILS_PATTERN) != settings_details_pattern()
        || Read(IDC_STATE_PATTERN) != settings_state_pattern()
        || Read(IDC_LARGE_TEXT_PATTERN) != settings_large_text_pattern()
        || Read(IDC_NAME_PATTERN) != settings_name_pattern();
}

void CDiscordPreferences::OnChanged() {
    m_callback->on_state_changed();
}

pfc::string8 CDiscordPreferences::Read(int id) {
    pfc::string8 text;
    uGetDlgItemText(*this, id, text);
    return text;
}

t_uint32 CDiscordPreferences::get_state() {
    t_uint32 state = preferences_state::resettable | preferences_state::dark_mode_supported;
    if (HasChanged()) state |= preferences_state::changed;
    return state;
}

void CDiscordPreferences::apply() {
    pfc::string8 text;
    uGetDlgItemText(*this, IDC_DETAILS_PATTERN, text);
    settings_set_details_pattern(text.c_str());
    settings_set_state_pattern(Read(IDC_STATE_PATTERN).c_str());
    settings_set_large_text_pattern(Read(IDC_LARGE_TEXT_PATTERN).c_str());
    settings_set_name_pattern(Read(IDC_NAME_PATTERN).c_str());
    OnChanged();
    presence_refresh();
}

void CDiscordPreferences::reset() {
    uSetDlgItemText(*this, IDC_DETAILS_PATTERN, default_details_pattern);
    uSetDlgItemText(*this, IDC_STATE_PATTERN, default_state_pattern);
    uSetDlgItemText(*this, IDC_LARGE_TEXT_PATTERN, default_large_text_pattern);
    uSetDlgItemText(*this, IDC_NAME_PATTERN, default_name_pattern);
    OnChanged();
}

class preferences_page_discord : public preferences_page_impl<CDiscordPreferences> {
public:
    const char* get_name() { return "Discord Rich Presence"; }
    GUID get_guid() { return { 0xaea259ff, 0xd5ae, 0x4bbb, { 0xa1, 0x6e, 0x3c, 0x3f, 0x15, 0xce, 0x2c, 0xfc } }; }
    GUID get_parent_guid() { return guid_tools; }
};

preferences_page_factory_t<preferences_page_discord> g_preferences_page_factory;

}