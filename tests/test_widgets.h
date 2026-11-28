#pragma once

#include "simulant/simulant.h"
#include "simulant/test.h"


namespace {

using namespace smlt;

class WidgetTest : public smlt::test::SimulantTestCase {
public:
    void set_up() {
        SimulantTestCase::set_up();
        stage_ = scene->create_child<smlt::Stage>();
    }

    void tear_down() {
        stage_->destroy();
        SimulantTestCase::tear_down();
    }

    void test_set_text_with_newline() {
        auto label = scene->create_child<ui::Label>("This is\na\nnew\nline");
        auto label2 = scene->create_child<ui::Label>("This is");

        assert_equal(label->content_width(), label2->content_width());
        assert_true(label->height() > label2->height());
    }

    void test_materials_freed() {
        scene->create_child<ui::Label>("Seed the materials");

        auto mc = scene->assets->material_count();

        auto label = scene->create_child<ui::Label>("This is\na\nnew\nline");
        label->set_background_image(scene->assets->create_texture(16, 16));
        label->set_foreground_image(scene->assets->create_texture(16, 16));
        assert_equal(scene->assets->material_count(), mc + 2);  /* background, foreground */

        label->destroy();
        application->run_frame();

        assert_equal(scene->assets->material_count(), mc); /* Destroyed */
    }

    void test_multi_touch_event() {
        auto camera = scene->create_child<Camera2D>();
        camera->set_orthographic_projection(0, window->width(), 0, window->height());

        auto viewport = Viewport();

        auto ui = scene->create_child<ui::UIManager>();

        // Create two buttons, make sure we can press both with different fingers
        auto button1 = ui->create_child<ui::Button>("Button1");
        button1->set_anchor_point(0.5f, 0.5f);
        button1->transform->set_position(smlt::Vec3(window->width() / 2, (window->height() / 2) + 100, 0));

        auto button2 = ui->create_child<ui::Button>("Button2");
        button2->set_anchor_point(0.5f, 0.5f);
        button2->transform->set_position(smlt::Vec3(window->width() / 2, (window->height() / 2) - 100, 0));

        float button1_normalized = button1->transform->position().y / float(window->height());
        assert_true(button1_normalized <= 1.0f);
        assert_true(button1_normalized >= 0.0f);

        window->on_finger_down(0, 0.5f, button1_normalized, 1.0f);
        ui->process_event_queue(camera, &viewport);
        ui->clear_event_queue();

        assert_true(button1->is_pressed());
        assert_true(button1->is_pressed_by_finger(0));

        float button2_normalized = button2->transform->position().y / float(window->height());
        assert_true(button2_normalized <= 1.0f);
        assert_true(button2_normalized >= 0.0f);

        window->on_finger_down(1, 0.5f, button2_normalized, 1.0f);
        ui->process_event_queue(camera, &viewport);
        ui->clear_event_queue();

        assert_true(button1->is_pressed());
        assert_true(button1->is_pressed_by_finger(0));
        assert_false(button1->is_pressed_by_finger(1));

        assert_true(button2->is_pressed());
        assert_true(button2->is_pressed_by_finger(1));
        assert_false(button2->is_pressed_by_finger(0));
    }

    void test_click_event() {
        auto camera = scene->create_child<Camera2D>();
        camera->set_orthographic_projection(0, window->width(), 0, window->height());

        auto viewport = Viewport();

        auto ui = scene->create_child<ui::UIManager>();

        auto button = ui->create_child<ui::Button>("Button");
        button->set_anchor_point(0.5f, 0.5f);
        button->transform->set_position(smlt::Vec3(window->width() / 2, window->height() / 2, 0));

        int clicked = 0;

        button->signal_clicked().connect([&]() {
            clicked++;
        });

        window->on_mouse_down(MouseID(0), 0, window->width() / 2,
                              window->height() / 2, false);
        window->on_mouse_up(MouseID(0), 0, window->width() / 2,
                            window->height() / 2, false);
        ui->process_event_queue(camera, &viewport);
        ui->clear_event_queue();

        assert_equal(clicked, 1);

        clicked = 0;

        window->on_finger_down(0, 0.5f, 0.5f, 1.0f);
        window->on_finger_up(0, 0.5f, 0.5f);
        ui->process_event_queue(camera, &viewport);
        ui->clear_event_queue();

        assert_equal(clicked, 1);
    }

    void test_foreground_and_background_images_differ() {
        auto button = scene->create_child<ui::Button>("Button", ui::Px(100), ui::Px(20));

        auto t1 = scene->assets->create_texture(8, 8, smlt::TEXTURE_FORMAT_RGBA_4UB_8888);
        auto t2 = scene->assets->create_texture(8, 8, smlt::TEXTURE_FORMAT_RGBA_4UB_8888);

        button->set_foreground_image(t1);
        button->set_background_image(t2);

        assert_equal(button->foreground_material()->base_color_map(), t1);
        assert_equal(button->background_material()->base_color_map(), t2);
    }

