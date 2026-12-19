// Folio-styled window chrome:
// - FolioTabBar: tmux-style numbered top tab strip with blue session badge,
//   flat 1:name 2:name tabs, active sort indicator, and + button.
// - FolioPathBar: compact bottom (or top) path bar with / breadcrumbs, inline
//   TextField slot, VISUAL/chord status pills, and minimal view/sort/help/menu
//   controls.
#pragma once

#include "core/entry.h"
#include "ui/pane.h"

#include <FL/Fl_Widget.H>

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace flo::ui {

struct SortVisual {
    const char *label;
    const char *icon;
    const char *tip;
};
SortVisual sort_visual(SortMode m);

class FolioTabBar : public Fl_Widget {
public:
    static constexpr int kHeight = 35;

    FolioTabBar(int x, int y, int w, int h);

    void tabs(std::vector<std::string> labels, int active);
    void sort(SortMode m);

    void on_select(std::function<void(int)> fn) { select_ = std::move(fn); }
    void on_close(std::function<void(int)> fn) { close_ = std::move(fn); }
    void on_new(std::function<void()> fn) { new_ = std::move(fn); }
    void on_sort_cycle(std::function<void(int dir)> fn) { sort_cycle_ = std::move(fn); }
    void on_context(std::function<void(int index, int x, int y)> fn) { context_ = std::move(fn); }

    bool is_free(int ex, int ey) const;

    void draw() override;
    int handle(int event) override;
    void resize(int x, int y, int w, int h) override;

private:
    struct Rect {
        int x = 0, y = 0, w = 0, h = 0;
        bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
    };
    void compute_layout() const;
    void ensure_visible(int idx);

    std::vector<std::string> labels_;
    int active_ = 0;
    SortMode sort_ = SortMode::Name;
    int scroll_x_ = 0;
    int hover_tab_ = -1;
    bool hover_close_ = false;
    bool hover_sort_ = false;
    bool hover_new_ = false;

    mutable Rect badge_r_, tabs_r_, sort_r_, new_r_;
    mutable std::vector<Rect> tab_rs_;
    mutable std::vector<Rect> close_rs_;
    mutable int total_tabs_w_ = 0;

    std::function<void(int)> select_, close_;
    std::function<void()> new_;
    std::function<void(int)> sort_cycle_;
    std::function<void(int, int, int)> context_;
};

class FolioPathBar : public Fl_Widget {
public:
    static constexpr int kHeight = 28;

    enum class Button { Help, NewTab, ClearFilter, View, Sort, Menu, CloseSplit };

    FolioPathBar(int x, int y, int w, int h);

    void at_bottom(bool on);
    bool is_at_bottom() const { return at_bottom_; }
    void segments(std::vector<std::pair<std::string, std::string>> crumbs);
    void view(Pane::View v);
    void sort(SortMode m);
    void editing(bool on);
    void visual_mode(bool on);
    void pending_key(const std::string &k);
    void filter_state(bool active, const std::string &label = {});
    void shows_new_tab(bool on);
    void shows_close_split(bool on);
    void notice(const std::string &text);

    void field_rect(int &fx, int &fy, int &fw, int &fh) const;
    bool button_rect(Button b, int &bx, int &by, int &bw, int &bh) const;
    bool is_free(int ex, int ey) const;

    void on_navigate(std::function<void(const std::string &path)> fn) { navigate_ = std::move(fn); }
    void on_edit_path(std::function<void()> fn) { edit_path_ = std::move(fn); }
    void on_help(std::function<void()> fn) { help_ = std::move(fn); }
    void on_new_tab(std::function<void()> fn) { new_tab_ = std::move(fn); }
    void on_clear_filter(std::function<void()> fn) { clear_filter_ = std::move(fn); }
    void on_view_cycle(std::function<void()> fn) { view_cycle_ = std::move(fn); }
    void on_view_menu(std::function<void()> fn) { view_menu_ = std::move(fn); }
    void on_sort_menu(std::function<void()> fn) { sort_menu_ = std::move(fn); }
    void on_sort_cycle(std::function<void(int dir)> fn) { sort_cycle_ = std::move(fn); }
    void on_menu(std::function<void()> fn) { menu_ = std::move(fn); }
    void on_close_split(std::function<void()> fn) { close_split_ = std::move(fn); }

    void draw() override;
    int handle(int event) override;
    void resize(int x, int y, int w, int h) override;

private:
    struct Rect {
        int x = 0, y = 0, w = 0, h = 0;
        bool empty() const { return w <= 0 || h <= 0; }
        bool contains(int px, int py) const { return !empty() && px >= x && px < x + w && py >= y && py < y + h; }
    };
    struct CrumbGeom {
        Rect r;
        int sep_x = -1;
    };
    void compute_layout() const;

    bool at_bottom_ = true;
    std::vector<std::pair<std::string, std::string>> crumbs_;
    Pane::View view_ = Pane::View::Columns;
    SortMode sort_ = SortMode::Name;
    bool editing_ = false;
    bool visual_ = false;
    std::string pending_;
    bool filter_active_ = false;
    std::string filter_label_;
    bool shows_new_tab_ = true;
    bool shows_close_split_ = false;
    std::string notice_;

    int hover_crumb_ = -1;
    int hover_btn_ = -1; // -1 none, else int(Button)

    mutable Rect crumbs_r_, visual_r_, chord_r_;
    mutable Rect btn_r_[7];
    mutable std::vector<CrumbGeom> crumb_g_;

    std::function<void(const std::string &)> navigate_;
    std::function<void()> edit_path_, help_, new_tab_, clear_filter_, view_cycle_, view_menu_, sort_menu_, menu_,
        close_split_;
    std::function<void(int)> sort_cycle_;
};

} // namespace flo::ui
