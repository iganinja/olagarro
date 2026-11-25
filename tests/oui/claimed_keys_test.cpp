#include <oui/application.h>
#include <oui/button.h>
#include <oui/combo_box.h>
#include <oui/layout.h>
#include <oui/line_edit.h>
#include <oui/number_field.h>
#include <oui/scripted_backend.h>
#include <oui/slider.h>

#include <gtest/gtest.h>

#include <memory>
#include <string>

using namespace olagarro;

// A program may bind the arrows, Home, End and the page keys, as a video editor moves its playhead with them; a widget
// with the focus that moves within itself with those keys keeps them: an open drop-down's options, a number field's
// steps, a slider. Elsewhere they are the program's.
TEST(OuiClaimedKeysTests, AWidgetThatMovesWithTheArrowsKeepsThemFromTheProgramsShortcuts)
{
    oui::Application application{oui::scripted_backend({}, {80, 25})};
    auto content{oui::column()};
    auto& combo{content->add(oui::combo_box({"one", "two", "three"}))};
    auto& number{content->add(oui::number_field())};
    number.set_range(0, 100);
    number.set_value(5);
    auto& slider{content->add(oui::slider())};
    slider.set_range(0, 10);
    slider.set_value(5);
    auto& button{content->add(oui::button("Go"))};
    application.set_content(std::move(content));
    application.render();
    auto ran{0};
    application.commands().register_command("go", "Go", [&ran] { ++ ran; });
    for(const auto key : {oui::Key::up, oui::Key::down, oui::Key::left, oui::Key::right, oui::Key::home, oui::Key::end,
                          oui::Key::page_up, oui::Key::page_down})
    {
        application.commands().bind("go", oui::KeyShortcut{key});
    }
    const auto press{[&application](oui::Key key) { application.dispatch_event(oui::KeyEvent{key}); }};

    // Its text, where Tab from the drop-down goes, as a click on it does.
    application.focus(combo);
    press(oui::Key::tab);
    ASSERT_NE(application.focused(), &combo);
    press(oui::Key::up);
    press(oui::Key::page_up);
    EXPECT_EQ(number.value(), 16.0);
    EXPECT_EQ(ran, 0);

    application.focus(slider);
    press(oui::Key::right);
    press(oui::Key::home);
    EXPECT_EQ(slider.value(), 0.0);
    EXPECT_EQ(ran, 0);

    // A drop-down keeps them while it is open, and only then.
    application.focus(combo);
    press(oui::Key::enter);
    press(oui::Key::down);
    press(oui::Key::end);
    EXPECT_EQ(combo.selected(), 2u);
    EXPECT_EQ(ran, 0);
    press(oui::Key::enter);
    press(oui::Key::up);
    EXPECT_EQ(combo.selected(), 2u);
    EXPECT_EQ(ran, 1);

    application.focus(button);
    press(oui::Key::down);
    press(oui::Key::page_down);
    EXPECT_EQ(ran, 3);
}

// No number has a space, so a number field leaves Space to the program, as a video editor plays with it; a text field
// keeps it, and with nothing bound to it the number field's Space changes nothing.
TEST(OuiClaimedKeysTests, ANumberFieldLeavesSpaceToTheProgramAndATextFieldKeepsIt)
{
    oui::Application application{oui::scripted_backend({}, {80, 25})};
    auto content{oui::column()};
    auto& number{content->add(oui::number_field())};
    number.set_range(0, 100);
    number.set_value(5);
    auto& text{content->add(oui::line_edit())};
    application.set_content(std::move(content));
    application.render();
    const auto space{[&application] { application.dispatch_event(oui::KeyEvent{oui::Key::space}); }};

    application.focus(number.text_field());
    space();
    application.dispatch_event(oui::TextEvent{U' '});
    EXPECT_EQ(number.value(), 5.0);

    auto played{0};
    application.commands().register_command("play", "Play", [&played] { ++ played; });
    application.commands().bind("play", oui::KeyShortcut{oui::Key::space});
    space();
    application.dispatch_event(oui::TextEvent{U' '});
    EXPECT_EQ(played, 1) << "Space as text is no key bound";
    EXPECT_EQ(number.value(), 5.0);

    application.focus(text);
    space();
    EXPECT_EQ(played, 1);
    EXPECT_EQ(text.text(), " ");
    application.set_content(nullptr);
}