    void test_render_priority() {
        auto button = scene->create_child<ui::Button>("Button", ui::Px(100), ui::Px(20));
        assert_equal(button->render_priority(), RENDER_PRIORITY_MAIN);
        button->set_render_priority(RENDER_PRIORITY_NEAR);
        assert_equal(button->render_priority(), RENDER_PRIORITY_NEAR);
        auto child = dynamic_cast<Actor*>(button->first_child());
        assert_is_not_null(child);
        assert_equal(child->render_priority(), RENDER_PRIORITY_NEAR);
    }

    void test_anchor_point() {
        /*
         * The anchor point should allow choosing where the
         * position of widgets is set from, it should start
         * at the bottom left initially
         */

        auto button = scene->create_child<ui::Button>("Test", ui::Px(100), ui::Px(20));
        button->set_padding(0);
        button->set_border_width(0);

        assert_equal(button->aabb().min().x, 0); // By default, the bounds should start at zero
        assert_equal(button->aabb().min().y, 0);
        button->set_anchor_point(1.0, 0.0); // Bottom-right

        assert_equal(button->aabb().min().x, 0); // No change
        assert_equal(button->aabb().min().y, 0);
        button->transform->set_translation_2d(Vec2(0, 0));
        assert_equal(button->aabb().min().x, -button->aabb().width()); // Should've changed now
        assert_equal(button->aabb().min().y, 0);
    }

    void test_button_creation() {
        auto button = scene->create_child<ui::Button>("Test", ui::Px(100), ui::Px(20));

        assert_equal(_u("Test"), button->text());
        assert_equal(ui::Px(100), button->requested_width());
        assert_equal(ui::Px(20), button->requested_height());
    }

    void test_focus_chain() {
        auto widget1 = scene->create_child<ui::Label>("label1");
        auto widget2 = scene->create_child<ui::Label>("label2");

        assert_is_null((ui::Widget*) widget1->focused_in_chain());

        widget1->set_focus_next(widget2);
        widget1->focus();

        assert_equal(widget1, widget1->focused_in_chain());
        widget1->focus_next_in_chain();

        assert_equal(widget2, widget2->focused_in_chain());

        widget2->blur();

        assert_is_null((ui::Widget*) widget1->focused_in_chain());
    }

private:
    StagePtr stage_;
};

class TextEntryTests : public smlt::test::SimulantTestCase {
public:
    void set_up() {
        SimulantTestCase::set_up();

        stage_ = scene->create_child<smlt::Stage>();
    }

    void tear_down() {
        stage_->destroy();
        SimulantTestCase::tear_down();
    }

    void test_set_text() {
        auto entry = scene->create_child<ui::TextEntry>("Hello");
        assert_equal(entry->text(), "Hello");
    }

private:
    StagePtr stage_;
};

class ProgressBarTests : public smlt::test::SimulantTestCase {
public:
    void set_up() {
        SimulantTestCase::set_up();

        stage_ = scene->create_child<smlt::Stage>();
    }

    void tear_down() {
        stage_->destroy();
        SimulantTestCase::tear_down();
    }

    void test_set_value() {
        auto progress_bar =
            scene->create_child<ui::ProgressBar>(0.0f, 100.0f, 50.0f);

        assert_equal(progress_bar->value(), 50.0f);
        assert_equal(progress_bar->min(), 0.0f);
        assert_equal(progress_bar->max(), 100.0f);

        progress_bar->set_value(75);

        assert_equal(progress_bar->value(), 75);

        progress_bar->set_fraction(0.25);

        assert_equal(progress_bar->value(), 25);
    }

private:
    StagePtr stage_;
};

class ImageTests : public smlt::test::SimulantTestCase {
public:
    void set_up() {
        SimulantTestCase::set_up();
        stage_ = scene->create_child<smlt::Stage>();
    }

    void tear_down() {
        stage_->destroy();
        SimulantTestCase::tear_down();
    }

    void test_image_creation() {
        auto texture = scene->assets->load_texture("assets/textures/simulant-icon.png");
        assert_true(texture);

        auto image = scene->create_child<ui::Image>(texture);
        assert_true(image);

        assert_equal(image->width(), texture->width());
        assert_equal(image->height(), texture->height());
        assert_true(image->has_background_image());
        assert_false(image->has_foreground_image());
        assert_equal(image->resize_mode(), smlt::ui::RESIZE_MODE_FIXED);
    }

    void test_set_source_rect() {
        auto texture = scene->assets->load_texture("assets/textures/simulant-icon.png");
        assert_true(texture);

        auto image = scene->create_child<ui::Image>(texture);
        assert_true(image);

        image->set_source_rect(smlt::ui::UICoord(ui::Px(), ui::Px()), smlt::ui::UICoord(ui::Px(128), ui::Px(128)));

        assert_equal(image->width(), 128);
        assert_equal(image->height(), 128);
    }

private:
    StagePtr stage_;

};

class FrameTests : public smlt::test::SimulantTestCase {
public:
    void set_up() {
        SimulantTestCase::set_up();

        stage_ = scene->create_child<smlt::Stage>();
    }

