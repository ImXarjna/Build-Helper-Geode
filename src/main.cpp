#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>

using namespace geode::prelude;

// Builder Helper - v0.2.0 - GD 2.2091 / Geode 6
// Gabungan: Copy ID (cpp asli lu) + ULDM / Snap / Layout / Deco (dari mod.json lu)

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

        // Auto ULDM dari mod.json
        if (mod->getSettingValue<bool>("auto-uldm")) {
            this->scheduleOnce(schedule_selector(BuilderHelperEditorUI::onAutoULDM), 0.3f);
        }

        auto menu = CCMenu::create();
        menu->setID("builder-helper-menu"_spr);
        menu->setPosition({ 0.f, 0.f });

        auto mkBtn = [&](const char* spr, SEL_MenuHandler sel, float y, const char* id) {
            auto btn = CCMenuItemSpriteExtra::create(
                CCSprite::createWithSpriteFrameName(spr), this, sel
            );
            btn->setID(id);
            btn->setPosition({ 30.f, y });
            menu->addChild(btn);
        };

        // Tombol asli lu - Copy ID
        mkBtn("GJ_copyBtn_001.png", menu_selector(BuilderHelperEditorUI::onCopyID), 90.f, "copy-object-id-btn"_spr);
        // Tombol tambahan dari mod.json
        mkBtn("GJ_plusBtn_001.png", menu_selector(BuilderHelperEditorUI::onSnap), 150.f, "snap-btn"_spr);
        mkBtn("GJ_playBtn_001.png", menu_selector(BuilderHelperEditorUI::onLayout), 50.f, "layout-btn"_spr);
        mkBtn("GJ_colorBtn_001.png", menu_selector(BuilderHelperEditorUI::onDeco), 10.f, "deco-btn"_spr);

        this->addChild(menu);
        return true;
    }

    // === COPY ID - dari cpp asli lu, udah di-fix buat Geode 6 ===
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
            obj->setPosition({ (float)(i * grid), 90.f });
            this->m_editorLayer->addObject(obj);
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
            obj->m_baseColor = base;
            obj->m_detailColor = detail;
        }
        Notification::create("Auto Deco applied!", NotificationIcon::Success)->show();
    }

    void keyDown(enumKeyCodes key) {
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
        EditorUI::keyDown(key);
    }
};

$on_mod(Loaded) {
    log::info("Builder Helper v0.2.0 loaded - Copy ID + ULDM + Snap + Layout + Deco siap!");
}
