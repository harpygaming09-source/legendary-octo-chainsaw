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

// Adds a thin outline around the outer edges of the selected blocks.
static void decorateSelection() {
    auto ui = EditorUI::get();
    auto editor = LevelEditorLayer::get();
    if (!ui || !editor) return;

    // only full-size solid blocks get an outline
    std::vector<CCPoint> blocks;
    auto selected = ui->getSelectedObjects();
    if (selected) {
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            auto const& rect = obj->getObjectRect();
            if (obj->m_objectType == GameObjectType::Solid &&
                std::abs(rect.size.width - 30.f) < 1.f &&
                std::abs(rect.size.height - 30.f) < 1.f) {
                blocks.push_back(obj->getPosition());
            }
        }
    }

    if (blocks.empty()) {
        Notification::create("Select some square blocks first", NotificationIcon::Warning)->show();
        return;
    }

    // one color channel per theme: Modern, Hell, Cyberpunk, Hyper Realistic
    static const ccColor3B COLORS[] = {
        {255, 255, 255}, {255, 40, 20}, {0, 255, 255}, {255, 200, 90}
    };
    int theme = Mod::get()->getSavedValue<int>("theme", 0);
    if (theme < 0 || theme > 3) theme = 0;
    int channel = 900 + theme;

    if (editor->m_effectManager) {
        if (auto action = editor->m_effectManager->getColorAction(channel)) {
            action->m_color = COLORS[theme];
            action->m_fromColor = COLORS[theme];
        }
    }

    auto hasBlockAt = [&blocks](CCPoint point) {
        for (auto const& other : blocks) {
            if (ccpDistance(other, point) < 5.f) return true;
        }
        return false;
    };

    // object 468 is the flat "Outline Top" line, rotated to face each side
    struct Side { CCPoint direction; float rotation; };
    static const Side SIDES[] = {
        {{0.f, 1.f}, 0.f}, {{1.f, 0.f}, 90.f}, {{0.f, -1.f}, 180.f}, {{-1.f, 0.f}, 270.f}
    };

    auto lines = CCArray::create();
    for (auto const& block : blocks) {
        for (auto const& side : SIDES) {
            if (hasBlockAt(block + side.direction * 30.f)) continue;

            auto line = editor->createObject(468, block + side.direction * 14.f, false);
            if (!line) continue;

            line->setRotation(side.rotation);
            if (line->m_baseColor) line->m_baseColor->m_colorID = channel;
            lines->addObject(line);
        }
    }

    // leave the new lines selected so they are easy to move or delete
    ui->deselectAll();
    if (lines->count() > 0) ui->selectObjects(lines, true);
    ui->updateButtons();

    Notification::create("Decorated!", NotificationIcon::Success)->show();
}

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
        m_buttonMenu->addChildAtPosition(done, Anchor::Bottom, {-70.f, 25.f});

        auto decorate = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("Decorate"),
            [this](CCMenuItemSpriteExtra*) {
                this->onClose(nullptr);
                decorateSelection();
            }
        );
        m_buttonMenu->addChildAtPosition(decorate, Anchor::Bottom, {60.f, 25.f});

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