    void tear_down() {
        stage_->destroy();
        SimulantTestCase::tear_down();
    }

    void test_add_child() {
        _setup_frame();
    }

    void test_background_image_nine_slice() {
        auto texture = scene->assets->create_texture(32, 32);
        auto frame = scene->create_child<ui::Frame>();
        frame->resize(smlt::ui::Px(100), smlt::ui::Px(100));
        frame->set_background_image(texture);
        frame->set_background_image_border(smlt::ui::Px(8));

        auto sm = frame->mesh()->find_submesh("background");
        assert_equal(sm->vertex_range_count(), 9u);

        auto border = frame->background_image_border();
        assert_equal(border.left, smlt::ui::Px(8));
        assert_equal(border.right, smlt::ui::Px(8));
        assert_equal(border.bottom, smlt::ui::Px(8));
        assert_equal(border.top, smlt::ui::Px(8));

        frame->set_background_image_border(smlt::ui::Px(0));
        assert_equal(sm->vertex_range_count(), 1u);
    }

    void test_remove_child() {
        smlt::ui::Frame* frame = _setup_frame();

        auto first_child = frame->packed_children().front();
        assert_equal(frame->packed_children().size(), 2u);
        frame->unpack_child(first_child);
        assert_equal(frame->packed_children().size(), 1u);

        auto p = frame->padding();
        auto b = frame->border_width();

        first_child = frame->packed_children().front();
        assert_equal(
            frame->outer_height(),
            first_child->outer_height() + p.top + p.bottom + (b * 2)
        );
    }

    void test_frame_set_layout_direction() {
        smlt::ui::Frame* frame = _setup_frame();
        frame->set_layout_direction(smlt::ui::LAYOUT_DIRECTION_LEFT_TO_RIGHT);

        auto p = frame->padding();
        auto b = frame->border_width();

        smlt::ui::Px expected_width = p.left + p.right + (b * 2);
        for(auto& child: frame->packed_children()) {
            expected_width += child->outer_width();
        }

        expected_width += (frame->space_between() * int(frame->packed_children().size() - 1));

        assert_equal(frame->outer_width(), expected_width);
    }

    void test_relayout_when_packed_child_resizes() {
        // Reproduces sinksub's setup_leaderboard_ui() pattern: labels are
        // packed with placeholder text, then given real (taller) text later.
        smlt::ui::Frame* frame = scene->create_child<ui::Frame>("");
        frame->set_space_between(smlt::ui::Px(10));
        frame->set_anchor_point(0.5f, 0.5f);

        auto headline = scene->create_child<ui::Label>("");
        headline->resize(smlt::ui::Px(100), smlt::ui::Px(-1));
        frame->pack_child(headline);

        auto prompt = scene->create_child<ui::Label>("");
        prompt->resize(smlt::ui::Px(100), smlt::ui::Px(-1));
        frame->pack_child(prompt);

        auto prompt_top_before =
            prompt->transform->translation_2d().y + prompt->outer_height().value / 2;

        // Headline grows from empty (near zero height) to two lines.
        headline->set_text("line one\nline two");

        auto headline_bottom_after =
            headline->transform->translation_2d().y - headline->outer_height().value / 2;
        auto prompt_top_after =
            prompt->transform->translation_2d().y + prompt->outer_height().value / 2;

        // The frame should have re-flowed: prompt must have moved down to
        // stay below the now-taller headline, and there should be no
        // overlap between them.
        assert_true(prompt_top_after < prompt_top_before);
        assert_true(headline_bottom_after >= prompt_top_after);
    }

    void test_nested_frame_resize_propagates_to_ancestor() {
        // Reproduces sinksub packing an empty horizontal Frame into a
        // vertical Frame, then adding children to the inner Frame afterward.
        smlt::ui::Frame* outer = scene->create_child<ui::Frame>("");
        outer->set_space_between(smlt::ui::Px(10));
        outer->set_anchor_point(0.5f, 0.5f);

        auto prompt = scene->create_child<ui::Label>(" ");
        prompt->resize(smlt::ui::Px(100), smlt::ui::Px(20));
        outer->pack_child(prompt);

        smlt::ui::Frame* inner = scene->create_child<ui::Frame>("");
        inner->set_border_width(smlt::ui::Px(0));
        inner->set_layout_direction(smlt::ui::LAYOUT_DIRECTION_LEFT_TO_RIGHT);
        outer->pack_child(inner);

        auto hint = scene->create_child<ui::Label>(" ");
        hint->resize(smlt::ui::Px(100), smlt::ui::Px(20));
        outer->pack_child(hint);

        auto hint_top_before =
            hint->transform->translation_2d().y + hint->outer_height().value / 2;

        // Growing the (already-packed) inner frame should push hint down.
        auto slot = scene->create_child<ui::Label>(" ");
        slot->resize(smlt::ui::Px(26), smlt::ui::Px(60));
        inner->pack_child(slot);

        auto hint_top_after =
            hint->transform->translation_2d().y + hint->outer_height().value / 2;

        assert_true(hint_top_after < hint_top_before);
    }

