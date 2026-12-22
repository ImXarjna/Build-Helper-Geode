#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>

using namespace geode::prelude;

static bool isTriggerObj(GameObject* obj) {
    if (!obj) return false;
    return obj->m_objectID >= 900;
}

static GameObject* getFirstSelected(EditorUI* ui) {
    auto objs = ui->getSelectedObjects();
    if (!objs || objs->count() == 0) return nullptr;
    return static_cast<GameObject*>(objs->objectAtIndex(0));
}

static void applyULDM(LevelEditorLayer* editor) {
    if (!editor) return;
    auto mod = Mod::get();
    bool skipTriggers = mod->getSettingValue<bool>("uldm-skip-triggers");
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!obj) continue;
        if (skipTriggers && isTriggerObj(obj)) continue;
        obj->m_isDontFade = true;
        obj->m_isDontEnter = true;
        count++;
    }
    Notification::create(fmt::format("ULDM applied ke {} objek!", count), NotificationIcon::Success)->show();
}

static float snapVal(float v, int grid) {
    if (grid <= 0) grid = 30;
    return roundf(v / (float)grid) * (float)grid;
}

class $modify(BuilderHelperEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto mod = Mod::get();

        if (mod->getSettingValue<bool>("auto-uldm")) {
            this->scheduleOnce(schedule_selector(BuilderHelperEditorUI::onAutoULDM), 0.3f);
        }

        auto menu = CCMenu::create();
        menu->setID("builder-helper-menu"_spr);
        menu->setPosition({ 0.f, 0.f });

        auto copyBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_copyBtn_001.png"),
            this,
            menu_selector(BuilderHelperEditorUI::onCopyID)
        );
        copyBtn->setID("copy-object-id-btn"_spr);
        copyBtn->setPosition({ 30.f, 90.f });
        menu->addChild(copyBtn);

        auto snapBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png"),
            this,
            menu_selector(BuilderHelperEditorUI::onSnap)
        );
        snapBtn->setID("snap-btn"_spr);
        snapBtn->setPosition({ 30.f, 150.f });
        menu->addChild(snapBtn);

        auto layoutBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_playBtn_001.png"),
            this,
            menu_selector(BuilderHelperEditorUI::onLayout)
        );
        layoutBtn->setID("layout-btn"_spr);
        layoutBtn->setPosition({ 30.f, 50.f });
        menu->addChild(layoutBtn);

        auto decoBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_colorBtn_001.png"),
            this,
            menu_selector(BuilderHelperEditorUI::onDeco)
        );
        decoBtn->setID("deco-btn"_spr);
        decoBtn->setPosition({ 30.f, 10.f });
        menu->addChild(decoBtn);

        this->addChild(menu);
        return true;
    }

    void onCopyID(CCObject*) {
        auto selected = getFirstSelected(this);
        if (!selected) {
            FLAlertLayer::create("Builder Helper", "Pilih objek dulu cok!", "OK")->show();
            return;
        }
        int objID = selected->m_objectID;
        clipboard::write(fmt::format("{}", objID));
        Notification::create(fmt::format("Object ID {} udah ke-copy!", objID), NotificationIcon::Success)->show();
    }

    void onAutoULDM(float) {
        applyULDM(this->m_editorLayer);
    }

    void onSnap(CCObject*) {
        auto mod = Mod::get();
        int grid = mod->getSettingValue<int64_t>("grid-snap-size");
        auto objs = this->getSelectedObjects();
        if (!objs || objs->count() == 0) {
            FLAlertLayer::create("Builder Helper", "Pilih objek dulu!", "OK")->show();
            return;
        }
        for (auto obj : CCArrayExt<GameObject*>(objs)) {
            obj->setPosition({ snapVal(obj->getPositionX(), grid), snapVal(obj->getPositionY(), grid) });
        }
        Notification::create("Snap beres!", NotificationIcon::Success)->show();
    }

    void onLayout(CCObject*) {
        auto mod = Mod::get();
        int steps = mod->getSettingValue<int64_t>("layout-step-count");
        int grid = mod->getSettingValue<int64_t>("grid-snap-size");
        for (int i = 0; i < steps; i++) {
            auto obj = GameObject::create(1);
            if (!obj) continue;
            obj->setPosition({ (float)(i * grid), 90.f });
            this->m_editorLayer->m_objects->addObject(obj);
            this->m_editorLayer->addChild(obj);
        }
        Notification::create(fmt::format("Layout {} blok dibuat!", steps), NotificationIcon::Success)->show();
    }

    void onDeco(CCObject*) {
        auto mod = Mod::get();
        int base = mod->getSettingValue<int64_t>("deco-base-channel");
        int detail = mod->getSettingValue<int64_t>("deco-detail-channel");
        auto objs = this->getSelectedObjects();
        if (!objs || objs->count() == 0) {
            FLAlertLayer::create("Builder Helper", "Pilih objek dulu buat Auto Deco!", "OK")->show();
            return;
        }
        for (auto obj : CCArrayExt<GameObject*>(objs)) {
            if (obj->m_baseColor) obj->m_baseColor->m_colorID = base;
            if (obj->m_detailColor) obj->m_detailColor->m_colorID = detail;
            obj->updateCustomScale();
        }
        Notification::create("Auto Deco applied!", NotificationIcon::Success)->show();
    }

    void keyDown(enumKeyCodes key, double timestamp) {
        auto mod = Mod::get();
        int toggleKey = mod->getSettingValue<int64_t>("keybind-toggle-panel");
        int uldmKey = mod->getSettingValue<int64_t>("keybind-auto-uldm");
        if ((int)key == toggleKey) {
            auto menu = this->getChildByID("builder-helper-menu"_spr);
            if (menu) menu->setVisible(!menu->isVisible());
        }
        if ((int)key == uldmKey) {
            applyULDM(this->m_editorLayer);
        }
        EditorUI::keyDown(key, timestamp);
    }
};

$on_mod(Loaded) {
    log::info("Builder Helper v0.2.0 loaded - Copy ID + ULDM + Snap + Layout + Deco siap!");
}
