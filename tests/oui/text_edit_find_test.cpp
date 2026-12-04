#include <oui/application.h>
#include <oui/scripted_backend.h>
#include <oui/text_edit.h>

#include <gtest/gtest.h>

#include <string_view>

namespace
{

using namespace olagarro::oui;

void type(Application& application, std::string_view text)
{
    for(const auto character : text)
    {
        application.dispatch_event(TextEvent{static_cast<char32_t>(character)});
    }
}

TEST(OuiTextEditFindTests, CtrlFFindsAsItIsTypedAndEscapeGoesBackToTheText)
{
    Application application{scripted_backend()};
    auto owned{text_edit()};
    auto& edit{*owned};
    edit.set_text("one needle, a Needle and no more");
    application.set_content(std::move(owned));
    application.focus(edit);
    application.run_frame();
    application.dispatch_event(TextEvent{U'f', true});
    EXPECT_FALSE(edit.is_finding()) << "off unless set";
    edit.set_find_enabled(true);
    // Its own even where the application has another use for it.
    auto taken{false};
    application.commands().register_command("find", "Find", [&taken] { taken = true; });
    application.commands().bind("find", {U'f', true});
    application.dispatch_event(TextEvent{U'f', true});
    EXPECT_TRUE(edit.is_finding());
    EXPECT_FALSE(taken);
    type(application, "needle");
    EXPECT_EQ(edit.search_match_count(), 2u);
    EXPECT_EQ(edit.selection_range(), (std::pair<std::size_t, std::size_t>{4, 10}));
    application.dispatch_event(KeyEvent{Key::enter});
    EXPECT_EQ(edit.selected_text(), "Needle");
    edit.paste("x\ny");
    EXPECT_EQ(edit.search_match_count(), 0u) << "what is pasted is looked for";
    application.dispatch_event(KeyEvent{Key::backspace});
    EXPECT_EQ(edit.selected_text(), "needle");
    application.dispatch_event(KeyEvent{Key::escape});
    EXPECT_FALSE(edit.is_finding());
    EXPECT_EQ(edit.search_match_count(), 0u);
    type(application, "X");
    EXPECT_EQ(edit.text(), "one X, a Needle and no more");
}

} // namespace