    void test_title_text_stays_within_frame_bounds() {
        // The title text is repositioned into the titlebar by hand in
        // Frame::finalize_build() (it isn't a packed child, so isn't laid
        // out by the normal child loop). Verify it actually ends up inside
        // the frame's own box instead of poking out past the top border.
        smlt::ui::Frame* dialog = scene->create_child<ui::Frame>("");
        dialog->set_text("Log Yer Name, Pirate!");
        dialog->set_border_width(smlt::ui::Px(3));
        dialog->set_font("Orbitron", smlt::ui::Px(22));
        dialog->set_padding(smlt::ui::Px(16));
        dialog->set_space_between(smlt::ui::Px(10));
        dialog->set_anchor_point(0.5f, 0.5f);

        auto headline = scene->create_child<ui::Label>("");
        headline->resize(smlt::ui::Px(360), smlt::ui::Px(-1));
        dialog->pack_child(headline);

        auto prompt = scene->create_child<ui::Label>("Spin the reels:");
        prompt->resize(smlt::ui::Px(360), smlt::ui::Px(-1));
        dialog->pack_child(prompt);

        auto hint = scene->create_child<ui::Label>("Left/Right: slot");
        hint->resize(smlt::ui::Px(360), smlt::ui::Px(-1));
        dialog->pack_child(hint);

        // Headline growing to two lines after everything is packed is what
        // triggers the dialog to grow and re-run the titlebar positioning.
        headline->set_text("Ye conquered the seven seas!\nYe made rank 1st!");

        float min_y = 1e9f, max_y = -1e9f;
        auto vdata = dialog->mesh()->vertex_data.get();
        for(const char* name: {"text-0", "text-1", "text-2", "text-3"}) {
            auto sm = dialog->mesh()->find_submesh(name);
            if(!sm) {
                continue;
            }
            for(std::size_t i = 0; i < sm->vertex_range_count(); ++i) {
                auto& range = sm->vertex_ranges()[i];
                for(auto idx = range.start; idx < range.start + range.count;
                    ++idx) {
                    auto pos = *vdata->position_at<smlt::Vec3>(idx);
                    min_y = std::min(min_y, pos.y);
                    max_y = std::max(max_y, pos.y);
                }
            }
        }

        auto box_top = (dialog->outer_height().value / 2.0f);
        auto box_bottom = -box_top;
        assert_true(max_y <= box_top);
        assert_true(min_y >= box_bottom);
    }

    void test_title_wider_than_children_grows_frame() {
        // A title that's wider than every packed child must still fit -
        // the frame needs to be at least as wide as its own title text.
        smlt::ui::Frame* frame = scene->create_child<ui::Frame>("");
        frame->set_font("Orbitron", smlt::ui::Px(22));
        frame->set_text("A really quite long title that dwarfs the child");

        auto child = scene->create_child<ui::Label>(" ");
        child->resize(smlt::ui::Px(10), smlt::ui::Px(10));
        frame->pack_child(child);

        auto title_width = frame->content_width(); // includes title now
        assert_true(title_width > smlt::ui::Px(10));
    }

