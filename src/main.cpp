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
    bool init(LevelEditorLayer* editorLayer
