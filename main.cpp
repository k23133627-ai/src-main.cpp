#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <sstream>
#include <random>

using namespace geode::prelude;

static std::vector<int> parseIDs(std::string const& s) {
    std::vector<int> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        try { out.push_back(std::stoi(item)); } catch (...) {}
    }
    return out;
}

class $modify(AutoDecorUI, EditorUI) {
    bool init(LevelEditorLayer* lel) {
        if (!EditorUI::init(lel)) return false;

        auto spr = ButtonSprite::create("Decor");
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AutoDecorUI::onAutoDecor));
        auto menu = CCMenu::create();
        menu->addChild(btn);
        auto win = CCDirector::get()->getWinSize();
        menu->setPosition({win.width - 45.f, win.height / 2.f + 40.f});
        menu->setZOrder(100);
        this->addChild(menu);
        return true;
    }

    void onAutoDecor(CCObject*) {
        auto ids = parseIDs(Mod::get()->getSettingValue<std::string>("decor-ids"));
        if (ids.empty()) {
            FLAlertLayer::create("Auto Decor", "Список ID пуст (настройки мода).", "OK")->show();
            return;
        }
        int perBlock = (int)Mod::get()->getSettingValue<int64_t>("per-block");

        auto selected = this->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Auto Decor", "Сначала выдели блоки.", "OK")->show();
            return;
        }

        static std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<size_t> pick(0, ids.size() - 1);
        std::uniform_int_distribution<int> side(0, 3);
        std::uniform_int_distribution<int> rot(0, 3);

        // клетка = 30 юнитов; соседи: сверху, снизу, слева, справа
        CCPoint offsets[4] = {{0.f, 30.f}, {0.f, -30.f}, {-30.f, 0.f}, {30.f, 0.f}};

        // копия списка, чтобы не менять массив во время обхода
        std::vector<GameObject*> objs;
        for (auto obj : CCArrayExt<GameObject*>(selected)) objs.push_back(obj);

        int count = 0;
        for (auto obj : objs) {
            auto base = obj->getPosition();
            for (int i = 0; i < perBlock; i++) {
                auto pos = base + offsets[side(rng)];
                auto deco = m_editorLayer->createObject(ids[pick(rng)], pos, false);
                if (deco) {
                    deco->setRotation(rot(rng) * 90.f);
                    count++;
                }
            }
        }
        Notification::create(fmt::format("Декора добавлено: {}", count), NotificationIcon::Success)->show();
    }
};
