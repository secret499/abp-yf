#include "TunePopup.hpp"
#include "EditorIntegration.hpp"
#include "Fit.hpp"
#include "Language.hpp"
#include <random>
#include <thread>

using namespace geode::prelude;

namespace yfad {
    TunePopup* TunePopup::open(LevelEditorLayer* editor, std::function<void(bool)> done) {
        auto popup = new TunePopup;
        if (!popup->init(editor, std::move(done))) {
            delete popup;
            return nullptr;
        }
        popup->autorelease();
        popup->show();
        return popup;
    }

    bool TunePopup::init(LevelEditorLayer* editor, std::function<void(bool)> done) {
        if (!Popup::init(300.f, 150.f)) return false;
        m_editor = editor;
        m_done = std::move(done);
        lang::attach(this);
        fitToScreen(this);
        this->setID("tune-popup"_spr);
        this->setTitle("Buff / Nerf", "goldFont.fnt", 0.7f, 14.f);
        m_info = CCLabelBMFont::create("", "chatFont.fnt");
        m_info->setAlignment(kCCTextAlignmentCenter);
        m_info->setPosition({150, 90});
        m_mainLayer->addChild(m_info);
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_mainLayer->addChild(menu);
        auto button = [&](char const* name, char const* bg, SEL_MenuHandler handler, float x, char const* id) {
            auto sprite = ButtonSprite::create(name, "bigFont.fnt", bg, 0.7f);
            sprite->setScale(0.7f);
            auto item = CCMenuItemSpriteExtra::create(sprite, this, handler);
            item->setPosition({x, 36});
            item->setID(id);
            menu->addChild(item);
        };
        button("Nerf", "GJ_button_01.png", menu_selector(TunePopup::onNerf), 90, "nerf");
        button("Buff", "GJ_button_06.png", menu_selector(TunePopup::onBuff), 210, "buff");
        this->say("Buff: more and bigger spikes close to the way through.\nNerf: spikes get smaller or go away.\nThe level can always still be finished. Press again for more.");
        return true;
    }

    void TunePopup::say(std::string const& text, ccColor3B color) {
        m_info->setString(text.c_str());
        m_info->setColor(color);
        m_info->setScale(0.65f);
        m_info->limitLabelWidth(270, 0.65f, 0.1f);
    }

    void TunePopup::tune(bool harder) {
        if (m_busy) return;
        auto const& level = editor::lastPlaced();
        auto const& config = editor::lastConfig();
        if (!level || !config || !config->everything || level->solution.empty() || editor::lastLevel() != m_editor->m_level || editor::findBuilt(m_editor).empty()) {
            return this->say("Build a level first; then it can be made harder or easier.", {255, 190, 90});
        }
        m_busy = true;
        m_stop = std::make_shared<std::atomic<bool>>(false);
        this->say("Trying out spikes...");
        auto job = *config;
        job.stop = m_stop;
        this->retain();
        std::thread([this, job, built = *level, harder]() mutable {
            auto tuned = retune(built, job, harder, std::random_device {}());
            queueInMainThread([this, job, harder, tuned = std::move(tuned)]() mutable {
                m_busy = false;
                if (!job.stopped() && this->isRunning()) {
                    job.stop = nullptr;
                    this->place(std::move(tuned), job, harder);
                }
                this->release();
            });
        }).detach();
    }

    void TunePopup::place(Tuned tuned, BuildConfig const& config, bool harder) {
        if (!tuned.level.verified) return this->say(harder ? "There is no room left for more spikes." : "There are no spikes left to take away.", {255, 190, 90});
        bool const decorated = !editor::findGenerated(m_editor).empty();
        int const more = tuned.more, changed = tuned.changed;
        auto placed = editor::placeLevel(m_editor, config, std::move(tuned.level), false);
        if (placed.isErr()) return this->say(placed.unwrapErr(), {255, 110, 110});
        m_decorate = m_decorate || decorated;
        this->say(fmt::format(fmt::runtime(harder ? "Harder: {} new spikes and {} bigger ones.\nTime per click: {:.0f} ms, was {:.0f} ms." : "Easier: {} spikes gone and {} smaller ones.\nTime per click: {:.0f} ms, was {:.0f} ms."),
            more, changed, tuned.after, tuned.before), {130, 255, 130});
    }

    void TunePopup::onClose(CCObject* sender) {
        if (m_stop) *m_stop = true;
        auto done = std::move(m_done);
        bool const decorate = m_decorate;
        Popup::onClose(sender);
        if (done) done(decorate);
    }
}
