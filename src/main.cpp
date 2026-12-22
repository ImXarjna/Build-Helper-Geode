#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>

using namespace geode::prelude;

// ============ HELPER ============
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

// ============ ULDM ============
static void applyULDM(LevelEditorLayer* editor) {
    if (!editor || !editor->m_objects) return;
    bool skipTriggers = Mod::get()->getSettingValue<bool>("uldm-skip-triggers");
    int count = 0, skipped = 0;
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

// ============ DECO FULL ============
static int stolenBase = 1;
static int stolenDetail = 2;
static bool hasStolen = false;
static bool stolenGlow = false;
static float stolenOpacity = 1.0f;
static bool hasStolenGlow = false;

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
static void doStealDeco(EditorUI* ui) {
    auto s = getFirstSelected(ui);
    if (!s) { showAlert("Pilih 1 objek yang deco-nya bagus dulu!"); return; }
    if (s->m_baseColor) stolenBase = s->m_baseColor->m_colorID;
    if (s->m_detailColor) stolenDetail = s->m_detailColor->m_colorID;
    hasStolen = true;
    showNotif(fmt::format("Deco ke-steal! Base={} Detail={}", stolenBase, stolenDetail));
}
static void doApplyStolen(EditorUI* ui) {
    if (!hasStolen) { showAlert("Steal dulu! Pilih objek bagus, klik STEAL DECO"); return; }
    if (!hasSelection(ui)) { showAlert("Pilih objek yang mau ditempelin!"); return; }
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = stolenBase;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = stolenDetail;
        count++;
    }
    showNotif(fmt::format("Steal ditempel ke {} objek!", count));
}
static void doAutoDecoPro(EditorUI* ui) {
    if (!hasSelection(ui)) { showAlert("Pilih objek dulu!"); return; }
    int base = (int)Mod::get()->getSettingValue<int64_t>("deco-base-channel");
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        int c = base + (count % 5);
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = c;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = c + 1;
        count++;
    }
    showNotif(fmt::format("Auto Deco Pro ke {} objek! Gradasi!", count));
}
static void doCopyGlow(EditorUI* ui) {
    auto s = getFirstSelected(ui);
    if (!s) { showAlert("Pilih objek yang ada glow-nya!"); return; }
    stolenGlow = s->m_hasGlow;
    stolenOpacity = s->getOpacity() / 255.f;
    hasStolenGlow = true;
    showNotif(fmt::format("Glow ke-copy! Glow={} Opacity={}", stolenGlow ? "ON" : "OFF", stolenOpacity));
}
static void doPasteGlow(EditorUI* ui) {
    if (!hasStolenGlow) { showAlert("Copy Glow dulu!"); return; }
    if (!hasSelection(ui)) { showAlert("Pilih objek yang mau dikasih glow!"); return; }
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        obj->m_hasGlow = stolenGlow;
        obj->setOpacity((GLubyte)(stolenOpacity * 255));
        count++;
    }
    showNotif(fmt::format("Glow ditempel ke {} objek!", count));
}
static void doGradient(EditorUI* ui) {
    if (!hasSelection(ui)) { showAlert("Pilih minimal 3 objek!"); return; }
    auto objs = getSelected(ui);
    if (objs->count() < 2) { showAlert("Pilih minimal 2 objek!"); return; }
    float minX = 99999, maxX = -99999;
    for (auto obj : CCArrayExt<GameObject*>(objs)) {
        if (!obj) continue;
        minX = std::min(minX, obj->getPositionX());
        maxX = std::max(maxX, obj->getPositionX());
    }
    if (maxX == minX) maxX = minX + 1;
    int base = (int)Mod::get()->getSettingValue<int64_t>("deco-base-channel");
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(objs)) {
        if (!obj) continue;
        float t = (obj->getPositionX() - minX) / (maxX - minX);
        int c = base + (int)(t * 8);
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = c;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = c + 1;
        count++;
    }
    showNotif(fmt::format("Gradient ke {} objek! Kiri ke kanan!", count));
}
static void doRandomShade(EditorUI* ui) {
    if (!hasSelection(ui)) { showAlert("Pilih objek dulu!"); return; }
    int base = (int)Mod::get()->getSettingValue<int64_t>("deco-base-channel");
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        int shade = rand() % 4;
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = base + shade;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = base + shade;
        obj->setOpacity(200 + rand() % 55);
        count++;
    }
    showNotif(fmt::format("Random Shade ke {} objek!", count));
}
static void doInvertDeco(EditorUI* ui) {
    if (!hasSelection(ui)) { showAlert("Pilih objek dulu!"); return; }
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        if (obj->m_baseColor && obj->m_detailColor) {
            int tmp = obj->m_baseColor->m_colorID;
            obj->m_baseColor->m_colorID = obj->m_detailColor->m_colorID;
            obj->m_detailColor->m_colorID = tmp;
        }
        count++;
    }
    showNotif(fmt::format("Invert {} objek! Base <-> Detail!", count));
}
static void doResetDeco(EditorUI* ui) {
    if (!hasSelection(ui)) { showAlert("Pilih objek dulu!"); return; }
    int count = 0;
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue;
        if (obj->m_baseColor) obj->m_baseColor->m_colorID = 0;
        if (obj->m_detailColor) obj->m_detailColor->m_colorID = 0;
        obj->m_hasGlow = false;
        obj->setOpacity(255);
        count++;
    }
    showNotif(fmt::format("Deco {} objek di-reset ke polos!", count));
}