    void test_full_name_dialog_repro() {
        // Faithful reproduction of sinksub's name-entry dialog: a titled
        // vertical Frame containing a headline, a prompt, a nested
        // horizontal "reel" Frame of fixed-size slots, and a hint - with
        // the headline resized to real (taller, multi-line) text only
        // after everything has already been packed.
        smlt::ui::Frame* dialog = scene->create_child<ui::Frame>("");
        dialog->set_text("Log Yer Name, Pirate!");
        dialog->set_border_width(smlt::ui::Px(3));
        dialog->set_font("Orbitron", smlt::ui::Px(22));
        dialog->set_padding(smlt::ui::Px(16));
        dialog->set_space_between(smlt::ui::Px(10));
        dialog->set_anchor_point(0.5f, 0.5f);

        auto headline = scene->create_child<ui::Label>("");
        headline->resize(smlt::ui::Px(360), smlt::ui::Px(-1));
        dialog->pack_child(headline);

        auto prompt = scene->create_child<ui::Label>("Spin the reels:");
        prompt->resize(smlt::ui::Px(360), smlt::ui::Px(-1));
        dialog->pack_child(prompt);

        smlt::ui::Frame* reel = scene->create_child<ui::Frame>("");
        reel->set_background_color(smlt::Color::none());
        reel->set_border_width(smlt::ui::Px(0));
        reel->set_layout_direction(smlt::ui::LAYOUT_DIRECTION_LEFT_TO_RIGHT);
        reel->set_space_between(smlt::ui::Px(3));
        dialog->pack_child(reel);

        std::vector<smlt::ui::Label*> slots;
        for(int i = 0; i < 4; ++i) {
            auto slot = scene->create_child<ui::Label>(" ");
            slot->resize(smlt::ui::Px(26), smlt::ui::Px(32));
            slot->set_border_width(smlt::ui::Px(1));
            reel->pack_child(slot);
            slots.push_back(slot);
        }

        auto hint = scene->create_child<ui::Label>("Left/Right: slot");
        hint->resize(smlt::ui::Px(360), smlt::ui::Px(-1));
        dialog->pack_child(hint);

        // Simulate show_name_dialog(): headline gets real 2-line text after
        // everything else is already packed.
        headline->set_text("Ye conquered the seven seas!\nYe made rank 1st!");

        // The title text must fit within the frame (no space-for-title bug).
        assert_true(dialog->content_width() >= smlt::ui::Px(360));

        // The headline (now two lines tall) must sit below the title bar.
        auto title_bottom = (dialog->outer_height().value / 2.0f) -
                             dialog->line_height().value;
        auto headline_top = headline->transform->translation_2d().y;
        assert_true(headline_top <= title_bottom);

        // All four reel slots must be distinctly, evenly spaced (26px wide,
        // 3px apart -> 29px between consecutive left edges), not stacked
        // on top of each other.
        for(std::size_t i = 1; i < slots.size(); ++i) {
            auto prev_x = slots[i - 1]->transform->translation_2d().x;
            auto cur_x = slots[i]->transform->translation_2d().x;
            assert_equal(int(cur_x - prev_x), 29);
        }
    }

    void test_leaderboard_repro() {
        // Faithful reproduction of sinksub's leaderboard dialog: a titled
        // vertical Frame with 10 rows packed with empty placeholder text,
        // then a hint, then every row is given real text afterwards
        // (exactly like populate_leaderboard_labels()).
        smlt::ui::Frame* dialog = scene->create_child<ui::Frame>("");
        dialog->set_text("Hall o' Legends");
        dialog->set_border_width(smlt::ui::Px(3));
        dialog->set_font("Orbitron", smlt::ui::Px(22));
        dialog->set_padding(smlt::ui::Px(16));
        dialog->set_space_between(smlt::ui::Px(4));
        dialog->set_anchor_point(0.5f, 0.5f);

        std::vector<smlt::ui::Label*> rows;
        for(int i = 0; i < 10; ++i) {
            auto label = scene->create_child<ui::Label>("");
            label->resize(smlt::ui::Px(320), smlt::ui::Px(-1));
            dialog->pack_child(label);
            rows.push_back(label);
        }

        auto hint = scene->create_child<ui::Label>("Press START to continue");
        hint->resize(smlt::ui::Px(320), smlt::ui::Px(-1));
        dialog->pack_child(hint);

        for(int i = 0; i < 10; ++i) {
            rows[i]->set_text("1st. SomePlayerName - 123456");
        }

        // Title must fit, and rows must not overlap the title bar.
        assert_true(dialog->content_width() >= smlt::ui::Px(320));
        auto title_bar_bottom =
            (dialog->outer_height().value / 2.0f) - dialog->line_height().value;
        assert_true(rows.front()->transform->translation_2d().y <= title_bar_bottom);

        // Rows must be evenly spaced with no overlap: each row is
        // line_height() tall (single line), 4px apart.
        auto row_height = rows.front()->outer_height().value;
        for(std::size_t i = 1; i < rows.size(); ++i) {
            auto prev_y = rows[i - 1]->transform->translation_2d().y;
            auto cur_y = rows[i]->transform->translation_2d().y;
            assert_equal(int(prev_y - cur_y), row_height + 4);
        }
    }

    void test_scrollbar_inset() {
        auto frame = scene->create_child<ui::Frame>("");
        frame->set_layout_direction(ui::LAYOUT_DIRECTION_TOP_TO_BOTTOM);
        frame->set_scrolling_enabled(ui::SCROLL_DIRECTION_VERTICAL);
        frame->resize(smlt::ui::Px(-1), smlt::ui::Px(200));

        auto child = scene->create_child<ui::Label>("child");
        child->resize(smlt::ui::Px(100), smlt::ui::Px(20));
        frame->pack_child(child);

        auto bar = frame->vertical_scrollbar();
        auto initial_width = frame->outer_width();
        auto initial_bar_y = bar->transform->translation_2d().y;
        auto initial_bar_height = bar->outer_height();

        frame->set_scrollbar_inset(smlt::ui::Px(6));

        float bar_right = bar->transform->translation_2d().x +
                          float(bar->outer_width().value);
        float inner_right = float(frame->outer_width().value) -
                            float(frame->border_width().value);
        assert_close(inner_right - bar_right, 6.0f, 0.01f);

        assert_close(float(bar->transform->translation_2d().y),
                     initial_bar_y + 6.0f, 0.01f);
        assert_close(float(bar->outer_height().value),
                     float(initial_bar_height.value) - 12.0f, 0.01f);

        // Fit-content width must grow to reserve the inset too
        assert_equal(frame->outer_width().value,
                     initial_width.value + 6);
    }

