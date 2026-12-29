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
        COMMAND_HANDLER_EX(IDC_USE_ITUNES, BN_CLICKED, OnEditChange)
        COMMAND_HANDLER_EX(IDC_USE_MUSICBRAINZ, BN_CLICKED, OnEditChange)
        COMMAND_HANDLER_EX(IDC_PREFER_RELEASE, BN_CLICKED, OnEditChange)
        COMMAND_HANDLER_EX(IDC_COMPARE_EMBEDDED, BN_CLICKED, OnEditChange)
        COMMAND_HANDLER_EX(IDC_SHOW_LINKS, BN_CLICKED, OnEditChange)
        COMMAND_HANDLER_EX(IDC_STATUS_DISPLAY, CBN_SELCHANGE, OnEditChange)
        COMMAND_HANDLER_EX(IDC_LINK_DETAILS, CBN_SELCHANGE, OnEditChange)
        COMMAND_HANDLER_EX(IDC_LINK_STATE, CBN_SELCHANGE, OnEditChange)
        COMMAND_HANDLER_EX(IDC_LINK_LARGE_TEXT, CBN_SELCHANGE, OnEditChange)
    END_MSG_MAP()

private:
    BOOL OnInitDialog(CWindow, LPARAM);
    void OnEditChange(UINT, int, CWindow);
    bool HasChanged();
    void OnChanged();
    pfc::string8 Read(int id);
    bool Checked(int id);
    int Selected(int id);
    void Select(int id, int index);
    void FillLinks(int id);
    void UpdateEnabled();

    const preferences_page_callback::ptr m_callback;
    fb2k::CDarkModeHooks m_dark;
};

BOOL CDiscordPreferences::OnInitDialog(CWindow, LPARAM) {
    m_dark.AddDialogWithControls(*this);
    uSetDlgItemText(*this, IDC_DETAILS_PATTERN, settings_details_pattern().c_str());
    uSetDlgItemText(*this, IDC_STATE_PATTERN, settings_state_pattern().c_str());
    uSetDlgItemText(*this, IDC_LARGE_TEXT_PATTERN, settings_large_text_pattern().c_str());
    uSetDlgItemText(*this, IDC_NAME_PATTERN, settings_name_pattern().c_str());
    CheckDlgButton(IDC_USE_ITUNES, settings_use_itunes() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_USE_MUSICBRAINZ, settings_use_musicbrainz() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_PREFER_RELEASE, settings_prefer_mb_release_cover() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_COMPARE_EMBEDDED, settings_compare_embedded() ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_SHOW_LINKS, settings_show_links() ? BST_CHECKED : BST_UNCHECKED);
    CComboBox status(GetDlgItem(IDC_STATUS_DISPLAY));
    status.AddString(L"Activity name");
    status.AddString(L"Top line");
    status.AddString(L"Middle line");
    FillLinks(IDC_LINK_DETAILS);
    FillLinks(IDC_LINK_STATE);
    FillLinks(IDC_LINK_LARGE_TEXT);
    Select(IDC_STATUS_DISPLAY, settings_status_display());
    Select(IDC_LINK_DETAILS, settings_link_details());
    Select(IDC_LINK_STATE, settings_link_state());
    Select(IDC_LINK_LARGE_TEXT, settings_link_large_text());
    UpdateEnabled();
    return FALSE;
}

void CDiscordPreferences::OnEditChange(UINT, int, CWindow) {
    UpdateEnabled();
    OnChanged();
}

