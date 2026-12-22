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
            menu
