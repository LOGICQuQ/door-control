#pragma once
#include "mbed.h"
#include "SSD1306.h"
#include "Buttons4.h"
#include "UidStore.h"
#include "Uids.h"

class DoorUi {
public:
    enum class Mode {
        Idle,
        AdminMenu,
        AddWaitCard,
        DelWaitCard,
        Message
    };

    DoorUi(SSD1306& oled, Buttons4& buttons, UidStore& store)
        : _oled(oled), _buttons(buttons), _store(store)
    {}

    void show_idle()
    {
        _mode = Mode::Idle;
        render_idle();
    }

    void enter_admin()
    {
        _mode = Mode::AdminMenu;
        _menu_index = 0;
        render_menu();
    }

    // Call periodically (after buttons.update()).
    // Returns true if UI state changed (for debug), not required.
    bool tick()
    {
        bool changed = false;

        if (_mode == Mode::AdminMenu) {
            if (_buttons.up.fell())   { if (_menu_index > 0) _menu_index--; changed = true; render_menu(); }
            if (_buttons.down.fell()) { if (_menu_index < 2) _menu_index++; changed = true; render_menu(); }

            if (_buttons.back.fell()) {
                show_idle();
                return true;
            }

            if (_buttons.ok.fell()) {
                if (_menu_index == 0) { // Add
                    _mode = Mode::AddWaitCard;
                    render_add_wait();
                    return true;
                } else if (_menu_index == 1) { // Delete
                    _mode = Mode::DelWaitCard;
                    render_del_wait();
                    return true;
                } else { // Exit
                    show_idle();
                    return true;
                }
            }
        }
        else if (_mode == Mode::AddWaitCard || _mode == Mode::DelWaitCard) {
            if (_buttons.back.fell()) {
                _mode = Mode::AdminMenu;
                render_menu();
                return true;
            }
        }
        // Message mode is time-based (handled by show_message()).

        return changed;
    }

    Mode mode() const { return _mode; }

    // Called by main when a user card UID is read in normal mode
    void show_access_approved()
    {
        show_message("Access approved", 1200ms);
    }

    void show_access_denied()
    {
        show_message("Access denied", 1200ms);
    }

    // Called by main when a UID is read while in admin add/delete states.
    void on_card_presented_admin(const Uid4& admin_uid, const Uid4& card_uid)
    {
        if (_mode == Mode::AddWaitCard) {
            // ignore admin card in add
            if (card_uid == admin_uid) {
                show_message("Admin card ignored", 1500ms);
                _mode = Mode::AdminMenu;
                render_menu();
                return;
            }

            auto r = _store.add(card_uid);
            if (r == UidStore::AddResult::Added) show_message("Added", 1200ms);
            else if (r == UidStore::AddResult::AlreadyExists) show_message("Already in system", 1500ms);
            else if (r == UidStore::AddResult::Full) show_message("List full", 1500ms);
            else show_message("Flash error", 1500ms);

            _mode = Mode::AdminMenu;
            render_menu();
        }
        else if (_mode == Mode::DelWaitCard) {
            if (card_uid == admin_uid) {
                show_message("admin card cannot be delete", 2000ms);
                _mode = Mode::AdminMenu;
                render_menu();
                return;
            }

            auto r = _store.remove(card_uid);
            if (r == UidStore::DelResult::Deleted) show_message("Deleted", 1200ms);
            else if (r == UidStore::DelResult::NotFound) show_message("This card is not in the system", 2200ms);
            else show_message("Flash error", 1500ms);

            _mode = Mode::AdminMenu;
            render_menu();
        }
    }

private:
    SSD1306& _oled;
    Buttons4& _buttons;
    UidStore& _store;

    Mode _mode = Mode::Idle;
    int _menu_index = 0;

    void oled_clear_print(const char* l0, const char* l1 = "", const char* l2 = "", const char* l3 = "")
    {
        _oled.clear();
        _oled.setCursor(0, 0);  _oled.print(l0);
        _oled.setCursor(0, 16); _oled.print(l1);
        _oled.setCursor(0, 32); _oled.print(l2);
        _oled.setCursor(0, 48); _oled.print(l3);
        _oled.update();
    }

    void render_idle()
    {
        oled_clear_print("Door Control", "Present card...", "", "");
    }

    void render_menu()
    {
        // Simple 3 item menu with '>' pointer
        const char* a = (_menu_index == 0) ? "> Add user"    : "  Add user";
        const char* b = (_menu_index == 1) ? "> Delete user" : "  Delete user";
        const char* c = (_menu_index == 2) ? "> Exit"        : "  Exit";

        char line0[32];
        snprintf(line0, sizeof(line0), "Admin Menu (%d/10)", (int)_store.count());

        oled_clear_print(line0, a, b, c);
    }

    void render_add_wait()
    {
        oled_clear_print("Admin: Add", "Present card", "to add", "BACK=cancel");
    }

    void render_del_wait()
    {
        oled_clear_print("Admin: Delete", "Present card", "to delete", "BACK=cancel");
    }

    void show_message(const char* msg, chrono::milliseconds duration)
    {
        (void)duration;
        // Keep implementation simple: block for duration.
        // If you prefer non-blocking UI, tell me and I’ll convert to timers.
        oled_clear_print(msg, "", "", "");
        ThisThread::sleep_for(duration);
    }
};
