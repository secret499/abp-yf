#pragma once
#include "Tune.hpp"
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <functional>

namespace yfad {
    /// Buff and Nerf, for the level that was built last
    class TunePopup : public geode::Popup {
    public:
        /// Called when it closes: does the level need new decoration?
        static TunePopup* open(LevelEditorLayer* editor, std::function<void(bool)> done);
    protected:
        bool init(LevelEditorLayer* editor, std::function<void(bool)> done);
        void onClose(cocos2d::CCObject* sender) override;
    private:
        void onBuff(cocos2d::CCObject*) { this->tune(true); }
        void onNerf(cocos2d::CCObject*) { this->tune(false); }
        void tune(bool harder);
        void place(Tuned tuned, BuildConfig const& config, bool harder);
        void say(std::string const& text, cocos2d::ccColor3B color = {255, 255, 255});
        LevelEditorLayer* m_editor = nullptr;
        std::function<void(bool)> m_done;
        cocos2d::CCLabelBMFont* m_info = nullptr;
        std::shared_ptr<std::atomic<bool>> m_stop;
        bool m_busy = false, m_decorate = false;
    };
}
