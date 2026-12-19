#include "ui/folio_bars.h"

#include "fltk-omarchy/i18n.h"
#include "fltk-omarchy/icons.h"
#include "fltk-omarchy/paint.h"
#include "fltk-omarchy/text.h"
#include "fltk-omarchy/theme.h"

#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <cmath>

namespace flo::ui {

SortVisual sort_visual(SortMode m) {
    switch (m) {
    case SortMode::Kind:
    case SortMode::KindDesc: return {"Kind", "sort-kind", "Sorted by kind"};
    case SortMode::Newest: return {"Newest", "sort-newest", "Newest first"};
    case SortMode::Oldest: return {"Oldest", "sort-oldest", "Oldest first"};
    case SortMode::Size:
    case SortMode::SizeAsc: return {"Size", "sort-size", "Biggest first"};
    case SortMode::Name:
    case SortMode::NameDesc:
    default: return {"Name", "sort-name", "Sorted by name"};
    }
}

static const char *view_icon_name(Pane::View v) {
    switch (v) {
    case Pane::View::Columns: return "columns";
    case Pane::View::List: return "list";
    case Pane::View::Grid: return "grid";
    case Pane::View::Groups: return "groups";
    case Pane::View::Space: return "space";
    }
    return "columns";
}

// ===========================================================================
// FolioTabBar

FolioTabBar::FolioTabBar(int x, int y, int w, int h) : Fl_Widget(x, y, w, h) {
    box(FL_NO_BOX);
    clear_visible_focus();
}

void FolioTabBar::tabs(std::vector<std::string> labels, int active) {
    labels_ = std::move(labels);
    active_ = std::clamp(active, 0, std::max(0, int(labels_.size()) - 1));
    if (hover_tab_ >= int(labels_.size()))
        hover_tab_ = -1;
    compute_layout();
    ensure_visible(active_);
    redraw();
}

void FolioTabBar::sort(SortMode m) {
    if (sort_ == m)
        return;
    sort_ = m;
    redraw();
}

void FolioTabBar::resize(int X, int Y, int W, int H) {
    Fl_Widget::resize(X, Y, W, H);
    compute_layout();
    ensure_visible(active_);
}

void FolioTabBar::compute_layout() const {
    const int side_pad = w() < 300 ? 8 : 14;
    const int top_pad = 14;
    const int row_h = 19;
    const int row_y = y() + top_pad;
    const int gap = 8;

    // Left tmux-style blue session badge: [folder icon + count]
    std::string cnt = std::to_string(std::max<size_t>(1, labels_.size()));
    int cnt_w = int(std::ceil(fo::text::width(cnt, fo::text::BOLD, 12)));
    int badge_w = 12 + 11 + 4 + cnt_w;
    badge_r_ = {x() + side_pad, row_y, badge_w, row_h};

    // Far right '+' button
    new_r_ = {x() + w() - side_pad - row_h, row_y, row_h, row_h};

    // Right sort indicator button
    SortVisual sv = sort_visual(sort_);
    int sort_label_w = int(std::ceil(fo::text::width(fo::tr(sv.label), fo::text::MEDIUM, 11)));
    int sort_w = 10 + 11 + 4 + sort_label_w;
    sort_r_ = {new_r_.x - gap - sort_w, row_y, sort_w, row_h};

    // Middle tabs viewport
    int tx = badge_r_.x + badge_r_.w + gap;
    int tw = std::max(0, sort_r_.x - gap - tx);
    tabs_r_ = {tx, row_y, tw, row_h};

    tab_rs_.clear();
    close_rs_.clear();
    int cur_x = 0;
    int max_tab = std::min(190, std::max(56, int(std::lround(tw * 0.6))));
    for (size_t i = 0; i < labels_.size(); ++i) {
        std::string num = std::to_string(i + 1) + ":";
        Fl_Font f = int(i) == active_ ? fo::text::BOLD : fo::text::REGULAR;
        int num_w = int(std::ceil(fo::text::width(num, f, 12)));
        int lbl_w = std::min(148, int(std::ceil(fo::text::width(labels_[i], f, 12))));
        bool show_close = labels_.size() > 1 && int(i) == hover_tab_;
        int cw = num_w + lbl_w + (show_close ? 18 : 0) + 12;
        int w_i = std::min(max_tab, std::max(44, cw));
        Rect r{tx - scroll_x_ + cur_x, row_y, w_i, row_h};
        tab_rs_.push_back(r);
        if (show_close)
            close_rs_.push_back({r.x + r.w - 6 - 14, row_y + (row_h - 14) / 2, 14, 14});
        else
            close_rs_.push_back({});
        cur_x += w_i + 2;
    }
    total_tabs_w_ = std::max(0, cur_x - 2);
    int max_scroll = std::max(0, total_tabs_w_ - tw);
    if (scroll_x_ > max_scroll) {
        const_cast<FolioTabBar *>(this)->scroll_x_ = max_scroll;
        int delta = scroll_x_ - max_scroll;
        (void)delta;
    }
}

void FolioTabBar::ensure_visible(int idx) {
    if (idx < 0 || idx >= int(tab_rs_.size()) || tabs_r_.w <= 0)
        return;
    const Rect &r = tab_rs_[size_t(idx)];
    if (r.x < tabs_r_.x)
        scroll_x_ = std::max(0, scroll_x_ - (tabs_r_.x - r.x) - 8);
    else if (r.x + r.w > tabs_r_.x + tabs_r_.w)
        scroll_x_ = std::min(std::max(0, total_tabs_w_ - tabs_r_.w),
                             scroll_x_ + (r.x + r.w - (tabs_r_.x + tabs_r_.w)) + 8);
    compute_layout();
}

bool FolioTabBar::is_free(int ex, int ey) const {
    if (ex < x() || ex >= x() + w() || ey < y() || ey >= y() + h())
        return false;
    compute_layout();
    if (badge_r_.contains(ex, ey) || sort_r_.contains(ex, ey) || new_r_.contains(ex, ey))
        return false;
    if (tabs_r_.contains(ex, ey)) {
        for (const auto &r : tab_rs_)
            if (r.contains(ex, ey))
                return false;
    }
    return true;
}

void FolioTabBar::draw() {
    compute_layout();
    const fo::Theme &t = fo::theme();
    fl_push_clip(x(), y(), w(), h());
    fo::paint::fill(x(), y(), w(), h(), t.background());

    // Left blue tmux session badge (square).
    fo::paint::fill(badge_r_.x, badge_r_.y, badge_r_.w, badge_r_.h, t.blue());
    fo::icon::draw("folder", badge_r_.x + 6, badge_r_.y + (badge_r_.h - 11) / 2, 11, t.background(), 1.9);
    std::string cnt = std::to_string(std::max<size_t>(1, labels_.size()));
    fo::text::draw(cnt, badge_r_.x + 6 + 11 + 4, badge_r_.y, badge_r_.w - 21, badge_r_.h, t.background(),
                   fo::text::BOLD, 12, FL_ALIGN_LEFT, fo::text::Elide::None);

    // Flat numbered tabs clipped to tabs_r_.
    if (tabs_r_.w > 0) {
        fl_push_clip(tabs_r_.x, tabs_r_.y, tabs_r_.w, tabs_r_.h);
        for (size_t i = 0; i < labels_.size(); ++i) {
            const Rect &r = tab_rs_[i];
            if (r.x + r.w <= tabs_r_.x || r.x >= tabs_r_.x + tabs_r_.w)
                continue;
            bool act = int(i) == active_;
            bool hov = int(i) == hover_tab_;
            if (hov)
                fo::paint::round_fill(r.x, r.y, r.w, r.h, 2, t.tint(t.blue(), 0.12));
            fo::Rgb fg = (act || hov) ? t.blue() : t.muted();
            Fl_Font f = act ? fo::text::BOLD : fo::text::REGULAR;
            std::string num = std::to_string(i + 1) + ":";
            int num_w = int(std::ceil(fo::text::width(num, f, 12)));
            fo::text::draw(num, r.x + 6, r.y, num_w + 2, r.h, fg, f, 12, FL_ALIGN_LEFT, fo::text::Elide::None);
            bool show_close = labels_.size() > 1 && hov;
            int lbl_w = std::max(0, r.w - 12 - num_w - (show_close ? 18 : 0));
            fo::text::draw(labels_[i], r.x + 6 + num_w, r.y, lbl_w, r.h, fg, f, 12, FL_ALIGN_LEFT,
                           fo::text::Elide::Middle);
            if (show_close) {
                const Rect &cr = close_rs_[i];
                if (hover_close_)
                    fo::paint::round_fill(cr.x, cr.y, cr.w, cr.h, 2, t.tint(t.blue(), 0.20));
                fo::icon::draw("close", cr.x + (cr.w - 9) / 2, cr.y + (cr.h - 9) / 2, 9,
                               hover_close_ ? t.blue() : t.muted(), 1.8);
            }
        }
        fl_pop_clip();
    }

    // Right active sort indicator.
    if (hover_sort_)
        fo::paint::round_fill(sort_r_.x, sort_r_.y, sort_r_.w, sort_r_.h, 2, t.tint(t.blue(), 0.14));
    SortVisual sv = sort_visual(sort_);
    fo::icon::draw(sv.icon, sort_r_.x + 5, sort_r_.y + (sort_r_.h - 11) / 2, 11,
                   hover_sort_ ? t.blue() : t.muted(), 1.7);
    fo::text::draw(fo::tr(sv.label), sort_r_.x + 5 + 11 + 4, sort_r_.y, sort_r_.w - 20, sort_r_.h,
                   hover_sort_ ? t.foreground() : t.blue(), fo::text::MEDIUM, 11, FL_ALIGN_LEFT,
                   fo::text::Elide::None);

    // Far right '+' new-tab button.
    if (hover_new_)
        fo::paint::round_fill(new_r_.x, new_r_.y, new_r_.w, new_r_.h, 2, t.tint(t.blue(), 0.14));
    fo::icon::draw("plus", new_r_.x + (new_r_.w - 12) / 2, new_r_.y + (new_r_.h - 12) / 2, 12,
                   hover_new_ ? t.blue() : t.muted(), 1.8);

    fl_pop_clip();
}

int FolioTabBar::handle(int event) {
    compute_layout();
    int ex = Fl::event_x(), ey = Fl::event_y();
    switch (event) {
    case FL_ENTER:
    case FL_MOVE: {
        int ht = -1;
        bool hc = false, hs = sort_r_.contains(ex, ey), hn = new_r_.contains(ex, ey);
        if (tabs_r_.contains(ex, ey)) {
            for (size_t i = 0; i < tab_rs_.size(); ++i)
                if (tab_rs_[i].contains(ex, ey)) {
                    ht = int(i);
                    break;
                }
        }
        if (ht != hover_tab_) {
            hover_tab_ = ht;
            compute_layout();
        }
        if (ht >= 0 && ht < int(close_rs_.size()))
            hc = close_rs_[size_t(ht)].contains(ex, ey);
        bool hand = ht >= 0 || hs || hn;
        if (window())
            window()->cursor(hand ? FL_CURSOR_HAND : FL_CURSOR_DEFAULT);
        if (hc != hover_close_ || hs != hover_sort_ || hn != hover_new_) {
            hover_close_ = hc;
            hover_sort_ = hs;
            hover_new_ = hn;
            redraw();
        } else {
            redraw();
        }
        return 1;
    }
    case FL_LEAVE:
        if (hover_tab_ != -1 || hover_close_ || hover_sort_ || hover_new_) {
            hover_tab_ = -1;
            hover_close_ = hover_sort_ = hover_new_ = false;
            if (window())
                window()->cursor(FL_CURSOR_DEFAULT);
            redraw();
        }
        return 1;
    case FL_MOUSEWHEEL:
        if (tabs_r_.contains(ex, ey) && total_tabs_w_ > tabs_r_.w) {
            int max_scroll = std::max(0, total_tabs_w_ - tabs_r_.w);
            scroll_x_ = std::clamp(scroll_x_ + (Fl::event_dy() + Fl::event_dx()) * 32, 0, max_scroll);
            redraw();
            return 1;
        }
        return 0;
    case FL_PUSH: {
        int btn = Fl::event_button();
        if (new_r_.contains(ex, ey) && btn == FL_LEFT_MOUSE) {
            if (new_)
                new_();
            return 1;
        }
        if (sort_r_.contains(ex, ey)) {
            if (btn == FL_LEFT_MOUSE && sort_cycle_)
                sort_cycle_(1);
            else if (btn == FL_RIGHT_MOUSE && sort_cycle_)
                sort_cycle_(-1);
            return 1;
        }
        if (tabs_r_.contains(ex, ey)) {
            for (size_t i = 0; i < tab_rs_.size(); ++i) {
                if (!tab_rs_[i].contains(ex, ey))
                    continue;
                if (btn == FL_RIGHT_MOUSE) {
                    if (context_)
                        context_(int(i), ex, ey);
                    return 1;
                }
                if (btn == FL_MIDDLE_MOUSE) {
                    if (labels_.size() > 1 && close_)
                        close_(int(i));
                    return 1;
                }
                if (btn == FL_LEFT_MOUSE) {
                    if (labels_.size() > 1 && close_rs_[i].contains(ex, ey)) {
                        if (close_)
                            close_(int(i));
                    } else if (select_) {
                        select_(int(i));
                    }
                    return 1;
                }
            }
        }
        return 0;
    }
    }
    return 0;
}

// ===========================================================================
// FolioPathBar

FolioPathBar::FolioPathBar(int x, int y, int w, int h) : Fl_Widget(x, y, w, h) {
    box(FL_NO_BOX);
    clear_visible_focus();
}

void FolioPathBar::at_bottom(bool on) {
    if (at_bottom_ != on) {
        at_bottom_ = on;
        redraw();
    }
}

void FolioPathBar::segments(std::vector<std::pair<std::string, std::string>> crumbs) {
    crumbs_ = std::move(crumbs);
    hover_crumb_ = -1;
    redraw();
}

void FolioPathBar::view(Pane::View v) {
    if (view_ != v) {
        view_ = v;
        redraw();
    }
}

void FolioPathBar::sort(SortMode m) {
    if (sort_ != m) {
        sort_ = m;
        redraw();
    }
}

void FolioPathBar::editing(bool on) {
    if (editing_ != on) {
        editing_ = on;
        redraw();
    }
}

void FolioPathBar::visual_mode(bool on) {
    if (visual_ != on) {
        visual_ = on;
        redraw();
    }
}

void FolioPathBar::pending_key(const std::string &k) {
    if (pending_ != k) {
        pending_ = k;
        redraw();
    }
}

void FolioPathBar::filter_state(bool active, const std::string &label) {
    if (filter_active_ != active || filter_label_ != label) {
        filter_active_ = active;
        filter_label_ = label;
        redraw();
    }
}

void FolioPathBar::shows_new_tab(bool on) {
    if (shows_new_tab_ != on) {
        shows_new_tab_ = on;
        redraw();
    }
}

void FolioPathBar::shows_close_split(bool on) {
    if (shows_close_split_ != on) {
        shows_close_split_ = on;
        redraw();
    }
}

void FolioPathBar::notice(const std::string &text) {
    if (notice_ != text) {
        notice_ = text;
        redraw();
    }
}

void FolioPathBar::resize(int X, int Y, int W, int H) {
    Fl_Widget::resize(X, Y, W, H);
    compute_layout();
}

void FolioPathBar::compute_layout() const {
    for (auto &r : btn_r_)
        r = {};
    visual_r_ = {};
    chord_r_ = {};

    const int left_pad = w() < 400 ? 8 : 12;
    const int right_pad = w() < 400 ? 6 : 8;
    const int btn = 22;
    const int by = y() + (h() - btn) / 2;
    const int gap = 2;
    int rx = x() + w() - right_pad;

    auto place_right = [&](Button b, int bw) {
        rx -= bw;
        btn_r_[int(b)] = {rx, by, bw, btn};
        rx -= gap;
    };

    if (shows_close_split_)
        place_right(Button::CloseSplit, btn);
    place_right(Button::Menu, btn);

    SortVisual sv = sort_visual(sort_);
    bool show_sort_label = w() >= 320;
    int sort_w = btn;
    if (show_sort_label) {
        int lw = int(std::ceil(fo::text::width(fo::tr(sv.label), fo::text::MEDIUM, 11)));
        sort_w = 10 + 13 + 4 + lw;
    }
    place_right(Button::Sort, sort_w);
    place_right(Button::View, btn);
    if (shows_new_tab_)
        place_right(Button::NewTab, btn);
    place_right(Button::Help, btn);

    if (filter_active_ && !editing_) {
        std::string txt = filter_label_.empty() ? std::string("×") : filter_label_;
        if (txt.size() > 18)
            txt = txt.substr(0, 17) + "…";
        int tw = int(std::ceil(fo::text::width(txt, fo::text::REGULAR, 11)));
        place_right(Button::ClearFilter, std::min(120, tw + 22));
    }

    if (!pending_.empty()) {
        int pw = std::max(18, int(std::ceil(fo::text::width(pending_, fo::text::SEMIBOLD, 11))) + 8);
        rx -= pw;
        chord_r_ = {rx, y() + (h() - 17) / 2, pw, 17};
        rx -= 4;
    }
    if (visual_) {
        int vw = int(std::ceil(fo::text::width("VISUAL", fo::text::SEMIBOLD, 10))) + 12;
        rx -= vw;
        visual_r_ = {rx, y() + (h() - 17) / 2, vw, 17};
        rx -= 4;
    }

    int cx = x() + left_pad;
    int cw = std::max(0, rx - 4 - cx);
    crumbs_r_ = {cx, y() + 1, cw, h() - 2};

    // Breadcrumb segments, scrolled right so the end (current folder) stays visible.
    crumb_g_.clear();
    int sep_w = int(std::ceil(fo::text::width("/", fo::text::REGULAR, 12)));
    int cur_x = 0;
    for (size_t i = 0; i < crumbs_.size(); ++i) {
        bool last = i + 1 == crumbs_.size();
        bool has_sep = i > 0 && !(i == 1 && crumbs_[0].first == "/");
        CrumbGeom g;
        if (has_sep) {
            cur_x += 5;
            g.sep_x = cur_x;
            cur_x += sep_w + 5;
        } else if (i > 0) {
            cur_x += 4;
        }
        Fl_Font f = last ? fo::text::SEMIBOLD : fo::text::REGULAR;
        int tw = int(std::ceil(fo::text::width(crumbs_[i].first, f, 12)));
        g.r = {cur_x, crumbs_r_.y, tw, crumbs_r_.h};
        cur_x += tw;
        crumb_g_.push_back(g);
    }
    int off = std::max(0, cur_x - cw);
    for (auto &g : crumb_g_) {
        g.r.x += cx - off;
        if (g.sep_x >= 0)
            g.sep_x += cx - off;
    }
}

void FolioPathBar::field_rect(int &fx, int &fy, int &fw, int &fh) const {
    compute_layout();
    fx = crumbs_r_.x;
    fh = std::min(22, std::max(18, h() - 6));
    fy = y() + (h() - fh) / 2;
    fw = std::max(40, crumbs_r_.w);
}

bool FolioPathBar::button_rect(Button b, int &bx, int &by, int &bw, int &bh) const {
    compute_layout();
    const Rect &r = btn_r_[int(b)];
    if (r.empty())
        return false;
    bx = r.x;
    by = r.y;
    bw = r.w;
    bh = r.h;
    return true;
}

bool FolioPathBar::is_free(int ex, int ey) const {
    if (ex < x() || ex >= x() + w() || ey < y() || ey >= y() + h())
        return false;
    compute_layout();
    for (const auto &r : btn_r_)
        if (r.contains(ex, ey))
            return false;
    if (crumbs_r_.contains(ex, ey))
        return false;
    return true;
}

void FolioPathBar::draw() {
    compute_layout();
    const fo::Theme &t = fo::theme();
    const int r_small = std::min(4, t.radius());
    const int r_pill = std::min(3, t.radius());

    fl_push_clip(x(), y(), w(), h());
    fo::paint::fill(x(), y(), w(), h(), t.background());
    fo::paint::hline(x(), at_bottom_ ? y() : y() + h() - 1, w(), t.hairline());

    // Breadcrumbs or notice (when not editing inline).
    if (!editing_ && crumbs_r_.w > 0) {
        fl_push_clip(crumbs_r_.x, crumbs_r_.y, crumbs_r_.w, crumbs_r_.h);
        if (!notice_.empty()) {
            fo::text::draw(notice_, crumbs_r_.x, crumbs_r_.y, crumbs_r_.w, crumbs_r_.h, t.dim(), fo::text::REGULAR, 11);
        } else {
            fo::Rgb sep_c = t.tint(t.foreground(), 0.35);
            for (size_t i = 0; i < crumbs_.size(); ++i) {
                const CrumbGeom &g = crumb_g_[i];
                if (g.sep_x >= 0 && g.sep_x + 10 >= crumbs_r_.x && g.sep_x < crumbs_r_.x + crumbs_r_.w)
                    fo::text::draw("/", g.sep_x, crumbs_r_.y, 10, crumbs_r_.h, sep_c, fo::text::REGULAR, 12,
                                   FL_ALIGN_LEFT, fo::text::Elide::None);
                if (g.r.x + g.r.w <= crumbs_r_.x || g.r.x >= crumbs_r_.x + crumbs_r_.w)
                    continue;
                bool last = i + 1 == crumbs_.size();
                bool hov = int(i) == hover_crumb_;
                fo::Rgb fg = last ? t.bright_foreground() : hov ? t.foreground() : t.dim();
                Fl_Font f = last ? fo::text::SEMIBOLD : fo::text::REGULAR;
                fo::text::draw(crumbs_[i].first, g.r.x, g.r.y, g.r.w + 2, g.r.h, fg, f, 12, FL_ALIGN_LEFT,
                               fo::text::Elide::None);
            }
        }
        fl_pop_clip();
    }

    // VISUAL mode pill.
    if (!visual_r_.empty()) {
        fo::paint::round_fill(visual_r_.x, visual_r_.y, visual_r_.w, visual_r_.h, r_pill, t.tint(t.accent(), 0.16));
        fo::paint::round_frame(visual_r_.x, visual_r_.y, visual_r_.w, visual_r_.h, r_pill, 1, t.tint(t.accent(), 0.45));
        fo::text::draw("VISUAL", visual_r_.x, visual_r_.y, visual_r_.w, visual_r_.h, t.accent(), fo::text::SEMIBOLD, 10,
                       FL_ALIGN_CENTER, fo::text::Elide::None);
    }

    // Chord pill (d, y, g).
    if (!chord_r_.empty()) {
        fo::paint::round_fill(chord_r_.x, chord_r_.y, chord_r_.w, chord_r_.h, r_pill, t.tint(t.foreground(), 0.08));
        fo::paint::round_frame(chord_r_.x, chord_r_.y, chord_r_.w, chord_r_.h, r_pill, 1,
                               t.tint(t.foreground(), 0.22));
        fo::text::draw(pending_, chord_r_.x, chord_r_.y, chord_r_.w, chord_r_.h, t.accent(), fo::text::SEMIBOLD, 11,
                       FL_ALIGN_CENTER, fo::text::Elide::None);
    }

    auto draw_icon_btn = [&](Button b, const char *icon, int sz) {
        const Rect &r = btn_r_[int(b)];
        if (r.empty())
            return;
        bool hov = hover_btn_ == int(b);
        if (hov)
            fo::paint::round_fill(r.x, r.y, r.w, r.h, r_small, t.tint(t.foreground(), 0.08));
        fo::icon::draw(icon, r.x + (r.w - sz) / 2, r.y + (r.h - sz) / 2, sz, hov ? t.foreground() : t.dim());
    };

    // Active filter/search clear pill.
    if (!btn_r_[int(Button::ClearFilter)].empty()) {
        const Rect &r = btn_r_[int(Button::ClearFilter)];
        bool hov = hover_btn_ == int(Button::ClearFilter);
        fo::paint::round_fill(r.x, r.y, r.w, r.h, r_pill,
                              hov ? t.tint(t.accent(), 0.22) : t.tint(t.accent(), 0.12));
        fo::text::draw(filter_label_, r.x + 6, r.y, std::max(0, r.w - 22), r.h, t.accent(), fo::text::REGULAR, 11);
        fo::icon::draw("close", r.x + r.w - 14, r.y + (r.h - 9) / 2, 9, t.accent(), 1.8);
    }

    // Quiet '?' circular help button.
    if (!btn_r_[int(Button::Help)].empty()) {
        const Rect &r = btn_r_[int(Button::Help)];
        bool hov = hover_btn_ == int(Button::Help);
        int d = 16;
        int cx = r.x + (r.w - d) / 2, cy = r.y + (r.h - d) / 2;
        fo::Rgb edge = hov ? t.foreground() : t.tint(t.dim(), 0.55);
        fo::Rgb fg = hov ? t.foreground() : t.tint(t.dim(), 0.75);
        fo::paint::round_frame(cx, cy, d, d, d / 2, 1, edge);
        fo::text::draw("?", cx, cy, d, d, fg, fo::text::REGULAR, 10, FL_ALIGN_CENTER, fo::text::Elide::None);
    }

    draw_icon_btn(Button::NewTab, "plus", 13);
    draw_icon_btn(Button::View, view_icon_name(view_), 13);

    // Sort button (icon + label when wide, icon-only when narrow).
    if (!btn_r_[int(Button::Sort)].empty()) {
        const Rect &r = btn_r_[int(Button::Sort)];
        bool hov = hover_btn_ == int(Button::Sort);
        if (hov)
            fo::paint::round_fill(r.x, r.y, r.w, r.h, r_small, t.tint(t.foreground(), 0.08));
        SortVisual sv = sort_visual(sort_);
        if (w() >= 320) {
            fo::icon::draw(sv.icon, r.x + 5, r.y + (r.h - 13) / 2, 13, hov ? t.foreground() : t.dim());
            fo::text::draw(fo::tr(sv.label), r.x + 5 + 13 + 4, r.y, r.w - 22, r.h,
                           hov ? t.foreground() : t.dim(), fo::text::MEDIUM, 11, FL_ALIGN_LEFT,
                           fo::text::Elide::None);
        } else {
            fo::icon::draw(sv.icon, r.x + (r.w - 13) / 2, r.y + (r.h - 13) / 2, 13, hov ? t.foreground() : t.dim());
        }
    }

    draw_icon_btn(Button::Menu, "more", 13);
    draw_icon_btn(Button::CloseSplit, "close", 12);

    fl_pop_clip();
}

int FolioPathBar::handle(int event) {
    compute_layout();
    int ex = Fl::event_x(), ey = Fl::event_y();
    switch (event) {
    case FL_ENTER:
    case FL_MOVE: {
        int hb = -1, hc = -1;
        for (int i = 0; i < 7; ++i)
            if (btn_r_[i].contains(ex, ey)) {
                hb = i;
                break;
            }
        if (hb < 0 && !editing_ && crumbs_r_.contains(ex, ey)) {
            for (size_t i = 0; i < crumb_g_.size(); ++i)
                if (crumb_g_[i].r.contains(ex, ey)) {
                    hc = int(i);
                    break;
                }
        }
        if (window()) {
            if (hb >= 0)
                window()->cursor(FL_CURSOR_HAND);
            else if (hc >= 0 && hc + 1 < int(crumbs_.size()))
                window()->cursor(FL_CURSOR_HAND);
            else if (!editing_ && crumbs_r_.contains(ex, ey))
                window()->cursor(FL_CURSOR_INSERT);
            else
                window()->cursor(FL_CURSOR_DEFAULT);
        }
        if (hb != hover_btn_ || hc != hover_crumb_) {
            hover_btn_ = hb;
            hover_crumb_ = hc;
            redraw();
        }
        return 1;
    }
    case FL_LEAVE:
        if (hover_btn_ != -1 || hover_crumb_ != -1) {
            hover_btn_ = -1;
            hover_crumb_ = -1;
            if (window())
                window()->cursor(FL_CURSOR_DEFAULT);
            redraw();
        }
        return 1;
    case FL_PUSH: {
        int btn = Fl::event_button();
        for (int i = 0; i < 7; ++i) {
            if (!btn_r_[i].contains(ex, ey))
                continue;
            Button b = Button(i);
            if (b == Button::Help && btn == FL_LEFT_MOUSE && help_)
                help_();
            else if (b == Button::NewTab && btn == FL_LEFT_MOUSE && new_tab_)
                new_tab_();
            else if (b == Button::ClearFilter && btn == FL_LEFT_MOUSE && clear_filter_)
                clear_filter_();
            else if (b == Button::View) {
                if (btn == FL_LEFT_MOUSE && view_cycle_)
                    view_cycle_();
                else if (btn == FL_RIGHT_MOUSE && view_menu_)
                    view_menu_();
            } else if (b == Button::Sort) {
                if (btn == FL_LEFT_MOUSE && sort_menu_)
                    sort_menu_();
                else if (btn == FL_RIGHT_MOUSE && sort_cycle_)
                    sort_cycle_(1);
            } else if (b == Button::Menu && btn == FL_LEFT_MOUSE && menu_)
                menu_();
            else if (b == Button::CloseSplit && btn == FL_LEFT_MOUSE && close_split_)
                close_split_();
            return 1;
        }
        if (!editing_ && btn == FL_LEFT_MOUSE && crumbs_r_.contains(ex, ey)) {
            for (size_t i = 0; i < crumb_g_.size(); ++i) {
                if (!crumb_g_[i].r.contains(ex, ey))
                    continue;
                if (i + 1 < crumbs_.size()) {
                    if (navigate_)
                        navigate_(crumbs_[i].second);
                } else if (edit_path_) {
                    edit_path_();
                }
                return 1;
            }
            if (edit_path_)
                edit_path_();
            return 1;
        }
        return 0;
    }
    }
    return 0;
}

} // namespace flo::ui
