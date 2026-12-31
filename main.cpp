#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/Notification.hpp>
#include <alphalaneous.editortab_api/API.hpp>

using namespace geode::prelude;

struct Question {
    const char* title;
    const char* saveKey;
    std::vector<const char*> options;
};

static const std::vector<Question> QUESTIONS = {
    {"Theme",   "theme",   {"Modern", "Hell", "Cyberpunk", "Hyper Realistic"}},
    {"Colors",  "colors",  {"Theme Default", "Custom"}},
    {"Detail",  "detail",  {"Light", "Medium", "Heavy"}},
    {"Effects", "effects", {"Calm", "Lots"}},
};

class StyleQuizPopup : public geode::Popup {
protected:
    bool init() {
        if (!Popup::init(360.f, 240.f))
            return false;

        this->setTitle("Style Quiz");

        float y = 60.f;
        for (auto const& q : QUESTIONS) {
            auto label = CCLabelBMFont::create(q.title, "bigFont.fnt");
            label->setScale(0.5f);
            m_mainLayer->addChildAtPosition(label, Anchor::Center, {-100.f, y});

            // load the last answer, and make sure it is still valid
            int index = Mod::get()->getSavedValue<int>(q.saveKey, 0);
            if (index < 0 || index >= static_cast<int>(q.options.size()))
                index = 0;

            // tapping the button cycles through the options
            auto button = CCMenuItemExt::createSpriteExtra(
                ButtonSprite::create(q.options[index]),
                [&q](CCMenuItemSpriteExtra* item) {
                    int next = (Mod::get()->getSavedValue<int>(q.saveKey, 0) + 1)
                        % static_cast<int>(q.options.size());
                    Mod::get()->setSavedValue<int>(q.saveKey, next);

                    auto sprite = static_cast<ButtonSprite*>(item->getNormalImage());
                    sprite->setString(q.options[next]);
                    item->updateSprite();
                }
            );
            button->setScale(0.7f);
            button->m_baseScale = 0.7f;
            m_buttonMenu->addChildAtPosition(button, Anchor::Center, {50.f, y});

            y -= 35.f;
        }

        auto done = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("Done"),
            [this](CCMenuItemSpriteExtra*) {
                Notification::create("Style saved!", NotificationIcon::Success)->show();
                this->onClose(nullptr);
            }
        );
        m_buttonMenu->addChildAtPosition(done, Anchor::Bottom, {0.f, 25.f});

        return true;
    }

public:
    static StyleQuizPopup* create() {
        auto ret = new StyleQuizPopup();
        if (ret->init()) {
            ret->autorelease();
            return ret;
        }
        delete ret;
        return nullptr;
    }
};

class $modify(AutoDecoEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer))
            return false;

        // the Style button lives in its own tab next to the block tabs
        auto button = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("Style"),
            [](CCMenuItemSpriteExtra*) {
                StyleQuizPopup::create()->show();
            }
        );

        auto items = CCArray::create();
        items->addObject(button);

        auto buildMode = alpha::editor_tabs::getMode(alpha::editor_tabs::Build);
        if (buildMode) {
            auto tabNode = alpha::editor_tabs::EditorTab::create(items);

            auto icon = CCLabelBMFont::create("S", "bigFont.fnt");
            icon->setScale(0.6f);

            buildMode->createTab("style-tab"_spr, tabNode, icon);
        }

        return true;
    }
};