    void test_foreground_image_nine_slice() {
        auto texture = scene->assets->create_texture(32, 32);
        auto frame = scene->create_child<ui::Frame>("");
        frame->set_text("Title");
        frame->resize(smlt::ui::Px(100), smlt::ui::Px(100));
        frame->set_foreground_image(texture);
        frame->set_foreground_image_border(smlt::ui::Px(2));

        auto sm = frame->mesh()->find_submesh("foreground");
        assert_equal(sm->vertex_range_count(), 9u);

        auto border = frame->foreground_image_border();
        assert_equal(border.left, smlt::ui::Px(2));
        assert_equal(border.right, smlt::ui::Px(2));
        assert_equal(border.bottom, smlt::ui::Px(2));
        assert_equal(border.top, smlt::ui::Px(2));

        frame->set_foreground_image_border(smlt::ui::Px(0));
        assert_equal(sm->vertex_range_count(), 1u);
    }

    void test_ensure_child_visible() {
        auto frame = scene->create_child<ui::Frame>("");
        frame->set_scrolling_enabled(ui::SCROLL_DIRECTION_VERTICAL);
        frame->resize(smlt::ui::Px(-1), smlt::ui::Px(100));

        auto first = scene->create_child<ui::Frame>("");
        first->resize(smlt::ui::Px(80), smlt::ui::Px(80));
        frame->pack_child(first);

        auto middle = scene->create_child<ui::Frame>("");
        middle->resize(smlt::ui::Px(80), smlt::ui::Px(80));
        frame->pack_child(middle);

        auto last = scene->create_child<ui::Frame>("");
        last->resize(smlt::ui::Px(80), smlt::ui::Px(80));
        frame->pack_child(last);

        auto is_fully_visible = [&](ui::Frame* child) {
            auto anchor = child->anchor_point();
            auto pos = child->transform->translation_2d();
            auto h = float(child->outer_height().value);
            float top = pos.y + (1.0f - anchor.y) * h;
            float bottom = top - h;
            auto clip = frame->clip_area();
            return top <= clip.max().y + 0.01f &&
                   bottom >= clip.min().y - 0.01f;
        };

        frame->ensure_child_visible(last);
        assert_true(is_fully_visible(last));
        assert_true(frame->scroll_y().value > 0);

        frame->ensure_child_visible(first);
        assert_true(is_fully_visible(first));
        assert_equal(frame->scroll_y().value, 0);
    }

    void test_partially_visible_child_mesh_is_clipped() {
        auto frame = scene->create_child<ui::Frame>("");
        frame->set_scrolling_enabled(ui::SCROLL_DIRECTION_VERTICAL);
        frame->resize(smlt::ui::Px(-1), smlt::ui::Px(100));

        auto child = scene->create_child<ui::Frame>("");
        child->resize(smlt::ui::Px(100), smlt::ui::Px(200));
        frame->pack_child(child);

        assert_true(bool(child->clip_rect()));

        auto clip = child->clip_rect().value();
        auto min = clip.min();
        auto max = clip.max();

        auto vdata = child->mesh()->vertex_data.get();
        for(uint32_t i = 0; i < vdata->count(); ++i) {
            auto p = *vdata->position_at<smlt::Vec3>(i);
            assert_true(p.x >= min.x - 0.01f && p.x <= max.x + 0.01f);
            assert_true(p.y >= min.y - 0.01f && p.y <= max.y + 0.01f);
        }
    }

    void test_vertical_scrollbar_ignores_padding() {
        auto frame = scene->create_child<ui::Frame>("");
        frame->set_layout_direction(ui::LAYOUT_DIRECTION_TOP_TO_BOTTOM);
        frame->set_scrolling_enabled(ui::SCROLL_DIRECTION_VERTICAL);
        frame->resize(smlt::ui::Px(-1), smlt::ui::Px(200));

        auto child = scene->create_child<ui::Label>("child");
        child->resize(smlt::ui::Px(100), smlt::ui::Px(20));
        frame->pack_child(child);

        auto bar = frame->vertical_scrollbar();
        assert_true(bar);
        assert_true(bar->is_visible());

        auto check_bar_pinned_to_inner_edge = [&]() {
            float bar_right = bar->transform->translation_2d().x +
                              float(bar->outer_width().value);
            float inner_right = float(frame->outer_width().value) -
                                float(frame->border_width().value);
            assert_close(bar_right, inner_right, 0.01f);
        };

        frame->set_padding(smlt::ui::Px(8));
        check_bar_pinned_to_inner_edge();

        frame->set_padding(smlt::ui::Px(32));
        check_bar_pinned_to_inner_edge();

        /* With a fit-content width the frame must reserve the scrollbar's
         * width, so the packed child cannot end up underneath it. */
        auto child_pos = child->transform->translation_2d();
        auto child_anchor = child->anchor_point();
        float child_right =
            child_pos.x + (1.0f - child_anchor.x) *
                              float(child->outer_width().value);
        assert_true(child_right <= bar->transform->translation_2d().x);
    }