// ============ SNAP / ALIGN ============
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
    if (!hasSelection(ui)) return;
    auto first = getFirstSelected(ui);
    if (!first) return;
    float x = first->getPositionX();
    for (auto obj : CCArrayExt<GameObject*>(getSelected(ui))) {
        if (!obj) continue; obj->setPositionX(x);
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

// ============ LAYOUT GENERATOR ============
static void doLayout(EditorUI* ui, LevelEditorLayer* editor) {
    if (!editor) return;
    int steps = getSteps(); int grid = getSnapGrid();
    float startX = 0, startY = 90;
    auto first = getFirstSelected(ui);
    if (first) { startX = first->getPositionX(); startY = first->getPositionY(); }
    for (int i = 0; i < steps; i++) {
        auto obj = editor->createObject(1, { startX + (float)(i * grid), startY }, false);
        if (!obj) continue;
    }
    showNotif(fmt::format("Layout {} blok!", steps));
}
static void doLayoutVertical(EditorUI* ui, LevelEditorLayer* editor) {
    if (!editor) return;
    int steps = getSteps(); int grid = getSnapGrid();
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
    int steps = getSteps(); int grid = getSnapGrid();
    float startX = 0, startY = 90;
    auto first = getFirstSelected(ui);
    if (first) { startX = first->getPositionX(); startY = first->getPositionY(); }
    for (int i = 0; i < steps; i++) {
        auto obj = editor->createObject(1, { startX + (float)(i * grid), startY + (float)(i * grid) }, false);
        if (!obj) continue;
    }
    showNotif(fmt::format("Stair {} blok!", steps));
}
static void doSongLayout(EditorUI* ui, LevelEditorLayer* editor) {
    if (!editor) return;
    int bpm = (int)Mod::get()->getSettingValue<int64_t>("song-bpm");
    int speed = (int)Mod::get()->getSettingValue<int64_t>("song-speed");
    int pattern = (int)Mod::get()->getSettingValue<int64_t>("song-pattern");
    int steps = getSteps();
    if (bpm <= 0) bpm = 140;
    if (speed <= 0) speed = 1;
    float beatTime = 60.f / (float)bpm;
    float spacing = beatTime * 300.f * (float)speed;
    float startX = 0, startY = 90;
    auto first = getFirstSelected(ui);
    if (first) { startX = first->getPositionX(); startY = first->getPositionY(); }
    for (int i = 0; i < steps; i++) {
        float x = startX + (float)i * spacing;
        float y = startY;
        if (pattern == 1) {
            y = startY + sinf((float)i * 0.8f) * 60.f;
        } else if (pattern == 2) {
            y = startY + (float)(i / 4) * 30.f;
        } else if (pattern == 3) {
            x = startX + (float)i * spacing + (float)(i / 2) * spacing * 0.5f;
            y = startY + (i % 2 == 0 ? 0.f : 30.f);
        }
        auto obj = editor->createObject(1, { x, y }, false);
        if (!obj) continue;
    }
    showNotif(fmt::format("Song Layout! BPM={} Spacing={} Pattern={}", bpm, (int)spacing, pattern));
}

// ============ MAIN ============
class $modify(BuilderHelperEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        auto winSize = CCDirector::get()->getWinSize();

        // TOMBOL BULET KAYAK ECLIPSE - PINGGIR KANAN TENGAH
        auto icon = CCSprite::createWithSpriteFrameName("GJ_hammerIcon_001.png");
        if (!icon) icon = CCSprite::createWithSpriteFrameName("GJ_editBtn_001.png");
        auto circleSprite = CircleButtonSprite::create(icon, CircleBaseColor::Green, CircleBaseSize::Medium);
        circleSprite->setScale(0.8f);
        auto toggleBtn = CCMenuItemSpriteExtra::create(
            circleSprite,
            this, menu_selector(BuilderHelperEditorUI::onTogglePanel)
        );
        toggleBtn->setID("helper-toggle-btn"_spr);
        toggleBtn->setPosition({ winSize.width - 28.f, winSize.height / 2.f });
        toggleBtn->setZOrder(200);
        auto toggleMenu = CCMenu::create();
        toggleMenu->setPosition({ 0.f, 0.f });
        toggleMenu->setZOrder(200);
        toggleMenu->addChild(toggleBtn);
        this->addChild(toggleMenu);

        // PANEL TENGAH, AWALNYA KE-HIDE
        auto bg = CCLayerColor::create({ 0, 0, 0, 180 }, 340.f, 520.f);
        bg->setID("builder-helper-bg"_spr);
        bg->setPosition({ winSize.width / 2.f - 170.f, winSize.height / 2.f - 260.f });
        bg->setZOrder(150);
        bg->setVisible(false);
        this->addChild(bg);

        auto title = CCLabelBMFont::create("BUILDER HELPER", "bigFont.fnt");
        title->setScale(0.6f);
        title->setColor({ 255, 220, 80 });
        title->setPosition({ winSize.width / 2.f, winSize.height / 2.f + 245.f });
        title->setID("helper-title"_spr);
        title->setZOrder(151);
        title->setVisible(false);
        this->addChild(title);

        auto menu = CCMenu::create();
        menu->setID("builder-helper-menu"_spr);
        menu->setPosition({ 0.f, 0.f });
        menu->setZOrder(151);
        menu->setVisible(false);

        auto mk = [&](const char* label, SEL_MenuHandler sel, float x, float y, const char* id) {
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(label, 100, 0, 0.5f, false, "bigFont.fnt", "GJ_button_01.png", 26.f),
                this, sel
            );
            if (!btn) return;
            btn->setID(id);
            btn->setPosition({ x, y });
            menu->addChild(btn);
        };

        float cx = winSize.width / 2.f;
        float cy = winSize.height / 2.f;
        float leftX = cx - 85.f;
        float rightX = cx + 85.f;
        float top = cy + 205.f;
        float gap = 36.f;

        // KIRI - TOOLS + LAYOUT
        mk("COPY ID", menu_selector(BuilderHelperEditorUI::onCopyID), leftX, top, "copy-id"_spr);
        mk("SNAP", menu_selector(BuilderHelperEditorUI::onSnap), leftX, top - gap, "snap"_spr);
        mk("LAYOUT", menu_selector(BuilderHelperEditorUI::onLayout), leftX, top - gap*2, "layout"_spr);
        mk("LAYOUT V", menu_selector(BuilderHelperEditorUI::onLayoutV), leftX, top - gap*3, "layout-v"_spr);
        mk("STAIR", menu_selector(BuilderHelperEditorUI::onStair), leftX, top - gap*4, "stair"_spr);
        mk("SONG LAYOUT", menu_selector(BuilderHelperEditorUI::onSongLayout), leftX, top - gap*5, "song-layout"_spr);
        mk("ULDM", menu_selector(BuilderHelperEditorUI::onULDMBtn), leftX, top - gap*6, "uldm"_spr);
        mk("DUPLI", menu_selector(BuilderHelperEditorUI::onDuplicate), leftX, top - gap*7, "dupli"_spr);
        mk("DEL", menu_selector(BuilderHelperEditorUI::onDelete), leftX, top - gap*8, "del"_spr);
        mk("ROTATE", menu_selector(BuilderHelperEditorUI::onRotate), leftX, top - gap*9, "rotate"_spr);
        mk("SCALE+", menu_selector(BuilderHelperEditorUI::onScaleUp), leftX, top - gap*10, "scaleplus"_spr);
        mk("SCALE-", menu_selector(BuilderHelperEditorUI::onScaleDown), leftX, top - gap*11, "scaleminus"_spr);

        // KANAN - DECO FULL
        mk("DECO", menu_selector(BuilderHelperEditorUI::onDeco), rightX, top, "deco"_spr);
        mk("STEAL DECO", menu_selector(BuilderHelperEditorUI::onStealDeco), rightX, top - gap, "steal-deco"_spr);
        mk("APPLY STEAL", menu_selector(BuilderHelperEditorUI::onApplySteal), rightX, top - gap*2, "apply-steal"_spr);
        mk("AUTO DECO", menu_selector(BuilderHelperEditorUI::onAutoDecoPro), rightX, top - gap*3, "auto-deco-pro"_spr);
        mk("DECO RND", menu_selector(BuilderHelperEditorUI::onDecoRandom), rightX, top - gap*4, "deco-rnd"_spr);
        mk("GRADIENT", menu_selector(BuilderHelperEditorUI::onGradient), rightX, top - gap*5, "gradient"_spr);
        mk("RANDOM SHADE", menu_selector(BuilderHelperEditorUI::onRandomShade), rightX, top - gap*6, "random-shade"_spr);
        mk("COPY GLOW", menu_selector(BuilderHelperEditorUI::onCopyGlow), rightX, top - gap*7, "copy-glow"_spr);
        mk("PASTE GLOW", menu_selector(BuilderHelperEditorUI::onPasteGlow), rightX, top - gap*8, "paste-glow"_spr);
        mk("INVERT", menu_selector(BuilderHelperEditorUI::onInvertDeco), rightX, top - gap*9, "invert"_spr);
        mk("RESET DECO", menu_selector(BuilderHelperEditorUI::onResetDeco), rightX, top - gap*10, "reset-deco"_spr);
        mk("COPY POS", menu_selector(BuilderHelperEditorUI::onCopyPos), rightX, top - gap*11, "copy-pos"_spr);

        mk("CLOSE", menu_selector(BuilderHelperEditorUI::onTogglePanel), cx, cy - 235.f, "close-btn"_spr);

        this->addChild(menu);
        return true;
    }

    void onTogglePanel(CCObject*) {
        auto menu = this->getChildByID("builder-helper-menu"_spr);
        auto bg = this->getChildByID("builder-helper-bg"_spr);
        auto title = this->getChildByID("helper-title"_spr);
        bool show = menu && !menu->isVisible();
        if (menu) menu->setVisible(show);
        if (bg) bg->setVisible(show);
        if (title) title->setVisible(show);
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
    void onSongLayout(CCObject*) { doSongLayout(this, this->m_editorLayer); }
    void onDeco(CCObject*) { applyDeco(this); }
    void onDecoRandom(CCObject*) { applyDecoRandom(this); }
    void onStealDeco(CCObject*) { doStealDeco(this); }
    void onApplySteal(CCObject*) { doApplyStolen(this); }
    void onAutoDecoPro(CCObject*) { doAutoDecoPro(this); }
    void onCopyGlow(CCObject*) { doCopyGlow(this); }
    void onPasteGlow(CCObject*) { doPasteGlow(this); }
    void onGradient(CCObject*) { doGradient(this); }
    void onRandomShade(CCObject*) { doRandomShade(this); }
    void onInvertDeco(CCObject*) { doInvertDeco(this); }
    void onResetDeco(CCObject*) { doResetDeco(this); }
    void onFlipX(CCObject*) {
        if (!hasSelection(this)) return;
        for (auto obj : CCArrayExt<GameObject*>(getSelected(this))) {
            if (!obj) continue; obj->setFlipX(!obj->isFlipX());
        }
        showNotif("Flip X!");
    }
    void onFlipY(CCObject*) {
        if (!hasSelection(this)) return;
        for (auto obj : CCArrayExt<GameObject*>(getSelected(this))) {
            if (!obj) continue; obj->setFlipY(!obj->isFlipY());
        }
        showNotif("Flip Y!");
    }
    void onAlignLeft(CCObject*) { doAlignLeft(this); }
    void onAlignCenter(CCObject*) { doAlignCenter(this); }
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
    void keyDown(enumKeyCodes key, double timestamp) {
        int toggleKey = Mod::get()->getSettingValue<int64_t>("keybind-toggle-panel");
        int uldmKey = Mod::get()->getSettingValue<int64_t>("keybind-auto-uldm");
        if ((int)key == toggleKey) this->onTogglePanel(nullptr);
        if ((int)key == uldmKey) applyULDM(this->m_editorLayer);
        EditorUI::keyDown(key, timestamp);
    }
};

$on_mod(Loaded) {
    log::info("Builder Helper v0.3.0 loaded! Circle button + Full Deco + Song Layout ready.");
}
