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
    if (!editor || !editor->m_objects) return;
    bool skipTriggers = Mod::get()->getSettingValue<bool>("uldm-skip-triggers");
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
        auto winSize = CCDirector::get()->getWinSize();
        auto bg = CCLayerColor::create({ 0, 0, 0, 110 }, 58.f, 210.f);
        bg->setID("builder-helper-bg"_spr);
        bg->setPosition({ winSize.width - 68.f, winSize.height - 240.f });
        this->addChild(bg);
        auto title = CCLabelBMFont::create("HELPER", "bigFont.fnt");
        title->setScale(0.35f);
        title->setColor({ 255, 220, 80 });
        title->setPosition({ winSize.width - 39.f, winSize.height - 32.f });
        this->addChild(title);
        auto menu = CCMenu::create();
        menu->setID("builder-helper-menu"_spr);
        menu->setPosition({ 0.f, 0.f });
        auto mk = [&](const char* spr, SEL_MenuHandler sel, float y, const char* id, const char* label) {
            auto sprite = CCSprite::createWithSpriteFrameName(spr);
            if (!sprite) return;
            auto btn = CCMenuItemSpriteExtra::create(sprite, this, sel);
            if (!btn) return;
            btn->setID(id);
            btn->setScale(0.55f);
            btn->setPosition({ winSize.width - 39.f, y });
            auto lbl = CCLabelBMFont::create(label, "chatFont.fnt");
            lbl->setScale(0.45f);
            lbl->setColor({ 255, 255, 255 });
            lbl->setPosition({ winSize.width - 39.f, y - 24.f });
            this->addChild(lbl);
            menu->addChild(btn);
        };
        float top = winSize.height - 65.f;
        mk("GJ_copyBtn_001.png", menu_selector(BuilderHelperEditorUI::onCopyID), top, "copy-object-id-btn"_spr, "COPY ID");
        mk("GJ_plusBtn_001.png", menu_selector(BuilderHelperEditorUI::onSnap), top - 45.f, "snap-btn"_spr, "SNAP");
        mk("GJ_playBtn_001.png", menu_selector(BuilderHelperEditorUI::onLayout), top - 90.f, "layout-btn"_spr, "LAYOUT");
        mk("GJ_colorBtn_001.png", menu_selector(BuilderHelperEditorUI::onDeco), top - 135.f, "deco-btn"_spr, "DECO");
        mk("GJ_starBtn_001.png", menu_selector(BuilderHelperEditorUI::onULDMBtn), top - 180.f, "uldm-btn"_spr, "ULDM");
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
    void onULDMBtn(CCObject*) {
        applyULDM(this->m_editorLayer);
    }
    void onSnap(CCObject*) {
        int grid = Mod::get()->getSettingValue<int64_t>("grid-snap-size");
        auto objs = this->getSelectedObjects();
        if (!objs || objs->count() == 0) {
            FLAlertLayer::create("Builder Helper", "Pilih objek dulu!", "OK")->show();
            return;
        }
        for (auto obj : CCArrayExt<GameObject*>(objs)) {
            if (!obj) continue;
            obj->setPosition({ snapVal(obj->getPositionX(), grid), snapVal(obj->getPositionY(), grid) });
        }
        Notification::create("Snap beres!", NotificationIcon::Success)->show();
    }
    void onLayout(CCObject*) {
        int steps = Mod::get()->getSettingValue<int64_t>("layout-step-count");
        int grid = Mod::get()->getSettingValue<int64_t>("grid-snap-size");
        for (int i = 0; i < steps; i++) {
            auto obj = this->m_editorLayer->createObject(1, { (float)(i * grid), 90.f }, false);
            if (!obj) continue;
        }
        Notification::create(fmt::format("Layout {} blok dibuat!", steps), NotificationIcon::Success)->show();
    }
    void onDeco(CCObject*) {
        int base = Mod::get()->getSettingValue<int64_t>("deco-base-channel");
        int detail = Mod::get()->getSettingValue<int64_t>("deco-detail-channel");
        auto objs = this->getSelectedObjects();
        if (!objs || objs->count() == 0) {
            FLAlertLayer::create("Builder Helper", "Pilih objek dulu buat Auto Deco!", "OK")->show();
            return;
        }
        for (auto obj : CCArrayExt<GameObject*>(objs)) {
            if (!obj) continue;
            if (obj->m_baseColor) obj->m_baseColor->m_colorID = base;
            if (obj->m_detailColor) obj->m_detailColor->m_colorID = detail;
        }
        Notification::create("Auto Deco applied!", NotificationIcon::Success)->show();
    }
    void keyDown(enumKeyCodes key, double timestamp) {
        auto toggleBind = Mod::get()->getSettingValue<Keybind>("keybind-toggle-panel");
        auto uldmBind = Mod::get()->getSettingValue<Keybind>("keybind-auto-uldm");
        if (toggleBind.getKey() == key) {
            auto menu = this->getChildByID("builder-helper-menu"_spr);
            auto bg = this->getChildByID("builder-helper-bg"_spr);
            if (menu) menu->setVisible(!menu->isVisible());
            if (bg) bg->setVisible(!bg->isVisible());
        }
        if (uldmBind.getKey() == key) {
            applyULDM(this->m_editorLayer);
        }
        EditorUI::keyDown(key, timestamp);
    }
};

$on_mod(Loaded) {
    log::info("Builder Helper v0.2.0 loaded!");
}