    void test_scrollbars_are_child_widgets() {
        auto frame = scene->create_child<ui::Frame>("");

        assert_is_not_null(frame->vertical_scrollbar());
        assert_is_not_null(frame->horizontal_scrollbar());

        assert_equal(frame->vertical_scrollbar()->parent(),
                     (StageNode*)frame);
        assert_equal(frame->horizontal_scrollbar()->parent(),
                     (StageNode*)frame);

        // Callers can style the scrollbars like any other widget.
        auto texture = scene->assets->create_texture(8, 8);
        frame->vertical_scrollbar()->set_background_image(texture);
        assert_true(frame->vertical_scrollbar()->has_background_image());
    }

    void test_scrollbars_hidden_when_size_not_fixed() {
        auto frame = scene->create_child<ui::Frame>("");
        frame->set_scroll_direction(ui::SCROLL_DIRECTION_BOTH);

        // Width fixed, height dynamic -> only the horizontal scrollbar.
        frame->resize(ui::Px(100), ui::Px(-1));
        assert_true(frame->horizontal_scrollbar()->is_visible());
        assert_false(frame->vertical_scrollbar()->is_visible());

        // Height fixed, width dynamic -> only the vertical scrollbar.
        frame->resize(ui::Px(-1), ui::Px(100));
        assert_false(frame->horizontal_scrollbar()->is_visible());
        assert_true(frame->vertical_scrollbar()->is_visible());

        // Both fixed -> both scrollbars.
        frame->resize(ui::Px(100), ui::Px(100));
        assert_true(frame->horizontal_scrollbar()->is_visible());
        assert_true(frame->vertical_scrollbar()->is_visible());

        // Fit content -> neither scrollbar.
        frame->resize(ui::Px(-1), ui::Px(-1));
        assert_false(frame->horizontal_scrollbar()->is_visible());
        assert_false(frame->vertical_scrollbar()->is_visible());
    }

    void test_vertical_scrolling_and_clipping() {
        auto frame = scene->create_child<ui::Frame>("");
        frame->set_border_width(ui::Px(0));
        frame->set_padding(ui::Px(0));
        frame->resize(ui::Px(100), ui::Px(100));
        frame->set_scroll_direction(ui::SCROLL_DIRECTION_VERTICAL);

        std::vector<ui::Label*> rows;
        for(int i = 0; i < 5; ++i) {
            auto row = _make_scroll_test_widget(80, 40);
            frame->pack_child(row);
            rows.push_back(row);
        }

        assert_true(frame->vertical_scrollbar()->is_visible());
        assert_false(frame->horizontal_scrollbar()->is_visible());

        assert_equal(frame->max_scroll_y(), ui::Px(100));
        assert_equal(frame->max_scroll_x(), ui::Px(0));

        // The scrollbar sits inside the frame and reduces the clip area.
        auto clip = frame->clip_area();
        assert_close(clip.width(), 84.0f, 0.01f);
        assert_close(clip.height(), 100.0f, 0.01f);
        assert_equal(frame->vertical_scrollbar()->outer_width(), ui::Px(16));
        assert_equal(frame->vertical_scrollbar()->outer_height(),
                     ui::Px(100));

        auto row0_y = rows[0]->transform->translation_2d().y;

        // Rows 0 and 1 are visible; rows below the frame are clipped.
        assert_true(rows[0]->is_visible());
        assert_true(rows[1]->is_visible());
        assert_true(rows[2]->is_visible());
        assert_false(rows[3]->is_visible());
        assert_false(rows[4]->is_visible());

        frame->set_scroll_y(ui::Px(60));
        assert_equal(frame->scroll_y(), ui::Px(60));

        // Content moved up by the scroll amount and the clip followed it.
        assert_close(rows[0]->transform->translation_2d().y,
                     row0_y + 60.0f, 0.01f);
        assert_false(rows[0]->is_visible());
        assert_true(rows[1]->is_visible());
        assert_true(rows[2]->is_visible());
        assert_true(rows[3]->is_visible());
        assert_false(rows[4]->is_visible());

        // Offsets are clamped to the scrollable range.
        frame->set_scroll_y(ui::Px(1000));
        assert_equal(frame->scroll_y(), ui::Px(100));
    }

