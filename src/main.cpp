#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/GameObject.hpp>

using namespace geode::prelude;

static bool isTriggerObj(GameObject* obj) {
    if (!obj) return false;
    return obj->m_objectID >= 900;
}

static GameObject* getFirstSelected(EditorUI* ui) {
    if (!ui) return nullptr;
    auto objs = ui->getSelectedObjects();
    if (!objs || objs->count() == 0) return nullptr;
    return static_cast<GameObject*>(objs->objectAtIndex(0));
}

static CCArray* getSelected(EditorUI* ui) {
    if (!ui) return nullptr;
    return ui->getSelectedObjects();
}

static bool hasSelection(EditorUI* ui) {
    auto objs = getSelected(ui);
    return objs && objs->count() > 0;
}

static void showAlert(const char* msg) {
    FLAlertLayer::create("Builder Helper", msg, "OK")->show();
}

static void showNotif(const std::string& msg) {
    Notification::create(msg, NotificationIcon::Success)->show();
}

static float snapVal(float v, int grid) {
    if (grid <= 0) grid = 30;
    return roundf(v / (float)grid) * (float)grid;
}

static int getSnapGrid() {
    return (int)Mod::get()->getSettingValue<int64_t>("grid-snap-size");
}

static int getSteps() {
    return (int)Mod::get()->getSettingValue<int64_t>("layout-step-count");
}

static void applyULDM(LevelEditorLayer* editor) {
    if (!editor || !editor->m_objects) return;
    bool skipTriggers = Mod::get()->getSettingValue<bool>("uldm-skip-triggers");
    int count = 0;
    int skipped = 0;
    for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!obj) continue;
        if (skipTriggers && isTriggerObj(obj)) { skipped++; continue; }
        obj->m_isDontFade = true;
        obj->m_isDontEnter = true;
        count++;
    }
    showNotif(fmt::format("ULDM: {} objek, {} trigger di-skip", count, skipped));
}

static void removeULDM(LevelEditorLayer* editor) {
    if (!editor || !editor->m_objects) return;
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!obj) continue;
        obj->m_isDontFade = false;
        obj->m_isDontEnter = false;
        count++;
    }
    showNotif(fmt::format("ULDM dihapus dari {} objek", count));
}

static void applyDeco(EditorUI* ui) {
    if (!hasSelection(ui)) { showAlert("Pilih objek dulu buat Auto Deco!"); return; }
    int base = (int)Mod::get()->getSettingValue<int64_t>("deco-base-channel");
    int detail = (int)Mod::get()->getSettingValue<int64_t>("deco-detail-channel");
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = base;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = detail;
        count++;
    }
    showNotif(fmt::format("Auto Deco ke {} objek! Base={} Detail={}", count, base, detail));
}

static void applyDecoRandom(EditorUI* ui) {
    if (!hasSelection(ui)) { showAlert("Pilih objek dulu!"); return; }
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        int rnd = rand() % 10 + 1;
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = rnd;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = rnd + 1;
        count++;
    }
    showNotif(fmt::format("Random Deco ke {} objek!", count));
}

static void doSnap(EditorUI* ui) {
    int grid = getSnapGrid();
    if (!hasSelection(ui)) { showAlert("Pilih objek dulu!"); return; }
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        obj->setPosition({ snapVal(obj->getPositionX(), grid), snapVal(obj->getPositionY(), grid) });
    }
    showNotif(fmt::format("Snap grid {} beres!", grid));
}

static void doAlignLeft(EditorUI* ui) {
    if (!hasSelection(ui)) { showAlert("Pilih minimal 2 objek!"); return; }
    auto first = getFirstSelected(ui);
    if (!first) return;
    float x = first->getPositionX();
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        obj->setPositionX(x);
    }
    showNotif("Align Left beres!");
}

static void doAlignCenter(EditorUI* ui) {
    if (!hasSelection(ui)) return;
    float sum = 0; int n = 0;
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue; sum += obj->getPositionX(); n++;
    }
    if (n == 0) return;
    float avg = sum / n;
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue; obj->setPositionX(avg);
    }
    showNotif("Align Center beres!");
}