TEST(OuiClaimedKeysTests, AFieldKeepsEveryArrowAndPageKeyFromTheProgramsShortcuts)
{
    oui::Application application{oui::scripted_backend({}, {80, 25})};
    auto content{oui::column()};
    auto& text{content->add(oui::line_edit())};
    auto& number{content->add(oui::number_field())};
    number.set_range(0, 100);
    number.set_value(5);
    auto& button{content->add(oui::button("Go"))};
    application.set_content(std::move(content));
    application.render();
    auto moved{0};
    for(const auto key : {oui::Key::up, oui::Key::down, oui::Key::page_up, oui::Key::page_down})
    {
        const auto id{"move" + std::to_string(static_cast<int>(key))};
        application.commands().register_command(id, "Move", [&moved] { ++ moved; });
        application.commands().bind(id, oui::KeyShortcut{key});
    }

    // A field does not use them, and no shortcut has them while it has the focus.
    application.focus(text);
    application.dispatch_event(oui::TextEvent{U'a'});
    for(const auto key : {oui::Key::up, oui::Key::down, oui::Key::page_up, oui::Key::page_down})
    {
        application.dispatch_event(oui::KeyEvent{key});
    }
    EXPECT_EQ(text.text(), "a");
    EXPECT_EQ(moved, 0) << "none reached the program's shortcuts";
    EXPECT_EQ(application.focused(), &text);

    // A number field's still step its number.
    application.focus(number.text_field());
    application.dispatch_event(oui::KeyEvent{oui::Key::up});
    EXPECT_EQ(number.value(), 6.0);
    application.dispatch_event(oui::KeyEvent{oui::Key::page_down});
    EXPECT_EQ(number.value(), 0.0);
    EXPECT_EQ(moved, 0);

    // Away from a field, they are the program's.
    application.focus(button);
    application.dispatch_event(oui::KeyEvent{oui::Key::up});
    EXPECT_EQ(moved, 1);
    application.set_content(nullptr);
}

namespace
{

// A view that answers Alt+A whatever in it has the focus, as a task list adds a task, over a menu with the same key.
class ViewWithAKey final : public oui::Container
{
  public:
    [[nodiscard]] bool claims_key(const oui::Event& event) const override
    {
        const auto* const text{std::get_if<oui::TextEvent>(&event)};
        return text != nullptr && text->alt && !text->control && (text->codepoint == U'a' || text->codepoint == U'A');
    }
    bool handle_event(const oui::Event& event) override
    {
        if(claims_key(event))
        {
            ++ answered;
            return true;
        }
        return Container::handle_event(event);
    }
    [[nodiscard]] oui::Size measure(const oui::Constraints& constraints) const override
    {
        return child_count() > 0 ? child_at(0).measure(constraints) : oui::Size{};
    }
    void arrange(const oui::Rect& bounds) override
    {
        Widget::arrange(bounds);
        if(child_count() > 0)
        {
            child_at(0).arrange(bounds);
        }
    }

    int answered{0};
};

} // namespace

// What holds the focus may claim a key for it: the view's Alt+A is its own while any of its fields has the focus, and
// the program's elsewhere.
TEST(OuiClaimedKeysTests, WhatHoldsTheFocusedWidgetMayClaimAKeyForIt)
{
    oui::Application application{oui::scripted_backend({}, {80, 25})};
    auto content{oui::column()};
    auto view{std::make_unique<ViewWithAKey>()};
    auto& inside{view->add(oui::line_edit())};
    auto& held{*view};
    content->add(std::move(view));
    auto& outside{content->add(oui::line_edit())};
    application.set_content(std::move(content));
    application.render();
    auto ran{0};
    application.commands().register_command("menu", "Menu", [&ran] { ++ ran; });
    application.commands().bind("menu", oui::Shortcut{U'a', false, true});
    const auto alt_a{[&application] { application.dispatch_event(oui::TextEvent{U'a', false, true}); }};

    application.focus(inside);
    alt_a();
    EXPECT_EQ(held.answered, 1);
    EXPECT_EQ(ran, 0);
    EXPECT_EQ(inside.text(), "") << "nor does the field take it";

    application.focus(outside);
    alt_a();
    EXPECT_EQ(held.answered, 1);
    EXPECT_EQ(ran, 1);
}