    void test_horizontal_scrolling_and_clipping() {
        auto frame = scene->create_child<ui::Frame>("");
        frame->set_border_width(ui::Px(0));
        frame->set_padding(ui::Px(0));
        frame->resize(ui::Px(100), ui::Px(100));
        frame->set_layout_direction(ui::LAYOUT_DIRECTION_LEFT_TO_RIGHT);
        frame->set_scroll_direction(ui::SCROLL_DIRECTION_HORIZONTAL);

        std::vector<ui::Label*> columns;
        for(int i = 0; i < 3; ++i) {
            auto column = _make_scroll_test_widget(50, 20);
            frame->pack_child(column);
            columns.push_back(column);
        }

        assert_true(frame->horizontal_scrollbar()->is_visible());
        assert_false(frame->vertical_scrollbar()->is_visible());

        assert_equal(frame->max_scroll_x(), ui::Px(50));
        assert_equal(frame->max_scroll_y(), ui::Px(0));

        auto clip = frame->clip_area();
        assert_close(clip.width(), 100.0f, 0.01f);
        assert_close(clip.height(), 84.0f, 0.01f);
        assert_equal(frame->horizontal_scrollbar()->outer_width(),
                     ui::Px(100));
        assert_equal(frame->horizontal_scrollbar()->outer_height(),
                     ui::Px(16));

        auto column0_x = columns[0]->transform->translation_2d().x;

        assert_true(columns[0]->is_visible());
        assert_true(columns[1]->is_visible());
        assert_false(columns[2]->is_visible());

        frame->set_scroll_x(ui::Px(50));
        assert_equal(frame->scroll_x(), ui::Px(50));

        assert_close(columns[0]->transform->translation_2d().x,
                     column0_x - 50.0f, 0.01f);
        assert_false(columns[0]->is_visible());
        assert_true(columns[1]->is_visible());
        assert_true(columns[2]->is_visible());
    }

    void test_both_scrollbars_reduce_clip_area() {
        auto frame = scene->create_child<ui::Frame>("");
        frame->set_border_width(ui::Px(0));
        frame->set_padding(ui::Px(0));
        frame->resize(ui::Px(100), ui::Px(100));
        frame->set_scroll_direction(ui::SCROLL_DIRECTION_BOTH);

        for(int i = 0; i < 4; ++i) {
            frame->pack_child(_make_scroll_test_widget(80, 40));
        }

        assert_true(frame->vertical_scrollbar()->is_visible());
        assert_true(frame->horizontal_scrollbar()->is_visible());

        // Scrollbars are inside the frame, they don't grow it.
        assert_equal(frame->outer_width(), ui::Px(100));
        assert_equal(frame->outer_height(), ui::Px(100));

        // Both bars reduce the clip rectangle, and each bar is shortened so
        // they meet at the bottom-right corner instead of overlapping.
        auto clip = frame->clip_area();
        assert_close(clip.width(), 84.0f, 0.01f);
        assert_close(clip.height(), 84.0f, 0.01f);
        assert_equal(frame->vertical_scrollbar()->outer_height(),
                     ui::Px(84));
        assert_equal(frame->horizontal_scrollbar()->outer_width(),
                     ui::Px(84));
    }

    void test_widgets_are_orphaned_if_retained() {
        smlt::ui::Frame* frame = _setup_frame();
        auto& children = frame->packed_children();

        for(auto& child: children) {
            assert_equal(child->parent(), frame);
        }

        auto child1 = children[0];
        frame->unpack_child(child1, smlt::ui::CHILD_CLEANUP_RETAIN);

        assert_false(child1->parent_is_scene());
        assert_true(scene->stray_nodes().count(child1));
    }

private:
    smlt::ui::Label* _make_scroll_test_widget(int width, int height) {
        auto label = scene->create_child<ui::Label>(" ");
        label->set_background_color(Color::white());
        label->set_border_width(ui::Px(0));
        label->set_padding(ui::Px(0));
        label->resize(ui::Px(width), ui::Px(height));
        return label;
    }

    smlt::ui::Frame* _setup_frame() {
        smlt::ui::Frame* frame = scene->create_child<ui::Frame>("");
        smlt::ui::Button* button = scene->create_child<ui::Button>("Button 1");
        smlt::ui::Label* label = scene->create_child<ui::Label>("Test Label");

        /* Can pack a child once, but not itself */
        assert_true(frame->pack_child(button));
        assert_false(frame->pack_child(button));
        assert_false(frame->pack_child(frame));

        /* By default, the frame would resize to contain the button */
        auto p = frame->padding();
        auto b = frame->border_width();

        auto fw = frame->outer_width();
        auto fh = frame->outer_height();
        auto bw = button->outer_width();
        auto bh = button->outer_height();
        assert_equal(fw, bw + p.left + p.right + (b * 2));
        assert_equal(fh, bh + p.top + p.bottom + (b * 2));

        assert_true(frame->pack_child(label));

        auto max_width = std::max(button->outer_width(), label->outer_width());
        auto child_height = button->outer_height() + label->outer_height();
        auto spacing = frame->space_between();

        fw = frame->outer_width();
        fh = frame->outer_height();

        assert_equal(fw, max_width + p.left + p.right + (b * 2));
        assert_equal(fh, child_height + spacing + p.top + p.bottom + (b * 2));
        return frame;
    }

    StagePtr stage_;
};


}
