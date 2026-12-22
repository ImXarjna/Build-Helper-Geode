#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>

using namespace geode::prelude;

// Builder Helper - v0.2.0 - buat GD 2.2091 / Geode 6
// Fitur: tombol Copy Object ID + notif pas masuk editor

class $modify(BuilderHelperEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        // Tombol kecil di pojok editor buat copy ID objek yang dipilih
        auto copyBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_copyBtn_001.png"),
            this,
            menu_selector(BuilderHelperEditorUI::onCopyID)
        );
        copyBtn->setID("copy-object-id-btn"_spr);
        copyBtn->setPosition({ 30.f, 90.f });

        auto menu = CCMenu::create();
        menu->setID("builder-helper-menu"_spr);
        menu->setPosition({ 0.f, 0.f });
        menu->addChild(copyBtn);
        this->addChild(menu);

        return true;
    }

    void onCopyID(CCObject*) {
        auto selected = this->getSelectedObject();
        if (!selected) {
            FLAlertLayer::create("Builder Helper", "Pilih objek dulu cok!", "OK")->show();
            return;
        }

        int objID = selected->m_objectID;
        std::string text = fmt::format("{}", objID);
        clipboard::write(text);

        auto notif = fmt::format("Object ID {} udah ke-copy!", objID);
        Notification::create(notif, NotificationIcon::Success)->show();
    }
};

$on_mod(Loaded) {
    log::info("Builder Helper v0.2.0 loaded - siap ngebantu build!");
}