static void doMove(EditorUI* ui, float dx, float dy) {
    if (!hasSelection(ui)) return;
    int grid = getSnapGrid();
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        obj->setPosition({ obj->getPositionX() + dx * grid, obj->getPositionY() + dy * grid });
    }
}

static void doLayout(EditorUI* ui, LevelEditorLayer* editor) {
    if (!editor) return;
    int steps = getSteps();
    int grid = getSnapGrid();
    float startX = 0, startY = 90;
    auto first = getFirstSelected(ui);
    if (first) { startX = first->getPositionX(); startY = first->getPositionY(); }
    for (int i = 0; i < steps; i++) {
        auto obj = editor->createObject(1, { startX + (float)(i * grid), startY }, false);
        if (!obj) continue;
    }
    showNotif(fmt::format("Layout {} blok dibuat!", steps));
}

static void doLayoutVertical(EditorUI* ui, LevelEditorLayer* editor) {
    if (!editor) return;
    int steps = getSteps();
    int grid = getSnapGrid();
    float startX = 0, startY = 90;
    auto first = getFirstSelected(ui);
    if (first) { startX = first->getPositionX(); startY = first->getPositionY(); }
    for (int i = 0; i < steps; i++) {
        auto obj = editor->createObject(1, { startX, startY + (float)(i * grid) }, false);
        if (!obj) continue;
    }
    showNotif(fmt::format("Layout Vertikal {} blok!", steps));
}

static void doLayoutStair(EditorUI* ui, LevelEditorLayer* editor) {
    if (!editor) return;
    int steps = getSteps();
    int grid = getSnapGrid();
    float startX = 0, startY = 90;
    auto first = getFirstSelected(ui);
    if (first) { startX = first->getPositionX(); startY = first->getPositionY(); }
    for (int i = 0; i < steps; i++) {
        auto obj = editor->createObject(1, { startX + (float)(i * grid), startY + (float)(i * grid) }, false);
        if (!obj) continue;
    }
    showNotif(fmt::format("Stair {} blok!", steps));
}