bool CDiscordPreferences::HasChanged() {
    return Read(IDC_DETAILS_PATTERN) != settings_details_pattern()
        || Read(IDC_STATE_PATTERN) != settings_state_pattern()
        || Read(IDC_LARGE_TEXT_PATTERN) != settings_large_text_pattern()
        || Read(IDC_NAME_PATTERN) != settings_name_pattern()
        || Checked(IDC_USE_ITUNES) != settings_use_itunes()
        || Checked(IDC_USE_MUSICBRAINZ) != settings_use_musicbrainz()
        || Checked(IDC_PREFER_RELEASE) != settings_prefer_mb_release_cover()
        || Checked(IDC_COMPARE_EMBEDDED) != settings_compare_embedded()
        || Checked(IDC_SHOW_LINKS) != settings_show_links()
        || Selected(IDC_STATUS_DISPLAY) != settings_status_display()
        || Selected(IDC_LINK_DETAILS) != settings_link_details()
        || Selected(IDC_LINK_STATE) != settings_link_state()
        || Selected(IDC_LINK_LARGE_TEXT) != settings_link_large_text();
}

void CDiscordPreferences::OnChanged() {
    m_callback->on_state_changed();
}

pfc::string8 CDiscordPreferences::Read(int id) {
    pfc::string8 text;
    uGetDlgItemText(*this, id, text);
    return text;
}

bool CDiscordPreferences::Checked(int id) {
    return IsDlgButtonChecked(id) == BST_CHECKED;
}

int CDiscordPreferences::Selected(int id) {
    return CComboBox(GetDlgItem(id)).GetCurSel();
}

void CDiscordPreferences::Select(int id, int index) {
    CComboBox(GetDlgItem(id)).SetCurSel(index);
}

void CDiscordPreferences::FillLinks(int id) {
    CComboBox box(GetDlgItem(id));
    box.AddString(L"None");
    box.AddString(L"Track page");
    box.AddString(L"Artist page");
    box.AddString(L"Album page");
}

void CDiscordPreferences::UpdateEnabled() {
    BOOL on = Checked(IDC_SHOW_LINKS);
    GetDlgItem(IDC_LINK_DETAILS).EnableWindow(on);
    GetDlgItem(IDC_LINK_STATE).EnableWindow(on);
    GetDlgItem(IDC_LINK_LARGE_TEXT).EnableWindow(on);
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
    settings_set_use_itunes(Checked(IDC_USE_ITUNES));
    settings_set_use_musicbrainz(Checked(IDC_USE_MUSICBRAINZ));
    settings_set_prefer_mb_release_cover(Checked(IDC_PREFER_RELEASE));
    settings_set_compare_embedded(Checked(IDC_COMPARE_EMBEDDED));
    settings_set_show_links(Checked(IDC_SHOW_LINKS));
    settings_set_status_display(Selected(IDC_STATUS_DISPLAY));
    settings_set_link_details(Selected(IDC_LINK_DETAILS));
    settings_set_link_state(Selected(IDC_LINK_STATE));
    settings_set_link_large_text(Selected(IDC_LINK_LARGE_TEXT));
    OnChanged();
    presence_refresh();
}

void CDiscordPreferences::reset() {
    uSetDlgItemText(*this, IDC_DETAILS_PATTERN, default_details_pattern);
    uSetDlgItemText(*this, IDC_STATE_PATTERN, default_state_pattern);
    uSetDlgItemText(*this, IDC_LARGE_TEXT_PATTERN, default_large_text_pattern);
    uSetDlgItemText(*this, IDC_NAME_PATTERN, default_name_pattern);
    CheckDlgButton(IDC_USE_ITUNES, default_use_itunes ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_USE_MUSICBRAINZ, default_use_musicbrainz ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_PREFER_RELEASE, default_prefer_mb_release_cover ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_COMPARE_EMBEDDED, default_compare_embedded ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(IDC_SHOW_LINKS, default_show_links ? BST_CHECKED : BST_UNCHECKED);
    Select(IDC_STATUS_DISPLAY, default_status_display);
    Select(IDC_LINK_DETAILS, default_link_details);
    Select(IDC_LINK_STATE, default_link_state);
    Select(IDC_LINK_LARGE_TEXT, default_link_large_text);
    UpdateEnabled();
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