class $modify(BuilderHelperEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        auto winSize = CCDirector::get()->getWinSize();
        auto bg = CCLayerColor::create({ 0, 0, 0, 120 }, 118.f, 470.f);
        bg->setID("builder-helper-bg"_spr);
        bg->setPosition({ winSize.width - 126.f, 60.f });
        bg->setZOrder(100);
        this->addChild(bg);
        auto title = CCLabelBMFont::create("HELPER", "bigFont.fnt");
        title->setScale(0.40f);
        title->setColor({ 255, 220, 80 });
        title->setPosition({ winSize.width - 67.f, 512.f });
        title->setZOrder(101);
        this->addChild(title);
        auto subtitle = CCLabelBMFont::create("v0.3.0 - 20 TOOLS", "chatFont.fnt");
        subtitle->setScale(0.35f);
        subtitle->setColor({ 180, 180, 180 });
        subtitle->setPosition({ winSize.width - 67.f, 495.f });
        subtitle->setZOrder(101);
        this->addChild(subtitle);
        auto menu = CCMenu::create();
        menu->setID("builder-helper-menu"_spr);
        menu->setPosition({ 0.f, 0.f });
        menu->setZOrder(101);
        auto mk = [&](const char* spr, SEL_MenuHandler sel, float x, float y, const char* id, const char* label) {
            auto sprite = CCSprite::createWithSpriteFrameName(spr);
            if (!sprite) return;
            auto btn = CCMenuItemSpriteExtra::create(sprite, this, sel);
            if (!btn) return;
            btn->setID(id);
            btn->setScale(0.48f);
            btn->setPosition({ x, y });
            auto lbl = CCLabelBMFont::create(label, "chatFont.fnt");
            lbl->setScale(0.32f);
            lbl->setColor({ 255, 255, 255 });
            lbl->setPosition({ x, y - 18.f });
            lbl->setZOrder(102);
            this->addChild(lbl);
            menu->addChild(btn);
        };
        float leftX = winSize.width - 97.f;
        float rightX = winSize.width - 37.f;
        float top = 470.f;
        float gap = 42.f;
        mk("GJ_copyBtn_001.png", menu_selector(BuilderHelperEditorUI::onCopyID), leftX, top, "copy-id"_spr, "COPY ID");
        mk("GJ_plusBtn_001.png", menu_selector(BuilderHelperEditorUI::onSnap), leftX, top - gap, "snap"_spr, "SNAP");
        mk("GJ_playBtn_001.png", menu_selector(BuilderHelperEditorUI::onLayout), leftX, top - gap*2, "layout"_spr, "LAYOUT");
        mk("GJ_colorBtn_001.png", menu_selector(BuilderHelperEditorUI::onDeco), leftX, top - gap*3, "deco"_spr, "DECO");
        mk("GJ_starBtn_001.png", menu_selector(BuilderHelperEditorUI::onULDMBtn), leftX, top - gap*4, "uldm"_spr, "ULDM");
        mk("GJ_duplicateBtn_001.png", menu_selector(BuilderHelperEditorUI::onDuplicate), leftX, top - gap*5, "dupli"_spr, "DUPLI");
        mk("GJ_trashBtn_001.png", menu_selector(BuilderHelperEditorUI::onDelete), leftX, top - gap*6, "del"_spr, "DEL");
        mk("GJ_rotateBtn_001.png", menu_selector(BuilderHelperEditorUI::onRotate), leftX, top - gap*7, "rotate"_spr, "ROTATE");
        mk("GJ_scaleBtn_001.png", menu_selector(BuilderHelperEditorUI::onScaleUp), leftX, top - gap*8, "scaleplus"_spr, "SCALE+");
        mk("GJ_scaleBtn_001.png", menu_selector(BuilderHelperEditorUI::onScaleDown), leftX, top - gap*9, "scaleminus"_spr, "SCALE-");
        mk("GJ_copyBtn_001.png", menu_selector(BuilderHelperEditorUI::onCopyPos), rightX, top, "copy-pos"_spr, "COPY POS");
        mk("GJ_plusBtn_001.png", menu_selector(BuilderHelperEditorUI::onCopyY), rightX, top - gap, "copy-y"_spr, "COPY Y");
        mk("GJ_playBtn_001.png", menu_selector(BuilderHelperEditorUI::onLayoutV), rightX, top - gap*2, "layout-v"_spr, "LAYOUT V");
        mk("GJ_colorBtn_001.png", menu_selector(BuilderHelperEditorUI::onDecoRandom), rightX, top - gap*3, "deco-rnd"_spr, "DECO RND");
        mk("GJ_starBtn_001.png", menu_selector(BuilderHelperEditorUI::onRemoveULDM), rightX, top - gap*4, "un-uldm"_spr, "UN-ULDM");
        mk("GJ_duplicateBtn_001.png", menu_selector(BuilderHelperEditorUI::onFlipX), rightX, top - gap*5, "flipx"_spr, "FLIP X");
        mk("GJ_trashBtn_001.png", menu_selector(BuilderHelperEditorUI::onFlipY), rightX, top - gap*6, "flipy"_spr, "FLIP Y");
        mk("GJ_rotateBtn_001.png", menu_selector(BuilderHelperEditorUI::onAlignLeft), rightX, top - gap*7, "align-l"_spr, "ALIGN L");
        mk("GJ_scaleBtn_001.png", menu_selector(BuilderHelperEditorUI::onAlignCenter), rightX, top - gap*8, "align-c"_spr, "ALIGN C");
        mk("GJ_scaleBtn_001.png", menu_selector(BuilderHelperEditorUI::onStair), rightX, top - gap*9, "stair"_spr, "STAIR");
        this->addChild(menu);
        return true;
    }
    void onCopyID(CCObject*) {
        auto s = getFirstSelected(this);
        if (!s) { showAlert("Pilih objek dulu cok!"); return; }
        clipboard::write(fmt::format("{}", s->m_objectID));
        showNotif(fmt::format("ID {} ke-copy!", s->m_objectID));
    }
    void onCopyPos(CCObject*) {
        auto s = getFirstSelected(this);
        if (!s) { showAlert("Pilih objek dulu!"); return; }
        clipboard::write(fmt::format("{}, {}", (int)s->getPositionX(), (int)s->getPositionY()));
        showNotif(fmt::format("Pos {},{} ke-copy!", (int)s->getPositionX(), (int)s->getPositionY()));
    }
    void onCopyY(CCObject*) {
        auto s = getFirstSelected(this);
        if (!s) { showAlert("Pilih objek dulu!"); return; }
        clipboard::write(fmt::format("{}", (int)s->getPositionY()));
        showNotif(fmt::format("Y = {} ke-copy!", (int)s->getPositionY()));
    }
    void onULDMBtn(CCObject*) { applyULDM(this->m_editorLayer); }
    void onRemoveULDM(CCObject*) { removeULDM(this->m_editorLayer); }
    void onSnap(CCObject*) { doSnap(this); }
    void onLayout(CCObject*) { doLayout(this, this->m_editorLayer); }
    void onLayoutV(CCObject*) { doLayoutVertical(this, this->m_editorLayer); }
    void onStair(CCObject*) { doLayoutStair(this, this->m_editorLayer); }
    void onDeco(CCObject*) { applyDeco(this); }
    void onDecoRandom(CCObject*) { applyDecoRandom(this); }
    void onDuplicate(CCObject*) {
        if (!hasSelection(this)) { showAlert("Pilih objek dulu!"); return; }
        int grid = getSnapGrid();
        for (auto obj : CCArrayExt<GameObject*>(getSelected(this))) {
            if (!obj) continue;
            auto copy = this->m_editorLayer->createObject(obj->m_objectID, { obj->getPositionX() + grid, obj->getPositionY() }, false);
            if (!copy) continue;
            copy->setRotation(obj->getRotation());
            copy->setScale(obj->getScale());
        }
        showNotif("Duplikat beres!");
    }
    void onDelete(CCObject*) {
        if (!hasSelection(this)) return;
        auto objs = CCArrayExt<GameObject*>(getSelected(this));
        for (auto obj : objs) {
            if (!obj) continue;
            this->m_editorLayer->removeObject(obj, false);
        }
        this->deselectAll();
        showNotif("Dihapus!");
    }
    void onRotate(CCObject*) {
        if (!hasSelection(this)) return;
        for (auto obj : CCArrayExt<GameObject*>(getSelected(this))) {
            if (!obj) continue;
            obj->setRotation(obj->getRotation() + 90.f);
        }
        showNotif("Rotate +90!");
    }
    void onScaleUp(CCObject*) {
        if (!hasSelection(this)) return;
        for (auto obj : CCArrayExt<GameObject*>(getSelected(this))) {
            if (!obj) continue;
            obj->setScale(obj->getScale() + 0.1f);
        }
        showNotif("Scale +0.1");
    }
    void onScaleDown(CCObject*) {
        if (!hasSelection(this)) return;
        for (auto obj : CCArrayExt<GameObject*>(getSelected(this))) {
            if (!obj) continue;
            obj->setScale(std::max(0.1f, obj->getScale() - 0.1f));
        }
        showNotif("Scale -0.1");
    }
    void onFlipX(CCObject*) {
        if (!hasSelection(this)) return;
        for (auto obj : CCArrayExt<GameObject*>(getSelected(this))) {
            if (!obj) continue;
            obj->setFlipX(!obj->isFlipX());
        }
        showNotif("Flip X!");
    }
    void onFlipY(CCObject*) {
        if (!hasSelection(this)) return;
        for (auto obj : CCArrayExt<GameObject*>(getSelected(this))) {
            if (!obj) continue;
            obj->setFlipY(!obj->isFlipY());
        }
        showNotif("Flip Y!");
    }
    void onAlignLeft(CCObject*) { doAlignLeft(this); }
    void onAlignCenter(CCObject*) { doAlignCenter(this); }
    void keyDown(enumKeyCodes key, double timestamp) {
        int toggleKey = Mod::get()->getSettingValue<int64_t>("keybind-toggle-panel");
        int uldmKey = Mod::get()->getSettingValue<int64_t>("keybind-auto-uldm");
        if ((int)key == toggleKey) {
            auto menu = this->getChildByID("builder-helper-menu"_spr);
            auto bg = this->getChildByID("builder-helper-bg"_spr);
            if (menu) menu->setVisible(!menu->isVisible());
            if (bg) bg->setVisible(!bg->isVisible());
        }
        if ((int)key == uldmKey) applyULDM(this->m_editorLayer);
        EditorUI::keyDown(key, timestamp);
    }
};

$on_mod(Loaded) {
    log::info("Builder Helper v0.3.0 loaded! 20 tools ready.");
}
